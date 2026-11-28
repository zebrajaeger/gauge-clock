#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace portal {
// Return bounded response length, or zero for unsupported/malformed queries.
inline size_t dnsReply(uint8_t* packet, size_t length, size_t capacity) {
    if (length < 17 || length > capacity || (packet[2] & 0x80) || packet[4] != 0 || packet[5] != 1) return 0;
    size_t pos = 12;
    while (pos < length && packet[pos]) {
        const auto label = packet[pos++];
        if (label > 63 || pos + label >= length) return 0;
        pos += label;
    }
    if (pos + 5 > length) return 0;
    ++pos;
    const bool typeA = packet[pos] == 0 && packet[pos + 1] == 1 && packet[pos + 2] == 0 && packet[pos + 3] == 1;
    pos += 4;
    if (pos + 16 > capacity) return 0;
    packet[2] = 0x81; packet[3] = 0x80;
    packet[6] = 0; packet[7] = typeA ? 1 : 0;
    packet[8] = packet[9] = packet[10] = packet[11] = 0;
    if (typeA) {
        const uint8_t answer[] = {0xc0, 0x0c, 0, 1, 0, 1, 0, 0, 0, 30, 0, 4, 192, 168, 4, 1};
        std::memcpy(packet + pos, answer, sizeof(answer)); pos += sizeof(answer);
    }
    return pos;
}
}
