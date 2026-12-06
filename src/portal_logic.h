#pragma once

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace portal {
inline bool validCredentials(const std::string& ssid, const std::string& password) {
    if (ssid.empty() || ssid.size() > 32 || ssid.find('\0') != std::string::npos ||
        password.find('\0') != std::string::npos) return false;
    if (password.empty()) return true;
    if (password.size() == 64) {
        return password.find_first_not_of("0123456789abcdefABCDEF") == std::string::npos;
    }
    if (password.size() < 8 || password.size() > 63) return false;
    // WPA passphrases: printable ASCII, not arbitrary control bytes.
    return std::all_of(password.begin(), password.end(), [](unsigned char c) { return c >= 32 && c <= 126; });
}

struct Credentials {
    std::string ssid, password;
    bool valid() const { return validCredentials(ssid, password); }
    void clear() {
        std::fill(password.begin(), password.end(), '\0');
        password.clear();
        ssid.clear();
    }
};

// Fixed wire format, no ABI-dependent padding or independently committed keys.
constexpr size_t recordSize = 4 + 1 + 1 + 32 + 64;
inline std::vector<uint8_t> encode(const Credentials& c) {
    if (!c.valid()) return {};
    std::vector<uint8_t> out(recordSize, 0);
    out[0] = 'G'; out[1] = 'C'; out[2] = 'W'; out[3] = 1;
    out[4] = static_cast<uint8_t>(c.ssid.size());
    out[5] = static_cast<uint8_t>(c.password.size());
    std::memcpy(out.data() + 6, c.ssid.data(), c.ssid.size());
    std::memcpy(out.data() + 38, c.password.data(), c.password.size());
    return out;
}
inline Credentials decode(const std::vector<uint8_t>& data) {
    if (data.size() != recordSize || data[0] != 'G' || data[1] != 'C' || data[2] != 'W' ||
        data[3] != 1 || data[4] > 32 || data[5] > 64) return {};
    Credentials c{std::string(reinterpret_cast<const char*>(data.data() + 6), data[4]),
                  std::string(reinterpret_cast<const char*>(data.data() + 38), data[5])};
    return c.valid() ? c : Credentials{};
}

class Store {
public:
    virtual ~Store() = default;
    virtual Credentials load() = 0;
    virtual bool save(const Credentials&) = 0;
};

inline Credentials choose(const Credentials& stored, const Credentials& built) {
    return stored.valid() ? stored : (built.valid() ? built : Credentials{});
}

struct Network {
    std::string ssid;
    int rssi;
    bool open;
    bool supported;
};
inline std::vector<Network> sortedNetworks(std::vector<Network> input) {
    std::sort(input.begin(), input.end(), [](const Network& a, const Network& b) {
        return a.rssi != b.rssi ? a.rssi > b.rssi : a.ssid < b.ssid;
    });
    std::vector<Network> result;
    for (const auto& n : input) {
        if (n.ssid.empty() || n.ssid.size() > 32 || n.ssid.find('\0') != std::string::npos) continue;
        bool duplicate = false;
        for (const auto& prior : result) if (n.ssid == prior.ssid) duplicate = true;
        if (!duplicate) result.push_back(n);
        if (result.size() == 30) break;
    }
    return result;
}
inline std::string hex(const std::string& bytes) {
    constexpr char digits[] = "0123456789abcdef";
    std::string out;
    for (unsigned char c : bytes) { out += digits[c >> 4]; out += digits[c & 15]; }
    return out;
}
inline int unhex(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
inline bool fromHex(const std::string& input, std::string& out) {
    out.clear();
    if (input.size() > 64 || input.size() % 2) return false;
    for (size_t i = 0; i < input.size(); i += 2) {
        int a = unhex(input[i]), b = unhex(input[i + 1]);
        if (a < 0 || b < 0) { out.clear(); return false; }
        out += static_cast<char>((a << 4) | b);
    }
    return true;
}

enum class State { idle, connecting, connected, error };
enum class Outcome { none, saved, connectionError, storageError };
class Radio {
public:
    virtual ~Radio() = default;
    virtual bool connected() = 0;
    virtual void connect(const Credentials&) = 0;
    virtual void disconnect() = 0;
};

class Controller {
public:
    Controller(Store& store, Radio& radio) : store_(store), radio_(radio) {}
    void begin(const Credentials& built, uint32_t now) {
        active_ = choose(store_.load(), built);
        offlineSince_ = now;
        if (active_.valid()) attempt(now);
        else open();
    }
    void open() { portal_ = true; suppressed_ = false; }
    void cancel(uint32_t now) {
        if (state_ == State::connecting) {
            radio_.disconnect(); candidate_.clear();
            if (active_.valid()) attempt(now);
        }
        portal_ = false; suppressed_ = true; state_ = State::idle;
    }
    bool submit(const Credentials& c, uint32_t now) {
        if (!portal_ || state_ == State::connecting || state_ == State::connected || !c.valid()) return false;
        radio_.disconnect();
        attempting_ = false;
        candidate_ = c;
        state_ = State::connecting;
        outcome_ = Outcome::none;
        message_ = "Connecting";
        since_ = now;
        radio_.connect(candidate_);
        return true;
    }
    void tick(uint32_t now) {
        const bool online = radio_.connected();
        if (online) { offlineSince_ = now; suppressed_ = false; }
        if (state_ == State::connecting) {
            if (online) {
                if (store_.save(candidate_)) {
                    active_.clear(); active_ = candidate_; candidate_.clear();
                    state_ = State::connected; message_ = "Saved. Setup closes in 10 seconds."; since_ = now;
                    outcome_ = Outcome::saved;
                } else fail("Storage error; previous settings retained", now, Outcome::storageError);
            } else if (elapsed(now, since_, 15000)) fail("Connection failed; check network and password", now, Outcome::connectionError);
            return;
        }
        if (state_ == State::connected && elapsed(now, since_, 10000)) {
            portal_ = false; state_ = State::idle;
        }
        if (!online && !suppressed_ && elapsed(now, offlineSince_, 60000)) open();
        if (online) { attempting_ = false; return; }
        if (!active_.valid()) return;
        if (attempting_ && elapsed(now, since_, 15000)) {
            radio_.disconnect(); attempting_ = false; retrySince_ = now;
        } else if (!attempting_ && elapsed(now, retrySince_, 30000)) attempt(now);
    }
    bool portalActive() const { return portal_; }
    bool candidateBusy() const { return state_ == State::connecting || state_ == State::connected; }
    State state() const { return state_; }
    Outcome outcome() const { return outcome_; }
    const char* message() const { return message_; }
private:
    static bool elapsed(uint32_t n, uint32_t s, uint32_t d) { return static_cast<uint32_t>(n - s) >= d; }
    void attempt(uint32_t now) { since_ = now; attempting_ = true; radio_.connect(active_); }
    void fail(const char* message, uint32_t now, Outcome outcome) {
        outcome_ = outcome;
        radio_.disconnect(); candidate_.clear(); state_ = State::error; message_ = message;
        if (active_.valid()) attempt(now);
    }
    Store& store_;
    Radio& radio_;
    Credentials active_, candidate_;
    State state_ = State::idle;
    Outcome outcome_ = Outcome::none;
    const char* message_ = "Choose a network";
    bool portal_ = false, suppressed_ = false, attempting_ = false;
    uint32_t since_ = 0, retrySince_ = 0, offlineSince_ = 0;
};
}  // namespace portal
