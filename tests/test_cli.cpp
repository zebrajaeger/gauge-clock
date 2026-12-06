#include "serial_cli.h"
#include <cassert>
#include <iostream>

struct Store : portal::Store {
    portal::Credentials data{"old-network", "old-password"};
    bool fail = false;
    unsigned writes = 0;
    portal::Credentials load() override { return portal::decode(portal::encode(data)); }
    bool save(const portal::Credentials& c) override {
        ++writes;
        if (fail) return false;
        data = portal::decode(portal::encode(c)); return true;
    }
};
struct Radio : portal::Radio {
    bool online = false;
    portal::Credentials current;
    bool connected() override { return online; }
    void connect(const portal::Credentials& c) override { current = c; }
    void disconnect() override { online = false; }
};
struct Backend : cli::Backend {
    Store store;
    Radio radio;
    portal::Controller controller{store, radio};
    cli::WifiCommands commands{controller};
    std::string input, output;
    size_t cursor = 0;
    cli::Snapshot state;
    unsigned setups = 0;
    bool scanning = false;
    Backend() { controller.begin({}, 0); }
    int available() override { return static_cast<int>(input.size() - cursor); }
    char read() override { return input[cursor++]; }
    void line(const char* s) override { output += s; output += '\n'; }
    cli::Snapshot snapshot() override { return state; }
    void wifiSetup() override { ++setups; controller.open(); }
    void wifiCancel(uint32_t now) override { commands.cancel(now); }
    cli::WifiResult wifiSubmit(const portal::Credentials& c, uint32_t now) override {
        return commands.submit(c, now, scanning);
    }
    cli::WifiResult wifiPoll() override { return commands.poll(); }
    std::string wifiStatus() override { return "STATUS WiFi=test"; }
    void send(cli::Console& console, const std::string& text, uint32_t now = 1) {
        input += text;
        while (available()) console.tick(now);
    }
};
struct Pwm : gauge::PwmDriver {
    bool fail = false;
    unsigned values[2]{};
    bool begin() override { return true; }
    bool write(unsigned channel, uint32_t value) override {
        values[channel] = value; return !fail;
    }
    void stop() override { values[0] = values[1] = 0; }
};
size_t occurrences(const std::string& text, const std::string& part) {
    size_t count = 0, pos = 0;
    while ((pos = text.find(part, pos)) != std::string::npos) { ++count; pos += part.size(); }
    return count;
}
void parserAndOverrides() {
    Backend b; cli::Console c(b);
    b.send(c, "time se"); assert(!c.overrides().hourActive);
    b.send(c, "t 12 30\r\n\ntime minute 15\n");
    assert(c.overrides().hour == 12 && c.overrides().minute == 15);
    const std::string invalid[] = {"time set 25 30", "time set 12 61", "time set 12 -1",
        "time set 12 1.5", "time set 12 30 extra", "time set 9999999999999999999999 1",
        "time hour +1", "time hour \"1\"", "\"time\" auto", "time set 1", "nonsense",
        "time\tauto", "time\rauto", std::string("time auto\0", 10)};
    for (const auto& text : invalid) {
        b.output.clear(); b.send(c, text + "\n");
        assert(b.output.find("ERROR") != std::string::npos);
        assert(c.overrides().hour == 12 && c.overrides().minute == 15 && c.overrides().hourActive);
    }
    b.output.clear(); b.send(c, std::string(257, 'x') + "time auto\nstatus\n");
    assert(occurrences(b.output, "ERROR") == 1 && c.overrides().hourActive);
    assert(b.output.find("hour=manual 12.000") != std::string::npos);
    b.output.clear(); b.send(c, "help" + std::string(252, ' ') + "\r\n");
    assert(b.output.find("ERROR") == std::string::npos); // Exactly 256 bytes.
    b.output.clear(); b.send(c, "help" + std::string(253, ' ') + "\n");
    assert(occurrences(b.output, "ERROR") == 1);
    b.input += std::string(200, ' '); const auto before = b.cursor;
    c.tick(2); assert(b.cursor - before == 64);
    b.send(c, "\n");
    b.send(c, "time set 24 60\n");
    auto f = c.overrides().apply({0, 0}); assert(f.hours == 1 && f.minutes == 1);
    f = c.overrides().apply(gauge::timeFractions(3, 14, 15));
    assert(f.hours == 1 && f.minutes == 1); // NTP cannot advance a fixed value.
    Pwm pwm; gauge::Outputs outputs(pwm);
    assert(outputs.begin(3, 4) && outputs.write(f));
    assert(pwm.values[0] == gauge::percentToDuty(3) && pwm.values[1] == gauge::percentToDuty(4));
    pwm.fail = true; assert(!outputs.write(f) && !outputs.ready());
    pwm.fail = false; assert(!outputs.write(f) && pwm.values[0] == 0);
    b.send(c, "time auto\ntime auto\ntime hour 6\n");
    f = c.overrides().apply({0, 0}); assert(f.hours == .25 && f.minutes == 0);
    f = c.overrides().apply(gauge::timeFractions(12, 30, 0));
    assert(f.hours == .25 && f.minutes == .5);
    b.send(c, "time auto\n");
    f = c.overrides().apply(gauge::timeFractions(13, 30, 0));
    assert(f.hours == 13 / 24.0 && f.minutes == .5);
    b.send(c, "time set 0 0\n");
    assert(c.overrides().hourActive && c.overrides().apply({1, 1}).minutes == 0);
    cli::Console rebooted(b); assert(!rebooted.overrides().hourActive && !rebooted.overrides().minuteActive);
}
void wifi() {
    Backend b; cli::Console c(b);
    const std::string secret = "fake-secret";
    const std::string malformed[] = {
        "wifi set no-quotes \"fake-secret\"", "wifi set \"net\" \"fake-secret",
        "wifi set \"net\" \"fake-secret\\n\"", "wifi set \"net\" \"short\"",
        "wifi set \"net\" \"fake-secret\"extra", "wifi set \"\" \"fake-secret\""};
    for (const auto& line : malformed) {
        b.send(c, line + "\n"); assert(b.store.writes == 0 && !b.controller.candidateBusy());
    }
    b.send(c, "wifi set \"Test \\\"net\\\"\\\\\" \"fake-secret\"\n", 100);
    assert(b.radio.current.ssid == "Test \"net\"\\" && b.radio.current.password == secret);
    assert(b.store.writes == 0 && b.output.find("PENDING") != std::string::npos);
    assert(!b.controller.submit({"web", "web-password"}, 101));
    b.send(c, "wifi set \"second\" \"other-password\"\n", 101);
    assert(b.output.find("busy") != std::string::npos && b.radio.current.password == secret);
    b.controller.tick(15099); assert(b.store.writes == 0 && b.controller.candidateBusy());
    b.controller.tick(15100); c.tick(15100);
    assert(b.output.find("connection failed") != std::string::npos && b.store.data.ssid == "old-network");
    b.send(c, "wifi set \"new\" \"fake-secret\"\n", 16000);
    b.store.fail = true; b.radio.online = true; b.controller.tick(16001); c.tick(16001);
    assert(b.output.find("storage failed") != std::string::npos && b.store.data.ssid == "old-network");
    b.store.fail = false;
    b.send(c, "wifi set \"new\" \"fake-secret\"\n", 17000);
    b.radio.online = true; b.controller.tick(17001); b.commands.update(); c.tick(17001);
    assert(b.store.data.ssid == "new" && occurrences(b.output, "saved persistently") == 1);
    c.tick(17002); assert(occurrences(b.output, "saved persistently") == 1);
    portal::Controller rebooted(b.store, b.radio); rebooted.begin({"build", "build-password"}, 0);
    assert(b.radio.current.ssid == "new");
    cli::Console reset(b); assert(!reset.overrides().hourActive);
    b.controller.tick(27001); assert(!b.controller.portalActive());
    b.send(c, "wifi set \"open\" \"\"\n", 28000);
    assert(b.radio.current.password.empty());
    b.send(c, "wifi cancel\n", 28001); c.tick(28002);
    assert(b.output.find("cancelled") != std::string::npos && b.store.data.ssid == "new");
    b.send(c, "wifi setup\n"); assert(b.setups == 1);
    b.controller.open(); assert(b.controller.submit({"web", "web-password"}, 29000));
    b.send(c, "wifi set \"cli\" \"fake-secret\"\n", 29001);
    assert(b.radio.current.ssid == "web");
    const auto savedCount = occurrences(b.output, "saved persistently");
    b.radio.online = true; b.controller.tick(29002); c.tick(29002);
    assert(occurrences(b.output, "saved persistently") == savedCount); // Not a CLI request.
    b.controller.cancel(29003);
    b.scanning = true; const bool portalBefore = b.controller.portalActive();
    b.send(c, "wifi set \"cli\" \"fake-secret\"\n", 29004);
    assert(b.controller.portalActive() == portalBefore);
    b.scanning = false;
    b.send(c, "wifi set \"uncommitted\" \"fake-secret\"\n", 30000);
    portal::Controller earlyReset(b.store, b.radio); earlyReset.begin({}, 0);
    assert(b.radio.current.ssid == "web"); // Reset before IP retains previous record.
    b.send(c, "wifi cancel\n", 30001); c.tick(30001);
    b.output.clear();
    b.send(c, "wifi set \"net\" \"" + std::string(64, 'a') + "\"\n", 31000);
    assert(b.radio.current.password == std::string(64, 'a'));
    b.radio.online = true; b.controller.tick(31001); b.commands.update();
    b.controller.cancel(31002); b.controller.open();
    assert(b.controller.submit({"web2", "web-password"}, 31003));
    c.tick(31003);
    assert(occurrences(b.output, "saved persistently") == 1); // Captured before HTTP can replace state.
    b.send(c, "status\nhelp\n");
    assert(b.output.find(secret) == std::string::npos && b.output.find("other-password") == std::string::npos);
}
int main() {
    parserAndOverrides(); wifi();
    std::cout << "PASS: bounded serial parser, overrides, PWM safety and shared WiFi lifecycle.\n";
}
