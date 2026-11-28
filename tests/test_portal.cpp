#include "portal_logic.h"
#include "portal_http.h"
#include "portal_dns.h"

#include <cassert>
#include <iostream>

struct Store : portal::Store {
    portal::Credentials data;
    bool fail = false;
    unsigned writes = 0;
    portal::Credentials load() override { return data; }
    bool save(const portal::Credentials& c) override {
        ++writes;
        if (fail) return false;
        data = c;
        return true;
    }
};
struct Radio : portal::Radio {
    bool online = false;
    unsigned attempts = 0;
    portal::Credentials current;
    bool connected() override { return online; }
    void connect(const portal::Credentials& c) override { current = c; ++attempts; }
    void disconnect() override { online = false; }
};

int main() {
    using namespace portal;
    uint8_t dns[512] = {0x12,0x34,1,0,0,1,0,0,0,0,0,0,7,'e','x','a','m','p','l','e',3,'c','o','m',0,0,1,0,1};
    assert(dnsReply(dns, 29, sizeof(dns)) == 45);
    assert(dns[7] == 1 && dns[41] == 192 && dns[44] == 1);
    assert(dnsReply(dns, 45, sizeof(dns)) == 0); // A response isn't a query.
    dns[2] = 1; dns[12] = 0xc0;
    assert(dnsReply(dns, 29, sizeof(dns)) == 0); // Reject compressed/malformed question.
    assert(dnsReply(dns, 5, sizeof(dns)) == 0);
    auto parse = [](const std::string& wire) {
        Request r;
        for (char c : wire) r.feed(c);
        return r;
    };
    const std::string base = "POST /api/connect HTTP/1.1\r\nHost: 192.168.4.1\r\nOrigin: http://192.168.4.1\r\nX-Portal-Token: test-token\r\nContent-Type: application/x-www-form-urlencoded\r\n";
    auto request = parse(base + "Content-Length: 3\r\n\r\na=b");
    assert(request.done && !request.error && authorized(request, "test-token"));
    assert(!authorized(request, "wrong"));
    request.origin = "https://evil.example"; assert(!authorized(request, "test-token"));
    assert(parse(base + "Content-Length: 1025\r\n\r\n").error == 413);
    assert(parse(base + "Content-Length: 0\r\nContent-Length: 0\r\n\r\n").error == 400);
    assert(parse(base + "Transfer-Encoding: chunked\r\n\r\n").error == 400);
    assert(parse("GET / HTTP/1.1\r\nHost: 192.168.4.1\r\nX: " + std::string(2100, 'a')).error == 431);
    assert(!parse(base + "Content-Length: 3\r\n\r\na=").done);
    std::map<std::string, std::string> fields;
    assert(form("ssid=manual+network&password=fake%26pass", fields));
    assert(fields["ssid"] == "manual network" && fields["password"] == "fake&pass");
    assert(!form("ssid=a&ssid=b", fields));
    assert(!form("ssid=%00", fields));
    assert(!form("ssid=%zz", fields));
    assert(jsonString("\"\\\n") == "\"\\\"\\\\\\u000a\"");
    Credentials old{"old", "old-password"}, fresh{"new", "new-password"};
    assert(decode(encode(old)).ssid == old.ssid);
    assert(decode(encode(old)).password == old.password);
    auto invalid = encode(old); invalid[3] = 9;
    assert(!decode(invalid).valid());
    invalid = encode(old); invalid[4] = 33;
    assert(!decode(invalid).valid());
    invalid.pop_back(); assert(!decode(invalid).valid());
    assert(choose(old, fresh).ssid == "old");
    assert(choose({}, fresh).ssid == "new");
    assert(!choose({}, {}).valid());
    assert(validCredentials("open", ""));
    assert(!validCredentials("", "password"));
    assert(!validCredentials(std::string(33, 'a'), "password"));
    assert(!validCredentials("network", "short"));
    assert(validCredentials("network", std::string(64, 'a')));
    assert(!validCredentials("network", std::string(64, 'x')));
    assert(!validCredentials(std::string("a\0b", 3), "password"));
    assert(!validCredentials("network", std::string("pass\0word", 9)));
    assert(!validCredentials("network", "bad\npassword"));
    const std::string unusual("\xff\x22<script>");
    std::string restored;
    assert(fromHex(hex(unusual), restored) && restored == unusual);
    assert(!fromHex("xz", restored));
    assert(!fromHex("f", restored));
    auto networks = sortedNetworks({{"A", -80, false, true}, {"B", -60, false, true},
                                    {"A", -45, false, true}, {"", -20, true, true},
                                    {unusual, -70, true, true}});
    assert(networks.size() == 3 && networks[0].ssid == "A" && networks[0].rssi == -45);
    assert(networks[1].ssid == "B" && networks[2].ssid == unusual);
    std::vector<Network> many;
    for (int i = 0; i < 40; ++i) many.push_back({std::to_string(i), -i, true, true});
    assert(sortedNetworks(many).size() == 30);

    ::Store store; ::Radio radio; Controller controller(store, radio);
    controller.begin({}, 0);
    assert(controller.portalActive() && radio.attempts == 0);
    assert(!controller.submit({"invalid", "short"}, 1));
    assert(controller.submit(fresh, 2));
    assert(!controller.submit(old, 3));
    controller.tick(15001); assert(controller.state() == State::connecting);
    controller.tick(15002); assert(controller.state() == State::error);
    assert(store.writes == 0 && controller.portalActive());
    assert(controller.submit(fresh, 15003));
    radio.online = true; controller.tick(15004);
    assert(store.writes == 1 && store.data.ssid == "new");
    assert(controller.state() == State::connected);
    controller.tick(25003); assert(controller.portalActive());
    controller.tick(25004); assert(!controller.portalActive());

    ::Radio rebootRadio; Controller reboot(store, rebootRadio);
    reboot.begin(old, 0);
    assert(rebootRadio.current.ssid == "new");
    reboot.tick(15000); assert(rebootRadio.attempts == 1);
    reboot.tick(45000); assert(rebootRadio.attempts == 2);
    reboot.tick(59999); assert(!reboot.portalActive());
    reboot.tick(60000); assert(reboot.portalActive());
    assert(reboot.submit(old, 60001));
    store.fail = true; rebootRadio.online = true; reboot.tick(60002);
    assert(reboot.state() == State::error && store.data.ssid == "new");
    assert(rebootRadio.current.ssid == "new" && reboot.portalActive());
    reboot.cancel(60003); assert(!reboot.portalActive());
    reboot.tick(120004); assert(!reboot.portalActive());
    reboot.open(); assert(reboot.portalActive());
    rebootRadio.online = true; reboot.tick(120005);
    reboot.cancel(120006); reboot.tick(200000);
    assert(!reboot.portalActive()); // NTP isn't consulted: WLAN alone prevents fallback.

    std::cout << "PASS: credential records/priority, validation, SSID bytes/sort/limits, candidate timeout, save failure, restart, retry, 60s fallback, cancel and 10s close.\n";
}
