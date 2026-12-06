#pragma once

#include <WiFi.h>
#include <NetworkUdp.h>
#include "credential_store.h"
#include "portal_http.h"
#include "serial_cli.h"

class WifiPortal : public portal::Radio {
public:
    WifiPortal();
    void begin(const char* ssid, const char* password);
    void tick(uint32_t now);
    bool connected() override;
    void connect(const portal::Credentials&) override;
    void disconnect() override;
    void setup();
    void cancel(uint32_t now) { commands_.cancel(now); }
    cli::WifiResult submit(const portal::Credentials& c, uint32_t now) {
        return commands_.submit(c, now, scanning_);
    }
    cli::WifiResult poll() { return commands_.poll(); }
    std::string status();
#ifdef GAUGE_EXPERIMENT_1158
    void experimentRadio(bool enabled);
#endif
private:
    void start();
    void stop();
    void dnsTick();
    void httpTick(uint32_t now);
    void dispatch();
    void respond(unsigned code, const std::string& body, const char* type = "application/json", bool redirect = false);
    bool scan();
    void scanTick();
    std::string networksJson();

    CredentialStore store_;
    portal::Controller controller_;
    cli::WifiCommands commands_;
    NetworkServer server_;
    NetworkUDP dns_;
    NetworkClient client_;
    portal::Request request_;
    std::string response_, token_;
    size_t sent_ = 0;
    uint32_t clientSince_ = 0, lastScan_ = 0;
    uint32_t lastStart_ = 0;
    bool startAttempted_ = false;
    bool active_ = false, scanning_ = false, scanned_ = false;
    std::string scanMessage_ = "Noch kein Scan; manuelle Eingabe möglich.";
    std::vector<portal::Network> networks_;
#ifdef GAUGE_EXPERIMENT_1158
    bool experimentPaused_ = false;
    portal::Credentials experimentCredentials_;
#endif
};
