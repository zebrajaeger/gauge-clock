#pragma once

#include "portal_logic.h"
#include <map>

namespace portal {
// Incremental bounded parser: no allocations proportional to advertised Content-Length.
class Request {
public:
    bool feed(char c) {
        if (done || error) return false;
        if (!headersDone) {
            if (headers.size() >= 2048) { error = 431; return false; }
            headers += c;
            if (headers.size() >= 4 && headers.compare(headers.size() - 4, 4, "\r\n\r\n") == 0) parseHeaders();
        } else {
            body += c;
            if (body.size() == length) done = true;
        }
        return !error;
    }
    std::string method, path, host, origin, token, body;
    bool done = false;
    unsigned error = 0;
private:
    std::string headers;
    size_t length = 0;
    bool headersDone = false;
    void parseHeaders() {
        const auto firstEnd = headers.find("\r\n");
        const auto a = headers.find(' '), b = headers.find(' ', a + 1);
        if (a == std::string::npos || b == std::string::npos || b >= firstEnd ||
            headers.substr(b + 1, firstEnd - b - 1) != "HTTP/1.1") { error = 400; return; }
        method = headers.substr(0, a); path = headers.substr(a + 1, b - a - 1);
        if (path.size() > 256) { error = 414; return; }
        bool hasLength = false, hasHost = false, hasOrigin = false, hasToken = false;
        std::string contentType;
        size_t pos = firstEnd + 2;
        while (pos < headers.size() - 2) {
            auto end = headers.find("\r\n", pos), colon = headers.find(':', pos);
            if (colon == std::string::npos || colon >= end) { error = 400; return; }
            std::string key = headers.substr(pos, colon - pos);
            for (char& k : key) if (k >= 'A' && k <= 'Z') k += 'a' - 'A';
            size_t start = colon + 1;
            while (start < end && (headers[start] == ' ' || headers[start] == '\t')) ++start;
            std::string value = headers.substr(start, end - start);
            if (key == "content-length") {
                if (hasLength || value.empty() || value.find_first_not_of("0123456789") != std::string::npos) { error = 400; return; }
                hasLength = true;
                for (char digit : value) {
                    length = length * 10 + digit - '0';
                    if (length > 1024) { error = 413; return; }
                }
            } else if (key == "transfer-encoding") { error = 400; return; }
            else if (key == "host") { if (hasHost) { error = 400; return; } hasHost = true; host = value; }
            else if (key == "origin") { if (hasOrigin) { error = 400; return; } hasOrigin = true; origin = value; }
            else if (key == "x-portal-token") { if (hasToken) { error = 400; return; } hasToken = true; token = value; }
            else if (key == "content-type") contentType = value;
            pos = end + 2;
        }
        if (!hasHost) { error = 400; return; }
        if (method != "GET" && method != "POST") { error = 405; return; }
        if (method == "GET" && length) { error = 400; return; }
        if (method == "POST" && (path.find('?') != std::string::npos || !hasLength ||
            contentType != "application/x-www-form-urlencoded")) { error = 400; return; }
        headersDone = true;
        done = length == 0;
        headers.clear();
    }
};

inline bool canonicalHost(const std::string& host) { return host == "192.168.4.1" || host == "192.168.4.1:80"; }
inline bool authorized(const Request& r, const std::string& token) {
    return canonicalHost(r.host) && (r.origin.empty() || r.origin == "http://192.168.4.1" ||
           r.origin == "http://192.168.4.1:80") && !token.empty() && r.token == token;
}
inline bool urlDecode(const std::string& in, std::string& out) {
    out.clear();
    for (size_t i = 0; i < in.size(); ++i) {
        char c = in[i];
        if (c == '+') c = ' ';
        else if (c == '%') {
            if (i + 2 >= in.size()) return false;
            int a = unhex(in[++i]), b = unhex(in[++i]);
            if (a < 0 || b < 0) return false;
            c = static_cast<char>((a << 4) | b);
        }
        if (!c) return false;
        out += c;
    }
    return true;
}
inline bool form(const std::string& body, std::map<std::string, std::string>& fields) {
    fields.clear();
    if (body.size() > 1024) return false;
    size_t pos = 0;
    while (pos < body.size()) {
        const size_t end = body.find('&', pos);
        const auto pair = body.substr(pos, end == std::string::npos ? end : end - pos);
        const auto eq = pair.find('=');
        std::string key, value;
        if (eq == std::string::npos || !urlDecode(pair.substr(0, eq), key) || !urlDecode(pair.substr(eq + 1), value) ||
            fields.count(key) || fields.size() >= 4) return false;
        fields[key] = value;
        if (end == std::string::npos) break;
        pos = end + 1;
    }
    return true;
}
inline std::string jsonString(const std::string& value) {
    std::string out = "\"";
    constexpr char digits[] = "0123456789abcdef";
    for (unsigned char c : value) {
        if (c == '"' || c == '\\') { out += '\\'; out += static_cast<char>(c); }
        else if (c < 32 || c >= 127) { out += "\\u00"; out += digits[c >> 4]; out += digits[c & 15]; }
        else out += static_cast<char>(c);
    }
    return out + '"';
}
}  // namespace portal
