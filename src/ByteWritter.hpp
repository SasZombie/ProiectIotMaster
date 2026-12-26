#include <cstddef>
#include <cstdint>
#include <cstring>

struct ByteWriter {
    uint8_t* dst;
    size_t capacity;
    size_t pos = 0;
    bool overflow = false;

    bool writeU8(uint8_t v) {
        if (pos + 1 > capacity) { overflow = true; return false; }
        dst[pos++] = v;
        return true;
    }

    bool write_bytes(const void* data, size_t len) {
        if (pos + len > capacity) { overflow = true; return false; }
        if (len > 0) {
            std::memcpy(dst + pos, data, len);
            pos += len;
        }
        return true;
    }

    bool writeStrU8(const char* s) {
        size_t len = std::strlen(s);
        if (len > UINT8_MAX) { overflow = true; return false; }
        return writeU8(static_cast<uint8_t>(len)) && write_bytes(s, len);
    }
};