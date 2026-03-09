#pragma once
#include "WAVParser.h"
#include "XAudio2Player.h"
#include <SFML/Graphics.hpp>

class WAVEditor {
public:
    enum class OpenResult { Parsed, Failed, AlreadyOpen };

    WAVEditor();
    ~WAVEditor();

    WAVEditor(uint16_t numChannels,
        uint16_t bitsPerSample,
        const std::vector<uint8_t>& audioData);

    void Init(uint16_t numChannels,
        uint16_t bitsPerSample,
        const std::vector<uint8_t>& audioData);

    void GenerateWave(sf::VertexArray& waveform);


    void mute(uint32_t startFrame, uint32_t endFrame);
    void Amplify(uint32_t startFrame, uint32_t endFrame, float ampl);
    void FadeIn(uint32_t startFrame, uint32_t duration);
    void FadeOut(uint32_t startFrame, uint32_t duration);
    void Normalize(float targetDB);
    void Speed(float factor);

    bool save(std::string& output);
    void cut(uint32_t startFrame, uint32_t endFrame);
    void paste(uint32_t position);
    void copy(uint32_t startFrame, uint32_t endFrame);

    void revert(uint32_t startFrame, uint32_t endFrame);
    void revertSaveData();

    bool MixWithFile(const std::filesystem::path& otherPath, float weightA = 0.5f, float weightB = 0.5f);
    void Echo(float delaySeconds, float decay, int repetitions);

    XAudio2Player* GetPlayer() { return m_Player; }

    uint32_t getFrameCount() const;
    uint16_t getFrameSize() const;

    // Player integration
    OpenResult openFile(const std::filesystem::path& path);
    void play();
    void stop();
    bool hasData() const { return !m_audioData.empty(); }

    sf::VertexArray& GetWave() { return mWaveform; }
    WAVParser& GetParser() { return m_parser; }

private:

	uint32_t ConvertTo_SampleperSec_x_Sec(uint32_t seconds);

    uint16_t m_numChannels = 0;
    uint16_t m_bitsPerSample = 0;
    uint16_t m_frameSize = 0;

    std::vector<uint8_t> m_audioData;    
    std::vector<uint8_t> m_saveData;  

    WAVParser m_parser;
    XAudio2Player* m_Player = nullptr;

    sf::VertexArray mWaveform;


    WAVEFORMATEX m_wfx{};

    std::filesystem::path m_currentFile;
};