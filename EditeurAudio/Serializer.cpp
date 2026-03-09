#include "Serializer.h"
#include <windows.h>
#include <fstream>
#include <cstring>
#include <vector>

#pragma pack(push,1)
struct WaveFileFormatHeader {
    char ckID[4];
    uint32_t cksize;
    char WAVEID[4];
};

struct FormatChunk {
    char ckID[4];
    uint32_t cksize;
    uint16_t wFormatTag;
    uint16_t nChannels;
    uint32_t nSamplesPerSec;
    uint32_t nAvgBytesPerSec;
    uint16_t nBlockAlign;
    uint16_t wBitsPerSample;
};

struct DataChunkHeader {
    char subckID[4];
    uint32_t subckSize;
};
#pragma pack(pop)

Serializer::Serializer(const uint8_t* data, uint32_t size,
                       uint16_t format, uint16_t channels,
                       uint32_t samplesPerSec, uint16_t bitsPerSample) : 
    m_data(data), 
    m_size(size), 
    m_format(format), 
    m_channels(channels),
    m_samplesPerSec(samplesPerSec), 
    m_bitsPerSample(bitsPerSample)
{}

bool Serializer::SerializeToFile(const std::string& path) const {
    std::ofstream out(path, std::ios::binary);
    if (!out) return false;

    WaveFileFormatHeader riff{};
    std::memcpy(riff.ckID, "RIFF", 4);
    uint32_t fileSize = 36 + m_size;
    riff.cksize = fileSize;
    std::memcpy(riff.WAVEID, "WAVE", 4);

    FormatChunk fmt{};
    std::memcpy(fmt.ckID, "fmt ", 4);
    fmt.cksize = 16;

    fmt.wFormatTag = m_format;
    fmt.nChannels = m_channels;
    fmt.nSamplesPerSec = m_samplesPerSec;
    fmt.nAvgBytesPerSec = (m_samplesPerSec * m_channels * m_bitsPerSample) / 8;
    fmt.nBlockAlign = (m_channels * m_bitsPerSample) / 8;
    fmt.wBitsPerSample = m_bitsPerSample;

    DataChunkHeader datahdr{};
    std::memcpy(datahdr.subckID, "data", 4);
    datahdr.subckSize = m_size;

    out.write(reinterpret_cast<const char*>(&riff), sizeof(riff));
    out.write(reinterpret_cast<const char*>(&fmt), sizeof(fmt));
    out.write(reinterpret_cast<const char*>(&datahdr), sizeof(datahdr));
    if (m_size) {
        out.write(reinterpret_cast<const char*>(m_data), m_size);
    }

    return out.good();
}
