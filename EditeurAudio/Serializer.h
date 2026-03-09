#pragma once
#include <cstdint>
#include <string>

class Serializer {
public:
    Serializer() = default;
    Serializer(const uint8_t* data, uint32_t size,
               uint16_t format, uint16_t channels,
               uint32_t samplesPerSec, uint16_t bitsPerSample);

    bool SerializeToFile(const std::string& path) const;

private:
    const uint8_t* m_data;
    uint32_t m_size;
    uint16_t m_format;
    uint16_t m_channels;
    uint32_t m_samplesPerSec;
    uint16_t m_bitsPerSample;
};
