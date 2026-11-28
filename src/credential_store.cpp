#include "credential_store.h"

#include <Preferences.h>

portal::Credentials CredentialStore::load() {
    Preferences preferences;
    if (!preferences.begin("gauge-wifi", true)) return {};
    const size_t size = preferences.getBytesLength("credentials");
    std::vector<uint8_t> bytes;
    if (size == portal::recordSize) {
        bytes.resize(size);
        if (preferences.getBytes("credentials", bytes.data(), size) != size) bytes.clear();
    }
    preferences.end();
    const auto result = portal::decode(bytes);
    std::fill(bytes.begin(), bytes.end(), 0);
    return result;
}

bool CredentialStore::save(const portal::Credentials& credentials) {
    auto bytes = portal::encode(credentials);
    if (bytes.empty()) return false;
    Preferences preferences;
    if (!preferences.begin("gauge-wifi", false)) {
        std::fill(bytes.begin(), bytes.end(), 0);
        return false;
    }
    // Preferences::putBytes performs nvs_set_blob + nvs_commit and checks both.
    const bool saved = preferences.putBytes("credentials", bytes.data(), bytes.size()) == bytes.size();
    preferences.end();
    std::fill(bytes.begin(), bytes.end(), 0);
    return saved;
}
