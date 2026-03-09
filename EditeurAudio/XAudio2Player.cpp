#include "XAudio2Player.h"
#include <Windows.h>
#include <iostream>
#include <cstring>
#include <conio.h>
#include <xaudio2.h>
#include <vector>
#include <cstdint>
#include <string>
#include <atomic>
#include <cmath>
#include <optional>

#include <SFML/Graphics.hpp>

#pragma comment(lib,"ole32.lib")

struct PlayThreadArg {
    XAudio2Player* self;
    const std::vector<uint8_t>* data;
    uint32_t size;
    WAVEFORMATEX wfx;
    size_t startSample;
};


XAudio2Player::XAudio2Player() {
    m_voiceCsInitialized = false;
    InitializeCriticalSectionEx(&m_voiceCs, 0, 0);
    m_voiceCsInitialized = true;
}

XAudio2Player::~XAudio2Player() {
    Stop();
    if (m_voiceCsInitialized) {
        DeleteCriticalSection(&m_voiceCs);
        m_voiceCsInitialized = false;
    }
}

void XAudio2Player::Panoramisation(float pan) {
    if (pan < -1.0f) 
        pan = -1.0f;

    if (pan >  1.0f) 
        pan =  1.0f;

    // [-1 , 1] + 1 -> [0,2] , [0,2] * (π/4) = [0, pi/2]
	// on va utilise [0 , pi/2] pour le calcul des gains
	// car cos(0) = 1 et sin(0) = 0  => pan = -1 (gauche max)
	// et cos(pi/2) = 0 et sin(pi/2) = 1 => pan = 1 (droite max)
	// assure une répartition constante de la puissance

	const float powerAngle = (pan + 1.0f) * (3.14159265358979323846f / 4.0f); 
	float leftGain = std::cos(powerAngle); 
    float rightGain = std::sin(powerAngle);

    UINT32 srcChannels = 2;
    if (m_currentWfx.nChannels >= 1) 
        srcChannels = static_cast<UINT32>(m_currentWfx.nChannels);
    const UINT32 dstChannels = 2;

    // matrice de XAudio2 : matrix[sourceChannel][destinationChannel]
    std::vector<float> matrix(srcChannels * dstChannels, 0.0f);

    /*
                  Sortie
                L       R
    Entrée M [  0 ,     1 ]

    */

    if (srcChannels == 1) {
        matrix[0] = leftGain; 
        matrix[1] = rightGain;
    } 
    else {
        /*
                    Sortie
                   L       R
        Entrée L [ 0 ,     1 ]
        Entrée R [ 2 ,     3 ]

        */
        matrix[0] = leftGain; 
        matrix[1] = 0.0f;
        matrix[2] = 0.0f;
        matrix[3] = rightGain;
        for (UINT32 ch = 2; ch < srcChannels; ++ch) {
            matrix[ch * dstChannels + 0] = 0.0f;
            matrix[ch * dstChannels + 1] = 0.0f;
        }
    }

    if (m_voiceCsInitialized) 
        EnterCriticalSection(&m_voiceCs);

    if (m_sourceVoice) {
        HRESULT hr = m_sourceVoice->SetOutputMatrix(nullptr, srcChannels, dstChannels, matrix.data());
        if (FAILED(hr)) {
            std::cerr << "SetOutputMatrix failed\n";
        }
    } 
    else 
        m_pendingPan = pan;
    
    if (m_voiceCsInitialized) 
        LeaveCriticalSection(&m_voiceCs);
}


bool XAudio2Player::Init() {
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(hr)) {
        std::cerr << "CoInitializeEx failed\n";
        return false;
    }

    hr = XAudio2Create(&m_xaudio2, 0, XAUDIO2_DEFAULT_PROCESSOR);
    if (FAILED(hr)) {
        std::cerr << "XAudio2Create failed\n";
        CoUninitialize();
        return false;
    }

    hr = m_xaudio2->CreateMasteringVoice(&m_masterVoice);
    if (FAILED(hr)) {
        std::cerr << "CreateMasteringVoice failed\n";
        m_xaudio2->Release();
        m_xaudio2 = nullptr;
        CoUninitialize();
        return false;
    }

    m_stopRequested = false;
    return true;
}

bool XAudio2Player::PlayBuffer(const std::vector<uint8_t>& data, uint32_t size, const WAVEFORMATEX& wfx) {
    if (!m_xaudio2) {
        if (!Init()) return false;
    }

    if (m_voiceCsInitialized) 
        EnterCriticalSection(&m_voiceCs);
    if (m_sourceVoice) {
        m_sourceVoice->Stop();
        m_sourceVoice->DestroyVoice();
        m_sourceVoice = nullptr;
    }

    HRESULT hr = m_xaudio2->CreateSourceVoice(&m_sourceVoice, &wfx);
    if (FAILED(hr)) {
        std::cerr << "CreateSourceVoice failed\n";
        if (m_voiceCsInitialized) 
            LeaveCriticalSection(&m_voiceCs);
        m_sourceVoice = nullptr;
        return false;
    }
    if (m_voiceCsInitialized) 
        LeaveCriticalSection(&m_voiceCs);

    // apply pending pan now that voice exists
    Panoramisation(m_pendingPan);

    if (m_voiceCsInitialized) 
        EnterCriticalSection(&m_voiceCs);
    XAUDIO2_BUFFER buf = {};
    buf.pAudioData = reinterpret_cast<const BYTE*>(data.data());
    buf.AudioBytes = size;
    buf.Flags = XAUDIO2_END_OF_STREAM;

    hr = m_sourceVoice->SubmitSourceBuffer(&buf);
    if (FAILED(hr)) {
        std::cerr << "SubmitSourceBuffer failed\n";
        // safely destroy
        m_sourceVoice->DestroyVoice();
        m_sourceVoice = nullptr;
        if (m_voiceCsInitialized) 
            LeaveCriticalSection(&m_voiceCs);
        return false;
    }

    hr = m_sourceVoice->Start();
    if (FAILED(hr)) {
        std::cerr << "Start source voice failed\n";
        m_sourceVoice->DestroyVoice();
        m_sourceVoice = nullptr;
        if (m_voiceCsInitialized) 
            LeaveCriticalSection(&m_voiceCs);
        return false;
    }
    if (m_voiceCsInitialized) 
        LeaveCriticalSection(&m_voiceCs);

    const int bytesPerSample = (wfx.wBitsPerSample / 8);
    const int channels = wfx.nChannels;

    while (true) {
        if (m_stopRequested.load()) {
            XAUDIO2_VOICE_STATE state;

            if (m_voiceCsInitialized) 
                EnterCriticalSection(&m_voiceCs);

            if (m_sourceVoice) m_sourceVoice->GetState(&state);
            else state.SamplesPlayed = 0;

            if (m_voiceCsInitialized) 
                LeaveCriticalSection(&m_voiceCs);

            uint64_t samplesPlayed = state.SamplesPlayed;
            size_t absolute = m_playStartSampleOffset.load() + static_cast<size_t>(samplesPlayed);
            m_playPositionSamples.store(absolute);

            if (m_voiceCsInitialized) 
                EnterCriticalSection(&m_voiceCs);

            if (m_sourceVoice) m_sourceVoice->Stop();

            if (m_voiceCsInitialized) 
                LeaveCriticalSection(&m_voiceCs);
            break;
        }
        XAUDIO2_VOICE_STATE state;
        if (m_voiceCsInitialized) 
            EnterCriticalSection(&m_voiceCs);

        if (m_sourceVoice) m_sourceVoice->GetState(&state);
        else { state.BuffersQueued = 0; }

        if (m_voiceCsInitialized) 
            LeaveCriticalSection(&m_voiceCs);

        if (state.BuffersQueued == 0) break;
        Sleep(50);
    }
    //cleanup
    if (m_voiceCsInitialized) 
        EnterCriticalSection(&m_voiceCs);

    if (m_sourceVoice) {
        m_sourceVoice->DestroyVoice();
        m_sourceVoice = nullptr;
    }

    if (m_voiceCsInitialized) 
        LeaveCriticalSection(&m_voiceCs);

    return true;
}

void XAudio2Player::Stop() {
    // signal stop
    m_stopRequested = true;

    if (m_playbackThread) {
        WaitForSingleObject(m_playbackThread, INFINITE);
        CloseHandle(m_playbackThread);
        m_playbackThread = nullptr;
    }
    if (m_voiceCsInitialized) 
        EnterCriticalSection(&m_voiceCs);
    if (m_sourceVoice) {
        m_sourceVoice->Stop();
        m_sourceVoice->DestroyVoice();
        m_sourceVoice = nullptr;
    }
    if (m_masterVoice) {
        m_masterVoice->DestroyVoice();
        m_masterVoice = nullptr;
    }
    if (m_xaudio2) {
        m_xaudio2->Release();
        m_xaudio2 = nullptr;
    }
    if (m_voiceCsInitialized) 
        LeaveCriticalSection(&m_voiceCs);

    CoUninitialize();
}

void XAudio2Player::RequestStop() {
    m_stopRequested = true;
    XAUDIO2_VOICE_STATE state;
    if (m_voiceCsInitialized) 
        EnterCriticalSection(&m_voiceCs);

    if (m_sourceVoice) {
        m_sourceVoice->GetState(&state);
        uint64_t samplesPlayed = state.SamplesPlayed;
        size_t absolute = m_playStartSampleOffset.load() + static_cast<size_t>(samplesPlayed);
        m_playPositionSamples.store(absolute);
        m_sourceVoice->Stop();
    }

    if (m_voiceCsInitialized) 
        LeaveCriticalSection(&m_voiceCs);
}

std::tuple<int,int> XAudio2Player::GetTimeInfo() {
    int elapsedSec = 0;
    int totalSec = 0;

    if (m_bufferCopy && m_currentWfx.nSamplesPerSec > 0 && m_currentWfx.nChannels > 0 && m_currentWfx.wBitsPerSample > 0) {
        const size_t bytesPerSample = static_cast<size_t>(m_currentWfx.wBitsPerSample / 8);
        size_t totalSamples = m_bufferCopy->size() / (bytesPerSample * m_currentWfx.nChannels);
        totalSec = static_cast<int>(totalSamples / m_currentWfx.nSamplesPerSec);
    }
    size_t curSample = m_playPositionSamples.load();

    if (m_isPlaying.load()) {
        XAUDIO2_VOICE_STATE state;
        if (m_voiceCsInitialized) 
            EnterCriticalSection(&m_voiceCs);
        if (m_sourceVoice) {
            m_sourceVoice->GetState(&state);
            size_t absolute = m_playStartSampleOffset.load() + static_cast<size_t>(state.SamplesPlayed);
            curSample = absolute;
            m_playPositionSamples.store(curSample);
        }
        if (m_voiceCsInitialized) 
            LeaveCriticalSection(&m_voiceCs);
    }

    if (m_currentWfx.nSamplesPerSec > 0) {
        elapsedSec = static_cast<int>(curSample / m_currentWfx.nSamplesPerSec);
    }
    if (totalSec > 0 && elapsedSec > totalSec) elapsedSec = totalSec;

    return std::make_tuple(elapsedSec, totalSec);
}

static bool PlayFromSampleOffset(XAudio2Player& player, const std::vector<uint8_t>& data, size_t sampleOffset, const WAVEFORMATEX& wfx) {

    size_t byteOffset = sampleOffset * wfx.nBlockAlign;
    if (byteOffset >= data.size()) return false;
    const uint8_t* ptr = data.data() + byteOffset;
    uint32_t size = static_cast<uint32_t>(data.size() - byteOffset);
    std::vector<uint8_t> temp;
    temp.resize(size);
    std::memcpy(temp.data(), ptr, size);
    return player.PlayBuffer(temp, size, wfx);
}

DWORD WINAPI XAudio2Player::PlaybackThreadProc(LPVOID lpParam) {
    PlayThreadArg* arg = reinterpret_cast<PlayThreadArg*>(lpParam);
    if (!arg) return 1;
    XAudio2Player* self = arg->self;
    const std::vector<uint8_t>* data = arg->data;
    WAVEFORMATEX wfx = arg->wfx;
    size_t startSample = arg->startSample;
    delete arg;

    if (!self->Init()) return 1;

    if (startSample > 0) {
        PlayFromSampleOffset(*self, *data, startSample, wfx);
    } else {
        self->PlayBuffer(*data, static_cast<uint32_t>(data->size()), wfx);
    }

    self->m_isPlaying = false;
    return 0;
}

bool XAudio2Player::PlayMusic(const std::vector<uint8_t>& data, uint32_t size, const WAVEFORMATEX& wfx, int fps, int width) {
    uint32_t copySize = size;
    if (copySize > data.size()) copySize = static_cast<uint32_t>(data.size());

    m_bufferCopy = new std::vector<uint8_t>();
    m_bufferCopy->assign(data.begin(), data.begin() + copySize);

    m_currentWfx = wfx;
    m_stopRequested = false;
    m_running = true;

    size_t totalSamples = (static_cast<size_t>(size) / (wfx.wBitsPerSample / 8)) / wfx.nChannels;
    size_t totallenghtinsecond = totalSamples / wfx.nSamplesPerSec;

    if (m_playpositionoverflowstock != 0) {
        if (m_playpositionoverflowstock.load() <= totalSamples) {
            m_playPositionSamples.store(m_playpositionoverflowstock.load());
            m_playpositionoverflowstock.store(0);
        }
    }
    if (m_playPositionSamples.load() > totalSamples) {
        m_playpositionoverflowstock.store(m_playPositionSamples.load());
        m_playPositionSamples.store(0);
    }
    if (mRestart) {
        m_playPositionSamples.store(0);
        m_playpositionoverflowstock.store(0);
        mRestart = false;
    }

    size_t elapsedtime = m_playPositionSamples / wfx.nSamplesPerSec;
    timeInfo = std::make_tuple(elapsedtime, totallenghtinsecond);


    PlayThreadArg* arg = new PlayThreadArg();
    arg->self = this;
    arg->data = m_bufferCopy;
    arg->size = size;
    arg->wfx = wfx;


    arg->startSample = m_playPositionSamples.load();
    m_playStartSampleOffset.store(arg->startSample);

    DWORD threadId = 0;
    m_playbackThread = CreateThread(nullptr, 0, PlaybackThreadProc, arg, 0, &threadId);
    if (!m_playbackThread) {
        delete arg;
        return false;
    }
    m_isPlaying = true;

    return true;
}


float XAudio2Player::ComputeLevel(int fps) {
    if (!m_bufferCopy) return 0.0f;
    const auto& vdata = *m_bufferCopy;
    const auto& wfx = m_currentWfx;
    int bytesPerSample = wfx.wBitsPerSample / 8;
    int channels = wfx.nChannels;
    int sampleRate = wfx.nSamplesPerSec;
    if (bytesPerSample == 0 || channels == 0 || sampleRate == 0) return 0.0f;

    size_t totalSamples = vdata.size() / (bytesPerSample * channels);
    int samplesPerFrame = sampleRate / fps;
    if (samplesPerFrame < 1) samplesPerFrame = 1;

    size_t curSample = m_playPositionSamples.load();
    if (m_isPlaying.load()) {
        if (m_voiceCsInitialized) 
            EnterCriticalSection(&m_voiceCs);

        if (m_sourceVoice) {
            XAUDIO2_VOICE_STATE state;
            m_sourceVoice->GetState(&state);
            size_t absolute = m_playStartSampleOffset.load() + static_cast<size_t>(state.SamplesPlayed);
            curSample = absolute;
            m_playPositionSamples.store(curSample);
        }

        if (m_voiceCsInitialized) 
            LeaveCriticalSection(&m_voiceCs);
    }

    if (curSample >= totalSamples) return 0.0f;

    size_t startSample = curSample;
    size_t endSample = startSample + static_cast<size_t>(samplesPerFrame);
    if (endSample > totalSamples) endSample = totalSamples;

    float peak = 0.0f;
    for (size_t s = startSample; s < endSample; ++s) {
        float mixed = 0.0f;
        for (int ch = 0; ch < channels; ++ch) {
            size_t byteIndex = (s * channels + ch) * bytesPerSample;
            float sampleValue = 0.0f;
            if (wfx.wBitsPerSample == 8) {
                uint8_t v = vdata[byteIndex];
                sampleValue = (static_cast<int>(v) - 128) / 128.0f;
            }
            else if (wfx.wBitsPerSample == 16) {
                int16_t v = 0;
                std::memcpy(&v, &vdata[byteIndex], sizeof(int16_t));
                sampleValue = static_cast<float>(v) / 32768.0f;
            }
            else if (wfx.wBitsPerSample == 32) {
                int32_t v = 0;
                std::memcpy(&v, &vdata[byteIndex], sizeof(int32_t));
                sampleValue = static_cast<float>(v) / 2147483648.0f;
            }
            else {
                sampleValue = 0.0f;
            }
            mixed += sampleValue;
        }
        mixed /= channels;
        float absMixed = std::fabs(mixed);
        if (absMixed > peak) peak = absMixed;
    }

    m_currentLevel.store(peak);
    return peak;
}
