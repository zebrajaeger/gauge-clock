#pragma once

#include <array>
#include <cstdio>
#include "gauge_logic.h"
#include "portal_logic.h"

namespace cli {
struct Overrides {
    bool hourActive = false, minuteActive = false;
    unsigned hour = 0, minute = 0;
    gauge::Fractions apply(gauge::Fractions automatic) const {
        return {hourActive ? hour / 24.0 : automatic.hours,
                minuteActive ? minute / 60.0 : automatic.minutes};
    }
};

enum class WifiResult { none, pending, busy, invalid, saved, connectionError, storageError, cancelled };
inline const char* wifiMessage(WifiResult result) {
    switch (result) {
        case WifiResult::pending: return "PENDING WiFi: connecting; not saved yet";
        case WifiResult::busy: return "ERROR WiFi: busy; retry later";
        case WifiResult::invalid: return "ERROR WiFi: invalid credentials";
        case WifiResult::saved: return "OK WiFi: saved persistently";
        case WifiResult::connectionError: return "ERROR WiFi: connection failed; previous settings retained";
        case WifiResult::storageError: return "ERROR WiFi: storage failed; previous settings retained";
        case WifiResult::cancelled: return "OK WiFi: cancelled";
        default: return "";
    }
}

// Shares the portal's candidate lifecycle; no second radio or persistence path.
class WifiCommands {
public:
    explicit WifiCommands(portal::Controller& controller) : controller_(controller) {}
    WifiResult submit(const portal::Credentials& c, uint32_t now, bool scanning = false) {
        if (scanning || controller_.candidateBusy()) return WifiResult::busy;
        if (!c.valid()) return WifiResult::invalid;
        controller_.open();
        if (!controller_.submit(c, now)) return WifiResult::busy;
        pending_ = true;
        return WifiResult::pending;
    }
    void cancel(uint32_t now) {
        if (pending_) completion_ = WifiResult::cancelled;
        pending_ = false;
        controller_.cancel(now);
    }
    void update() {
        if (pending_ && controller_.state() != portal::State::connecting) {
            completion_ = controller_.state() == portal::State::connected ? WifiResult::saved :
                controller_.outcome() == portal::Outcome::storageError ? WifiResult::storageError :
                WifiResult::connectionError;
            pending_ = false;
        }
    }
    WifiResult poll() {
        update();
        const auto result = completion_;
        completion_ = WifiResult::none;
        return result;
    }
private:
    portal::Controller& controller_;
    bool pending_ = false;
    WifiResult completion_ = WifiResult::none;
};

struct Snapshot {
    bool timeValid = false, pwmReady = false;
    gauge::Fractions automatic{0, 0};
};
class Backend {
public:
    virtual ~Backend() = default;
    virtual int available() = 0;
    virtual char read() = 0;
    virtual void line(const char*) = 0;
    virtual Snapshot snapshot() = 0;
    virtual void wifiSetup() = 0;
    virtual void wifiCancel(uint32_t now) = 0;
    virtual WifiResult wifiSubmit(const portal::Credentials&, uint32_t now) = 0;
    virtual WifiResult wifiPoll() = 0;
    virtual std::string wifiStatus() = 0;
};

class Console {
public:
    explicit Console(Backend& backend) : backend_(backend) {}
    const Overrides& overrides() const { return overrides_; }
    void tick(uint32_t now) {
        const auto completion = backend_.wifiPoll();
        if (completion != WifiResult::none) backend_.line(wifiMessage(completion));
        for (unsigned n = 0; n < 64 && backend_.available(); ++n) feed(backend_.read(), now);
    }
private:
    static void wipe(std::string& text) {
        std::fill(text.begin(), text.end(), '\0'); text.clear();
    }
    void clearLine() {
        // Volatile writes keep the bounded secret-buffer wipe observable.
        volatile char* p = buffer_.data();
        for (size_t i = 0; i < buffer_.size(); ++i) p[i] = 0;
        length_ = 0; rejected_ = false; cr_ = false;
    }
    void feed(char c, uint32_t now) {
        if (c == '\n') {
            if (rejected_) backend_.line("ERROR Invalid or overlong command; use help");
            else if (length_) execute(now);
            clearLine(); return;
        }
        if (rejected_) return;
        if (cr_) { rejected_ = true; return; }
        if (c == '\r') { cr_ = true; return; }
        const auto byte = static_cast<unsigned char>(c);
        if (byte < 32 || byte == 127 || length_ == 256) { rejected_ = true; return; }
        buffer_[length_++] = c;
    }
    bool tokenize(std::array<std::string, 4>& args, std::array<bool, 4>& quoted, size_t& count) {
        size_t pos = 0;
        while (pos < length_) {
            while (pos < length_ && buffer_[pos] == ' ') ++pos;
            if (pos == length_) break;
            if (count == args.size()) return false;
            auto& out = args[count];
            quoted[count] = buffer_[pos] == '"';
            if (quoted[count]) {
                ++pos;
                bool closed = false;
                while (pos < length_) {
                    char c = buffer_[pos++];
                    if (c == '"') { closed = true; break; }
                    if (c == '\\') {
                        if (pos == length_) return false;
                        c = buffer_[pos++];
                        if (c != '"' && c != '\\') return false;
                    }
                    out += c;
                }
                if (!closed || (pos < length_ && buffer_[pos] != ' ')) return false;
            } else {
                while (pos < length_ && buffer_[pos] != ' ') {
                    const char c = buffer_[pos++];
                    if (c == '"' || c == '\\') return false;
                    out += c;
                }
            }
            ++count;
        }
        return true;
    }
    static bool number(const std::string& text, unsigned max, unsigned& result) {
        if (text.empty()) return false;
        result = 0;
        for (char c : text) {
            if (c < '0' || c > '9') return false;
            result = result * 10 + static_cast<unsigned>(c - '0');
            if (result > max) return false;
        }
        return true;
    }
    void status() {
        const auto s = backend_.snapshot();
        const auto effective = overrides_.apply(s.automatic);
        char text[240];
        std::snprintf(text, sizeof(text), "STATUS time=%s PWM=%s | hour=%s %.3f | minute=%s %.3f",
            s.timeValid ? "valid" : "waiting", s.pwmReady ? "ready" : "disabled",
            overrides_.hourActive ? "manual" : "auto", effective.hours * 24,
            overrides_.minuteActive ? "manual" : "auto", effective.minutes * 60);
        backend_.line(text);
        backend_.line(backend_.wifiStatus().c_str());
    }
    void execute(uint32_t now) {
        std::array<std::string, 4> args;
        std::array<bool, 4> quoted{};
        size_t count = 0;
        const bool parsed = tokenize(args, quoted, count);
        bool ok = false;
        unsigned hour = 0, minute = 0;
        if (parsed && count && !quoted[0] && (count < 2 || !quoted[1])) {
            if (count == 1 && args[0] == "help") {
                backend_.line("help | status | time set <hours> <minutes> | time hour <hours> | time minute <minutes> | time auto");
                backend_.line("Hours 0..24, minutes 0..60: unsigned decimal integers; fixed instrument values, not system time.");
                backend_.line("Overrides are RAM-only until time auto or reset; other channels remain automatic.");
                backend_.line("wifi setup | wifi cancel | wifi set \"<ssid>\" \"<password>\"");
                backend_.line("WiFi: quote both arguments; spaces preserved; escapes: \\\" and \\\\ only; empty password: \"\".");
                backend_.line("Example: wifi set \"Test network\" \"fake-password\"; persistent only after IP + successful save.");
                ok = true;
            } else if (count == 1 && args[0] == "status") { status(); ok = true;
            } else if (args[0] == "time") {
                if (count == 2 && args[1] == "auto") { overrides_ = {}; ok = true;
                } else if (count == 4 && args[1] == "set" && !quoted[2] && !quoted[3] &&
                           number(args[2], 24, hour) && number(args[3], 60, minute)) {
                    overrides_ = {true, true, hour, minute}; ok = true;
                } else if (count == 3 && !quoted[2]) {
                    if (args[1] == "hour" && number(args[2], 24, hour)) {
                        overrides_.hourActive = true; overrides_.hour = hour; ok = true;
                    } else if (args[1] == "minute" && number(args[2], 60, minute)) {
                        overrides_.minuteActive = true; overrides_.minute = minute; ok = true;
                    }
                }
                if (ok) backend_.line("OK Instrument mode updated; effective at next display tick");
            } else if (args[0] == "wifi") {
                if (count == 2 && args[1] == "setup") {
                    backend_.wifiSetup(); backend_.line("OK WiFi setup requested"); ok = true;
                } else if (count == 2 && args[1] == "cancel") {
                    backend_.wifiCancel(now); backend_.line("OK WiFi setup closed"); ok = true;
                } else if (count == 4 && args[1] == "set" && quoted[2] && quoted[3]) {
                    portal::Credentials c{args[2], args[3]};
                    const auto result = c.valid() ? backend_.wifiSubmit(c, now) : WifiResult::invalid;
                    c.clear(); backend_.line(wifiMessage(result)); ok = true;
                }
            }
        }
        if (!ok) backend_.line("ERROR Invalid command or arguments; use help");
        for (auto& arg : args) wipe(arg);
    }
    Backend& backend_;
    Overrides overrides_;
    std::array<char, 256> buffer_{};
    size_t length_ = 0;
    bool rejected_ = false, cr_ = false;
};
} // namespace cli
