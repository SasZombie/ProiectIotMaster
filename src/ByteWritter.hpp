#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>

struct ByteWriter
{
    uint8_t *dst;
    size_t capacity;
    size_t pos = 0;
    bool overflow = false;

    bool writeU8(uint8_t v) noexcept
    {
        if (pos + 1 > capacity)
        {
            overflow = true;
            return false;
        }
        dst[pos++] = v;
        return true;
    }

    bool writeFloat(float f) noexcept
    {
        if (pos + 2 > capacity)
        {
            overflow = true;
            return false;
        }

        const float scaled = std::clamp(f * 100.0f, -32768.0f, 32767.0f);
        const auto integerTransform = static_cast<int16_t>(std::lround(scaled));
        const auto raw = static_cast<uint16_t>(integerTransform);

        dst[pos++] = static_cast<uint8_t>((raw >> 8) & 0xFF);
        dst[pos++] = static_cast<uint8_t>(raw & 0xFF);

        return true;
    }

    bool write_bytes(const void *data, size_t len) noexcept
    {
        if (pos + len > capacity)
        {
            overflow = true;
            return false;
        }
        if (len > 0)
        {
            std::memcpy(dst + pos, data, len);
            pos += len;
        }
        return true;
    }

    bool writeStrU8(const char *s) noexcept
    {
        size_t len = std::strlen(s);
        if (len > std::numeric_limits<uint8_t>::max())
        {
            overflow = true;
            return false;
        }
        return writeU8(static_cast<uint8_t>(len)) && write_bytes(s, len);
    }
};