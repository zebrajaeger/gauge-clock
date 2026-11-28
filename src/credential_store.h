#pragma once

#include "portal_logic.h"

// Only this namespace/record is touched; existing system WiFi/NVS data is not erased.
class CredentialStore : public portal::Store {
public:
    portal::Credentials load() override;
    bool save(const portal::Credentials& credentials) override;
};
