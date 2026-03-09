#include "WAVEditor.h"
#include "Serializer.h"
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <cstring>
#include <iostream>
#include <vector>
#include <cmath>

uint32_t WAVEditor::ConvertTo_SampleperSec_x_Sec(uint32_t seconds) {
    if (m_parser.GetDataSize() != 0)
		return (uint32_t)m_parser.Getfmt().SamplesPerSec * seconds;
}

WAVEditor::WAVEditor(uint16_t numChannels,
    uint16_t bitsPerSample,
    const std::vector<uint8_t>& audioData)
    : m_numChannels(numChannels),
    m_bitsPerSample(bitsPerSample),
    m_audioData(audioData)
{
    m_frameSize = m_numChannels * (m_bitsPerSample / 8);
    m_Player = new XAudio2Player();
    m_Player->Init();
}



WAVEditor::WAVEditor() {
    m_Player = new XAudio2Player();
    m_Player->Init();
}

WAVEditor::~WAVEditor() {
    if (m_Player) {
        m_Player->Stop();
        delete m_Player;
        m_Player = nullptr;
    }
}

void WAVEditor::Init(uint16_t numChannels,
    uint16_t bitsPerSample,
    const std::vector<uint8_t>& audioData) {
    m_numChannels = numChannels;
    m_bitsPerSample = bitsPerSample;
    m_audioData = audioData;
    m_frameSize = m_numChannels * (m_bitsPerSample / 8);
}

void WAVEditor::GenerateWave(sf::VertexArray& waveform)
{
    std::vector<int32_t> sa;
    for (size_t i = 0; i + 1 < m_audioData.size(); i += 4)
    {
        int32_t sample =
            static_cast<int32_t>(
                m_audioData[i] |
                (m_audioData[i + 1] << 8) |
                (m_audioData[i + 2] << 16) |
                (m_audioData[i + 3] << 24)
                );
        sa.push_back(sample);
    }

    size_t sampleCount = sa.size();
    size_t samplesPerPixel = sampleCount / 1040;

    waveform.setPrimitiveType(sf::PrimitiveType::Lines);
    waveform.clear();

    for (int x = 0; x < 1040; ++x)
    {
        size_t start = x * samplesPerPixel;
        size_t end = start + samplesPerPixel;

        float min = 0.f;
        float max = 0.f;

        for (size_t i = start; i < end && i < sampleCount; i += m_numChannels)
        {
            float s = sa[i] / 2147483648.0f;
            if (s < min) min = s;
            if (s > max) max = s;
        }

        float y1 = 200 / 2.f - max * (200 / 2.f);
        float y2 = 200 / 2.f - min * (200 / 2.f);

        sf::Vertex v1;
        v1.position = { static_cast<float>(x + 223), y1 + 110 };
        v1.color = sf::Color::Blue;

        sf::Vertex v2;
        v2.position = { static_cast<float>(x + 223), y2 + 110};
        v2.color = sf::Color::Blue;

        waveform.append(v1);
        waveform.append(v2);
    }
}

uint32_t WAVEditor::getFrameCount() const {
    return static_cast<uint32_t>(m_audioData.size() / m_frameSize);
}

uint16_t WAVEditor::getFrameSize() const {
    return m_frameSize;
}

bool WAVEditor::save(std::string& output)
{
    //m_parser.Reserialize(output);
    if (!m_audioData.empty()) {
        Serializer s(m_audioData.data(), m_audioData.size(), m_parser.Getfmt().Format, m_parser.Getfmt().Channels, m_parser.Getfmt().SamplesPerSec, m_parser.Getfmt().BitsPerSample);
        return s.SerializeToFile(output);
    }
    return false;
}

void WAVEditor::cut(uint32_t startFrame, uint32_t endFrame) {
    if (startFrame >= endFrame) return;
    uint32_t start = ConvertTo_SampleperSec_x_Sec(startFrame);
    uint32_t end = ConvertTo_SampleperSec_x_Sec(endFrame);
    const uint32_t totalFrames = getFrameCount();
    if (start >= totalFrames) return;

    end = std::min<uint32_t>(end, totalFrames);

    const size_t startByte = start * m_frameSize;
    const size_t endByte = end * m_frameSize;

    m_saveData.assign(
        m_audioData.begin() + startByte,
        m_audioData.begin() + endByte
    );

    m_audioData.erase(
        m_audioData.begin() + startByte,
        m_audioData.begin() + endByte
    );
}

void WAVEditor::copy(uint32_t startFrame, uint32_t endFrame) {
    if (startFrame >= endFrame) return;
    uint32_t start = ConvertTo_SampleperSec_x_Sec(startFrame);
    uint32_t end = ConvertTo_SampleperSec_x_Sec(endFrame);
    const uint32_t totalFrames = getFrameCount();

    if (start >= totalFrames) return;
    end = min(end, totalFrames);

    const size_t startByte = start * m_frameSize;
    const size_t endByte = end * m_frameSize;

    m_saveData.assign(
        m_audioData.begin() + startByte,
        m_audioData.begin() + endByte
    );
}

void WAVEditor::revert(uint32_t startFrame, uint32_t endFrame)
{
    if (startFrame >= endFrame) return;

    uint32_t start = ConvertTo_SampleperSec_x_Sec(startFrame);
    uint32_t endsec = ConvertTo_SampleperSec_x_Sec(endFrame);
    const uint32_t totalFrames = getFrameCount();
    if (start >= totalFrames) return;
    endsec = min(endsec, totalFrames);

    const size_t startByte = start * m_frameSize;
    const size_t endByte = endsec * m_frameSize;

    auto begin = m_audioData.begin() + startByte;
    auto end = m_audioData.begin() + endByte;

    while (begin < end - m_frameSize) {
        end -= m_frameSize;
        std::swap_ranges(begin, begin + m_frameSize, end);
        begin += m_frameSize;
    }
}

void WAVEditor::revertSaveData()
{
    if (m_saveData.empty()) return;

    auto begin = m_saveData.begin();
    auto end = m_saveData.end();

    while (begin < end - m_frameSize) {
        end -= m_frameSize;
        std::swap_ranges(begin, begin + m_frameSize, end);
        begin += m_frameSize;
    }
}

void WAVEditor::paste(uint32_t position) {
    if (m_saveData.empty()) return;

    const size_t insertByte = position * m_frameSize;
    if (insertByte > m_audioData.size()) return;

    m_audioData.insert(
        m_audioData.begin() + insertByte,
        m_saveData.begin(),
        m_saveData.end()
    );
}

void WAVEditor::mute(uint32_t startFrame, uint32_t endFrame) {
    if (startFrame >= endFrame) return;

    uint32_t start = ConvertTo_SampleperSec_x_Sec(startFrame);
    uint32_t end = ConvertTo_SampleperSec_x_Sec(endFrame);
    const uint32_t totalFrames = getFrameCount();

    if (start >= totalFrames) return;

    end = std::min<uint32_t>(end, totalFrames);

    const size_t startByte = start * m_frameSize;
    const size_t byteCount = (end - start) * m_frameSize;

    std::memset(m_audioData.data() + startByte, 0, byteCount);
}

void WAVEditor::Amplify(uint32_t startFrame, uint32_t endFrame , float ampl) {
    if (startFrame >= endFrame) return;
    uint32_t start = ConvertTo_SampleperSec_x_Sec(startFrame);
    uint32_t end = ConvertTo_SampleperSec_x_Sec(endFrame);

    const uint32_t totalFrames = getFrameCount();
    if (start >= totalFrames) return;

    end = std::min<uint32_t>(end, totalFrames);

    const size_t startByte = start * m_frameSize;
    const size_t byteCount = (end - start) * m_frameSize;
    size_t count = startByte;

    while (count < byteCount) {
        m_audioData[count] = static_cast<uint8_t>(m_audioData[count] * ampl);
        count++;
    }

}

void WAVEditor::FadeIn(uint32_t startFrame, uint32_t duration)
{
    if (duration == 0) return;

    uint32_t start = ConvertTo_SampleperSec_x_Sec(startFrame);
    uint32_t end = start + ConvertTo_SampleperSec_x_Sec(duration);

    const uint32_t totalFrames = getFrameCount();
    if (start >= totalFrames) return;

    end = std::min< uint32_t>(end, totalFrames);

    int16_t* samples = reinterpret_cast<int16_t*>(m_audioData.data());

    for (uint32_t frame = start; frame < end; ++frame) {
        float ampl = static_cast<float>(frame - start) / (end - start);

        for (uint32_t chanel = 0; chanel < m_numChannels; ++chanel) {
            size_t idx = frame * m_numChannels + chanel;
            float temp = samples[idx] * ampl;

            if (temp > INT16_MAX) temp = INT16_MAX;
            else if (temp < INT16_MIN) temp = INT16_MIN;

            samples[idx] = static_cast<int16_t>(temp);
        }
    }
}
void WAVEditor::FadeOut(uint32_t startFrame, uint32_t duration)
{
    if (duration == 0) return;

    uint32_t start = ConvertTo_SampleperSec_x_Sec(startFrame);
    uint32_t end = start + ConvertTo_SampleperSec_x_Sec(duration);

    const uint32_t totalFrames = getFrameCount();
    if (start >= totalFrames) return;

    end = std::min< uint32_t>(end, totalFrames);

    int16_t* samples = reinterpret_cast<int16_t*>(m_audioData.data());

    for (uint32_t frame = start; frame < end; ++frame) {
        float ampl = 1.0f - static_cast<float>(frame - start) / (end - start);

        for (uint32_t chanel = 0; chanel < m_numChannels; ++chanel) {
            size_t idx = frame * m_numChannels + chanel;
            float temp = samples[idx] * ampl;

            if (temp > INT16_MAX) temp = INT16_MAX;
            else if (temp < INT16_MIN) temp = INT16_MIN;

            samples[idx] = static_cast<int16_t>(temp);
        }
    }
}
void WAVEditor::Normalize(float targetDB)
{
    if (m_audioData.empty()) return;

    float targetGain = std::pow(10.0f, targetDB / 20.0f);

    if (m_bitsPerSample == 16)
    {
        int16_t* samples = reinterpret_cast<int16_t*>(m_audioData.data());
        size_t totalSamples = m_audioData.size() / sizeof(int16_t);

        int16_t maxVal = 0;
        for (size_t i = 0; i < totalSamples; ++i)
        {
            if (std::abs(samples[i]) > maxVal) 
            {
                maxVal = std::abs(samples[i]);
            }
        }

        if (maxVal == 0) return;

        float factor = targetGain * INT16_MAX / maxVal;

        for (size_t i = 0; i < totalSamples; ++i)
        {
            float temp = samples[i] * factor;

            if (temp > INT16_MAX) 
            {
                temp = INT16_MAX;
            }
            else if (temp < INT16_MIN) 
            {
                temp = INT16_MIN;
            }

            samples[i] = static_cast<int16_t>(temp);
        }
    }
    else if (m_bitsPerSample == 32)
    {
        int32_t* samples = reinterpret_cast<int32_t*>(m_audioData.data());
        size_t totalSamples = m_audioData.size() / sizeof(int32_t);

        int32_t maxVal = 0;
        for (size_t i = 0; i < totalSamples; ++i) 
        {
            if (std::abs(samples[i]) > maxVal) 
            {
                maxVal = std::abs(samples[i]);
            }
        }

        if (maxVal == 0) return;

        float factor = targetGain * INT32_MAX / maxVal;

        for (size_t i = 0; i < totalSamples; ++i)
        {
            float temp = samples[i] * factor;

            if (temp > INT32_MAX) 
            {
                temp = INT32_MAX;
            }
            else if (temp < INT32_MIN)
            {
                temp = INT32_MIN;
            }

            samples[i] = static_cast<int32_t>(temp);
        }
    }
}

void WAVEditor::Speed(float factor)
{
    if (factor <= 0.0f) return; 

    m_wfx.nSamplesPerSec *= factor;
    m_wfx.nAvgBytesPerSec = m_wfx.nSamplesPerSec * m_wfx.nChannels * m_wfx.wBitsPerSample / 8;
    m_wfx.nBlockAlign = m_wfx.nChannels * m_wfx.wBitsPerSample / 8;
}

void WAVEditor::Echo(float delaySeconds, float decay, int repetitions)
{
    if (m_audioData.empty() || decay <= 0.f || repetitions <= 0) return;

    size_t totalFrames = getFrameCount();
    size_t delayFrames = static_cast<size_t>(delaySeconds * m_wfx.nSamplesPerSec);

    if (delayFrames == 0) return;

    const size_t totalSamples = totalFrames * m_numChannels; // samples = frames * channels

    if (m_bitsPerSample == 16)
    {
        int16_t* samples = reinterpret_cast<int16_t*>(m_audioData.data());

        std::vector<float> orig(totalSamples);
        for (size_t i = 0; i < totalSamples; ++i)
            orig[i] = static_cast<float>(samples[i]) / 32768.0f;

        for (int rep = 1; rep <= repetitions; ++rep)
        {
            size_t offset = static_cast<size_t>(rep) * delayFrames * m_numChannels;
            float factor = std::pow(decay, rep);

            if (offset >= totalSamples) break;

            for (size_t i = 0; i + offset < totalSamples; ++i)
            {
                float current = static_cast<float>(samples[i + offset]) / 32768.0f;
                float added = orig[i] * factor;
                float out = current + added;

                if (out > 1.0f) out = 1.0f;
                if (out < -1.0f) out = -1.0f;

                int32_t iv = static_cast<int32_t>(std::lround(out * 32767.0f));
                if (iv > INT16_MAX) iv = INT16_MAX;
                if (iv < INT16_MIN) iv = INT16_MIN;
                samples[i + offset] = static_cast<int16_t>(iv);
            }
        }
    }
    else if (m_bitsPerSample == 32)
    {
        int32_t* samples = reinterpret_cast<int32_t*>(m_audioData.data());

        std::vector<float> orig(totalSamples);
        for (size_t i = 0; i < totalSamples; ++i)
            orig[i] = static_cast<float>(samples[i]) / 2147483648.0f;

        for (int rep = 1; rep <= repetitions; ++rep)
        {
            size_t offset = static_cast<size_t>(rep) * delayFrames * m_numChannels;
            float factor = std::pow(decay, rep);

            if (offset >= totalSamples) break;

            for (size_t i = 0; i + offset < totalSamples; ++i)
            {
                float current = static_cast<float>(samples[i + offset]) / 2147483648.0f;
                float added = orig[i] * factor;
                float out = current + added;

                if (out > 1.0f) out = 1.0f;
                if (out < -1.0f) out = -1.0f;

                int64_t iv = static_cast<int64_t>(std::lround(out * 2147483647.0f));
                if (iv > INT32_MAX) iv = INT32_MAX;
                if (iv < INT32_MIN) iv = INT32_MIN;
                samples[i + offset] = static_cast<int32_t>(iv);
            }
        }
    }
}


WAVEditor::OpenResult WAVEditor::openFile(const std::filesystem::path& path) {

    if (m_parser.Getfilename() == "")
        m_parser.Getfilename() = path;

    else if (m_parser.Getfilename() == path)
        return OpenResult::AlreadyOpen;

    if (m_Player) {
        m_Player->RequestStop();
    }

    m_audioData.clear();

    if (!m_parser.Parse(path.string())) {
        std::cerr << "Failed to parse WAV: " << path << std::endl;
        return OpenResult::Failed;
    }

    m_audioData = m_parser.GetData();
    auto fmt = m_parser.Getfmt();
    m_numChannels = fmt.Channels;
    m_bitsPerSample = fmt.BitsPerSample;
    m_frameSize = m_numChannels * (m_bitsPerSample / 8);

    m_wfx.wFormatTag = WAVE_FORMAT_PCM;
    m_wfx.nChannels = fmt.Channels;
    m_wfx.nSamplesPerSec = fmt.SamplesPerSec;
    m_wfx.wBitsPerSample = fmt.BitsPerSample;
    m_wfx.nBlockAlign = fmt.BlockAlign;
    m_wfx.nAvgBytesPerSec = fmt.AvgBytesPerSec;
    m_wfx.cbSize = 0;

    m_currentFile = path;

    GenerateWave(mWaveform);

    return OpenResult::Parsed;
}

void WAVEditor::play() {
    if (m_audioData.empty() || !m_Player) return;
    m_Player->PlayMusic(m_audioData, static_cast<uint32_t>(m_audioData.size()), m_wfx);
}

void WAVEditor::stop() {
    if (!m_Player) return;
    m_Player->RequestStop();
}

bool WAVEditor::MixWithFile(const std::filesystem::path& otherPath, float weightA, float weightB)
{
    WAVParser otherParser;
    if (!otherParser.Parse(otherPath.string())) {
        std::cerr << "MixWithFile: failed to parse other WAV: " << otherPath << std::endl;
        return false;
    }

    auto otherData = otherParser.GetData();
    auto otherFmt = otherParser.Getfmt();

    auto fmt = m_parser.Getfmt();
    if (fmt.SamplesPerSec != otherFmt.SamplesPerSec || fmt.BitsPerSample != otherFmt.BitsPerSample || fmt.Channels != otherFmt.Channels) {
        std::cerr << "MixWithFile: incompatible formats (must have same sample rate, bits per sample or channels)" << std::endl;
        return false;
    }

    if (fmt.BitsPerSample != 16) {
        std::cerr << "MixWithFile: only 16-bit PCM supported " << std::endl;
        return false;
    }

    size_t bytesPerSample = fmt.BitsPerSample / 8;

    size_t frameSize = fmt.Channels * bytesPerSample;

    size_t framesA = m_audioData.size() / frameSize;
    size_t framesB = otherData.size() / frameSize;
    size_t outFrames = max(framesA, framesB);

    std::vector<uint8_t> outBuffer;
    outBuffer.resize(outFrames * frameSize);

    // mix per frame and per channel
    for (size_t f = 0; f < outFrames; ++f) {
        for (size_t ch = 0; ch < fmt.Channels; ++ch) {
            int32_t sampleA = 0;
            int32_t sampleB = 0;

            if (f < framesA) {
                size_t idxA = f * frameSize + ch * bytesPerSample;
                int16_t v = 0;
                std::memcpy(&v, &m_audioData[idxA], sizeof(int16_t));
                sampleA = v;
            }
            if (f < framesB) {
                size_t idxB = f * frameSize + ch * bytesPerSample;
                int16_t v = 0;
                std::memcpy(&v, &otherData[idxB], sizeof(int16_t));
                sampleB = v;
            }

            float mixed = weightA * static_cast<float>(sampleA) + weightB * static_cast<float>(sampleB);
            // clamp anti saturation
            if (mixed > INT16_MAX) 
                mixed = INT16_MAX;

            if (mixed < INT16_MIN) 
                mixed = INT16_MIN;

            int16_t outSample = static_cast<int16_t>(std::lround(mixed));

            size_t outIdx = f * frameSize + ch * bytesPerSample;
            std::memcpy(&outBuffer[outIdx], &outSample, sizeof(int16_t));
        }
    }

    m_audioData.swap(outBuffer);
    m_parser.RecomputeDatasize();

    GenerateWave(mWaveform);

    return true;
}