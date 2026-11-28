#pragma once

#include <cstdint>

namespace gauge {
enum class ClockEvent { unconfigured, connecting, wifiTimeout, waitingNtp, ntpTimeout,
                        synchronized, disconnected };

class NetworkDriver {
public:
    virtual ~NetworkDriver() = default;
    virtual void connect() = 0;
    virtual void disconnect() = 0;
    virtual bool connected() = 0;
    virtual void startNtp() = 0;
    virtual bool synchronized() = 0;
    virtual void report(ClockEvent event) = 0;
    virtual bool externallyManaged() { return false; }
};

class NetworkClock {
public:
    explicit NetworkClock(NetworkDriver& driver) : driver_(driver) {}

    void begin(bool configured, uint32_t now) {
        configured_ = configured;
        timeValid_ = false;
        ntpStarted_ = false;
        ntpWarning_ = false;
        wasConnected_ = false;
        attempting_ = false;
        if (driver_.externallyManaged()) {
            configured_ = true;
        } else if (configured_) {
            attempt(now);
        } else {
            driver_.report(ClockEvent::unconfigured);
        }
    }

    void tick(uint32_t now) {
        if (!configured_) {
            return;
        }
        const bool connected = driver_.connected();
        if (connected) {
            attempting_ = false;
            if (!ntpStarted_) {
                driver_.startNtp();
                ntpStarted_ = true;
                ntpSince_ = now;
                driver_.report(ClockEvent::waitingNtp);
            }
        } else if (!driver_.externallyManaged()) {
            if (wasConnected_) {
                retrySince_ = now;
                driver_.report(ClockEvent::disconnected);
            }
            if (attempting_ && elapsed(now, attemptSince_, 15000)) {
                driver_.disconnect();
                attempting_ = false;
                retrySince_ = now;
                driver_.report(ClockEvent::wifiTimeout);
            } else if (!attempting_ && elapsed(now, retrySince_, 30000)) {
                attempt(now);
            }
        }
        wasConnected_ = connected;
        if (ntpStarted_ && !timeValid_ && driver_.synchronized()) {
            timeValid_ = true;
            driver_.report(ClockEvent::synchronized);
        }
        if (ntpStarted_ && !timeValid_ && !ntpWarning_ && elapsed(now, ntpSince_, 30000)) {
            ntpWarning_ = true;
            driver_.report(ClockEvent::ntpTimeout);
        }
    }

    bool timeValid() const { return timeValid_; }

private:
    static bool elapsed(uint32_t now, uint32_t since, uint32_t interval) {
        return static_cast<uint32_t>(now - since) >= interval;
    }
    void attempt(uint32_t now) {
        attempting_ = true;
        attemptSince_ = now;
        driver_.report(ClockEvent::connecting);
        driver_.connect();
    }

    NetworkDriver& driver_;
    bool configured_ = false;
    bool timeValid_ = false;
    bool ntpStarted_ = false;
    bool ntpWarning_ = false;
    bool wasConnected_ = false;
    bool attempting_ = false;
    uint32_t attemptSince_ = 0;
    uint32_t retrySince_ = 0;
    uint32_t ntpSince_ = 0;
};
}  // namespace gauge
