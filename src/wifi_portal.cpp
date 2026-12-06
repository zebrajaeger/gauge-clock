#include "wifi_portal.h"

#include <Preferences.h>
#include <esp_system.h>
#include <lwip/sockets.h>
#include "portal_page.h"
#include "portal_dns.h"

namespace {
const IPAddress apIP(192, 168, 4, 1);
std::string randomText(size_t length) {
    constexpr char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    std::string result;
    while (result.size() < length) {
        const uint32_t random = esp_random();
        if (random < UINT32_MAX - (UINT32_MAX % 62)) result += alphabet[random % 62];
    }
    return result;
}
std::string bytes(const String& s) { return std::string(s.c_str(), s.length()); }
}

WifiPortal::WifiPortal() : controller_(store_, *this), commands_(controller_), server_(apIP, 80) {}

void WifiPortal::begin(const char* ssid, const char* password) {
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(false);
    controller_.begin({ssid, password}, millis());
}
bool WifiPortal::connected() {
    return WiFi.status() == WL_CONNECTED && static_cast<uint32_t>(WiFi.localIP()) != 0;
}
void WifiPortal::connect(const portal::Credentials& c) {
    // Mode ownership is here: never tear down the portal during a retry.
    WiFi.mode(active_ ? WIFI_AP_STA : WIFI_STA);
    WiFi.begin(c.ssid.c_str(), c.password.c_str());
}
void WifiPortal::disconnect() { WiFi.disconnect(false, false); }

#ifdef GAUGE_EXPERIMENT_1158
void WifiPortal::experimentRadio(bool enabled) {
    if (!enabled && !experimentPaused_) {
        // Preserve the actual active network, including provisioned NVS credentials.
        experimentCredentials_ = {bytes(WiFi.SSID()), bytes(WiFi.psk())};
        experimentPaused_ = true;
        WiFi.disconnect(false, false);
        WiFi.mode(WIFI_OFF);
    } else if (enabled && experimentPaused_) {
        experimentPaused_ = false;
        connect(experimentCredentials_);
        experimentCredentials_.clear();
    }
}
#endif

void WifiPortal::start() {
    WiFi.mode(WIFI_AP_STA); // Enables hardware RNG entropy before generating secrets.
    Preferences preferences;
    if (!preferences.begin("gauge-wifi", false)) {
        Serial.println("Setup: NVS unavailable; AP not opened."); return;
    }
    String password = preferences.getString("ap-key", "");
    if (password.length() < 12 || password.length() > 63) {
        password = randomText(16).c_str();
        if (preferences.putString("ap-key", password) != password.length()) {
            preferences.end(); Serial.println("Setup: cannot persist AP key."); return;
        }
    }
    preferences.end();
    char ssid[32];
    snprintf(ssid, sizeof(ssid), "GaugeClock-%06lX", static_cast<unsigned long>(ESP.getEfuseMac() & 0xffffff));
    if (!WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0)) ||
        !WiFi.softAP(ssid, password.c_str(), 1, false, 2)) {
        Serial.println("Setup: AP start failed."); return;
    }
    // Deliberate local-only setup credential output, never home WiFi credentials.
    Serial.printf("Setup AP: %s | WPA2 key: %s | http://192.168.4.1\n", ssid, password.c_str());
    token_ = randomText(32);
    server_.begin();
    server_.setNoDelay(true);
    if (!dns_.begin(apIP, 53)) {
        Serial.println("Setup: AP-only DNS bind failed.");
        server_.end(); WiFi.softAPdisconnect(true); WiFi.mode(WIFI_STA); return;
    }
    active_ = true;
    scan();
}
void WifiPortal::stop() {
    client_.stop(); server_.end(); dns_.stop();
    if (scanning_) WiFi.scanDelete();
    scanning_ = false;
    networks_.clear(); response_.clear(); token_.clear();
    WiFi.softAPdisconnect(false); WiFi.mode(WIFI_STA);
    active_ = false;
    Serial.println("Setup closed.");
}
void WifiPortal::setup() {
    controller_.open();
    if (active_) { stop(); start(); }
}
std::string WifiPortal::status() {
    const char* state = controller_.state() == portal::State::connecting ? "connecting" :
        controller_.state() == portal::State::connected ? "saved" :
        controller_.state() == portal::State::error ? "error" : "idle";
    return std::string("STATUS WiFi=") + (connected() ? "connected" : "disconnected") +
        " setup=" + (controller_.portalActive() ? "open" : "closed") +
        " candidate=" + state + " | " + controller_.message();
}
void WifiPortal::tick(uint32_t now) {
#ifdef GAUGE_EXPERIMENT_1158
    if (experimentPaused_) return;
#endif
    controller_.tick(now);
    commands_.update(); // Capture completion before HTTP may submit another candidate.
    if (controller_.portalActive() && !active_ &&
        (!startAttempted_ || static_cast<uint32_t>(now - lastStart_) >= 10000)) {
        startAttempted_ = true; lastStart_ = now; start();
    }
    if (!controller_.portalActive() && active_) stop();
    if (!active_) return;
    scanTick(); dnsTick(); httpTick(now);
}
bool WifiPortal::scan() {
    const uint32_t now = millis();
    if (scanning_ || controller_.candidateBusy() || (scanned_ && static_cast<uint32_t>(now - lastScan_) < 10000)) return false;
    lastScan_ = now; scanned_ = true;
    WiFi.scanDelete();
    const int result = WiFi.scanNetworks(true, false, false, 120);
    scanning_ = result == WIFI_SCAN_RUNNING;
    scanMessage_ = scanning_ ? "Suche läuft" : "Scan fehlgeschlagen; manuelle Eingabe möglich.";
    return scanning_;
}
void WifiPortal::scanTick() {
    if (!scanning_) return;
    const int count = WiFi.scanComplete();
    if (count == WIFI_SCAN_RUNNING) return;
    scanning_ = false;
    std::vector<portal::Network> results;
    if (count >= 0) {
        for (int i = 0; i < count; ++i) {
            const auto auth = WiFi.encryptionType(i);
            const bool supported = auth == WIFI_AUTH_OPEN || auth == WIFI_AUTH_WPA_PSK ||
                auth == WIFI_AUTH_WPA2_PSK || auth == WIFI_AUTH_WPA_WPA2_PSK ||
                auth == WIFI_AUTH_WPA3_PSK || auth == WIFI_AUTH_WPA2_WPA3_PSK;
            results.push_back({bytes(WiFi.SSID(i)), WiFi.RSSI(i), auth == WIFI_AUTH_OPEN, supported});
        }
        networks_ = portal::sortedNetworks(std::move(results));
        scanMessage_ = networks_.empty() ? "Keine sichtbaren Netze; manuelle Eingabe möglich." : "Stärkstes Signal zuerst";
    } else scanMessage_ = "Scan fehlgeschlagen; manuelle Eingabe möglich.";
    WiFi.scanDelete();
}
std::string WifiPortal::networksJson() {
    std::string json = "{\"message\":" + portal::jsonString(scanMessage_) + ",\"networks\":[";
    bool comma = false;
    for (const auto& n : networks_) {
        if (comma) json += ',';
        comma = true;
        json += "{\"ssid\":" + portal::jsonString(n.ssid) + ",\"hex\":\"" + portal::hex(n.ssid) +
            "\",\"rssi\":" + std::to_string(n.rssi) + ",\"open\":" + (n.open ? "true" : "false") +
            ",\"supported\":" + (n.supported ? "true" : "false") + "}";
    }
    return json + "]}";
}
void WifiPortal::respond(unsigned code, const std::string& body, const char* type, bool redirect) {
    response_ = "HTTP/1.1 " + std::to_string(code) + " Response\r\nConnection: close\r\nCache-Control: no-store\r\n"
        "X-Content-Type-Options: nosniff\r\nReferrer-Policy: no-referrer\r\nContent-Type: " + std::string(type) +
        "\r\nContent-Length: " + std::to_string(body.size()) + "\r\n";
    if (redirect) response_ += "Location: http://192.168.4.1/\r\n";
    response_ += "\r\n" + body; sent_ = 0;
}
void WifiPortal::dispatch() {
    const auto& r = request_;
    const bool api = r.path.compare(0, 5, "/api/") == 0;
    if (r.method == "GET" && !api && (!portal::canonicalHost(r.host) || r.path != "/")) {
        respond(302, "", "text/plain", true); return;
    }
    if (!portal::canonicalHost(r.host)) { respond(403, "{\"message\":\"Invalid host\"}"); return; }
    if (r.method == "GET" && r.path == "/") {
        std::string page(portalPage);
        page.replace(page.find("__PORTAL_TOKEN__"), 16, token_);
        respond(200, page, "text/html; charset=utf-8"); return;
    }
    if (r.method == "GET" && r.path == "/api/networks") { respond(200, networksJson()); return; }
    if (r.method == "GET" && r.path == "/api/status") {
        const char* state = controller_.state() == portal::State::connecting ? "connecting" :
            controller_.state() == portal::State::connected ? "connected" : controller_.state() == portal::State::error ? "error" : "idle";
        respond(200, "{\"state\":\"" + std::string(state) + "\",\"busy\":" +
            (controller_.candidateBusy() ? "true" : "false") + ",\"message\":" + portal::jsonString(controller_.message()) + "}"); return;
    }
    if (r.method != "POST") { respond(404, "{\"message\":\"Not found\"}"); return; }
    if (!portal::authorized(r, token_)) { respond(403, "{\"message\":\"Invalid setup token or origin\"}"); return; }
    if (r.path == "/api/scan") {
        const bool started = scan();
        respond(started ? 202 : 409, started ? "{\"message\":\"Scanning\"}" : "{\"message\":\"Scan busy or limited to once per 10 seconds\"}"); return;
    }
    if (r.path != "/api/connect") { respond(404, "{\"message\":\"Not found\"}"); return; }
    if (scanning_ || controller_.candidateBusy()) { respond(409, "{\"message\":\"Busy; please retry\"}"); return; }
    std::map<std::string, std::string> fields;
    portal::Credentials candidate;
    if (!portal::form(r.body, fields) || !fields.count("password") || fields.count("ssid") == fields.count("ssid_hex")) {
        respond(400, "{\"message\":\"Invalid form\"}"); return;
    }
    candidate.password = fields["password"];
    bool valid = true;
    if (fields.count("ssid_hex")) valid = portal::fromHex(fields["ssid_hex"], candidate.ssid);
    else candidate.ssid = fields["ssid"];
    for (auto& f : fields) std::fill(f.second.begin(), f.second.end(), '\0');
    if (!valid || !candidate.valid()) { candidate.clear(); respond(400, "{\"message\":\"Invalid SSID or WPA password\"}"); return; }
    for (const auto& n : networks_) {
        if (n.ssid == candidate.ssid && !n.supported) {
            candidate.clear(); respond(400, "{\"message\":\"Unsupported network security\"}"); return;
        }
    }
    const bool accepted = controller_.submit(candidate, millis()); candidate.clear();
    respond(accepted ? 202 : 409, accepted ? "{\"message\":\"Connecting; waiting for IP\"}" : "{\"message\":\"Busy\"}");
}
void WifiPortal::httpTick(uint32_t now) {
    if (!client_) {
        client_ = server_.accept();
        if (!client_) return;
        client_.setTimeout(10);
        request_ = portal::Request{}; response_.clear(); sent_ = 0; clientSince_ = now;
        if (client_.localIP() != apIP) { client_.stop(); return; }
    }
    if (static_cast<uint32_t>(now - clientSince_) >= 2000) { client_.stop(); return; }
    if (response_.empty()) {
        // Bounded work per loop, never wait for a missing request byte.
        for (unsigned n = 0; n < 256 && client_.available() && !request_.done && !request_.error; ++n) {
            request_.feed(static_cast<char>(client_.read()));
        }
        if (request_.error) respond(request_.error, "{\"message\":\"Request rejected\"}");
        else if (request_.done) {
            dispatch();
            std::fill(request_.body.begin(), request_.body.end(), '\0'); request_.body.clear();
        }
    }
    if (!response_.empty()) {
        const size_t count = std::min<size_t>(512, response_.size() - sent_);
        const int written = lwip_send(client_.fd(), response_.data() + sent_, count, MSG_DONTWAIT);
        if (written > 0) sent_ += static_cast<size_t>(written);
        else if (written < 0 && errno != EWOULDBLOCK && errno != EAGAIN) client_.stop();
        if (sent_ == response_.size()) client_.stop();
    }
}
void WifiPortal::dnsTick() {
    const int length = dns_.parsePacket();
    if (length <= 0) return;
    uint8_t packet[512];
    if (length > 512) { dns_.clear(); return; }
    const int got = dns_.read(packet, length);
    if (got != length) return;
    const size_t pos = portal::dnsReply(packet, length, sizeof(packet));
    if (!pos) return;
    const auto peer = dns_.remoteIP();
    const auto port = dns_.remotePort();
    dns_.beginPacket(peer, port); dns_.write(packet, pos); dns_.endPacket();
}
