#pragma once
#include <xaudio2.h>
#include <vector>
#include <cstdint>
#include <string>
#include <atomic>
#include <windows.h>
#include <tuple>

class XAudio2Player
{
public:
    XAudio2Player();
    ~XAudio2Player();

    bool Init();
    bool PlayBuffer(const std::vector<uint8_t> &data, uint32_t size, const WAVEFORMATEX &wfx);
    void Stop();

    void RequestStop();
    bool PlayMusic(const std::vector<uint8_t> &data, uint32_t size, const WAVEFORMATEX &wfx, int fps = 30, int width = 80);
    float CompilePeak();

    bool IsPlaying() const { return m_isPlaying.load(); }
    void SetRestartFlag(bool value) { mRestart = value; }

    float GetCurrentLevel() const { return m_currentLevel.load(); }
    void SetCurrentLevel(float v) { m_currentLevel.store(v); }
    float ComputeLevel(int fps);

    std::tuple<int, int> GetTimeInfo();
    void Panoramisation(float pan);

private:
    static DWORD WINAPI PlaybackThreadProc(LPVOID lpParam);
    DWORD PlaybackThreadFunc();

    IXAudio2 *m_xaudio2 = nullptr;
    IXAudio2MasteringVoice *m_masterVoice = nullptr;
    IXAudio2SourceVoice *m_sourceVoice = nullptr;
    std::atomic<bool> m_stopRequested{false};

    // control flags
    std::atomic<bool> m_isPlaying{false};
    std::atomic<bool> m_running{false};

    HANDLE m_playbackThread = nullptr;
    DWORD m_playbackThreadId = 0;

    std::vector<uint8_t> *m_bufferCopy = nullptr;

    bool mRestart = false;

    std::tuple<int, int> timeInfo;

    std::atomic<size_t> m_playPositionSamples{0};
    std::atomic<size_t> m_playpositionoverflowstock{0};
    WAVEFORMATEX m_currentWfx{};

    std::atomic<float> m_currentLevel{0.0f};
    std::atomic<size_t> m_playStartSampleOffset{0};

    CRITICAL_SECTION m_voiceCs;
    bool m_voiceCsInitialized = false;
    float m_pendingPan = 0.0f;
};
