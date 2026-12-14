#include <iostream>

#include <xaudio2.h>

#include <array>
#include <chrono>
#include <cstdint>
#include <memory>

// todo cubeb for cross platform

struct IXAudioDeleter {
    void operator()(IXAudio2* ptr) const {
        ptr->Release();
    }
};

struct VoiceDeleter {
    void operator()(IXAudio2Voice* ptr) const {
        ptr->DestroyVoice();
    }
};

constexpr size_t bitsPerSample = 16;
constexpr size_t samplesPerSec = 44100;
constexpr double cyclesPerSec = 220.0;
constexpr double volume = 0.5;
constexpr size_t audioBufferSizeCycles = 10;
constexpr double pi = 3.14159265358979323846;

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PWSTR pCmdLine, int nCmdShow) {
    constexpr size_t samplesPerCycle = samplesPerSec / cyclesPerSec;
    constexpr size_t audioBufferSizeSamples = samplesPerCycle * audioBufferSizeCycles;
    constexpr size_t audioBufferSizeBytes =
        audioBufferSizeSamples * bitsPerSample / 8; // 4,000 bytes per buffer.

    std::array<uint8_t, audioBufferSizeBytes> buffer;
    IXAudio2* xAudio2;
    IXAudio2MasteringVoice* xAudio2MasteringVoice;
    IXAudio2SourceVoice* xAudio2SourceVoice;

    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    // initialize xaudio2 (create an engine and a mastering voice)
    hr = XAudio2Create(&xAudio2, 0, XAUDIO2_DEFAULT_PROCESSOR);
    hr = xAudio2->CreateMasteringVoice(&xAudio2MasteringVoice);

    // Define a format
    WAVEFORMATEX waveFormatEx;
    waveFormatEx.wFormatTag = WAVE_FORMAT_PCM;
    waveFormatEx.nChannels = 1;
    waveFormatEx.nSamplesPerSec = samplesPerSec;
    waveFormatEx.nBlockAlign = waveFormatEx.nChannels * bitsPerSample / 8;
    waveFormatEx.nAvgBytesPerSec = waveFormatEx.nSamplesPerSec * waveFormatEx.nBlockAlign;
    waveFormatEx.wBitsPerSample = bitsPerSample;
    waveFormatEx.cbSize = 0;

    // create a voice with that format
    hr = xAudio2->CreateSourceVoice(&xAudio2SourceVoice, &waveFormatEx);

    // manage with smart pointers
    std::unique_ptr<IXAudio2, IXAudioDeleter> m_xAudio2;
    std::unique_ptr<IXAudio2MasteringVoice, VoiceDeleter> m_xAudio2MasteringVoice;
    std::unique_ptr<IXAudio2SourceVoice, VoiceDeleter> m_xAudio2SourceVoice;

    m_xAudio2 = decltype(m_xAudio2)(xAudio2);
    m_xAudio2MasteringVoice = decltype(m_xAudio2MasteringVoice)(xAudio2MasteringVoice);
    m_xAudio2SourceVoice = decltype(m_xAudio2SourceVoice)(xAudio2SourceVoice);

    // fill a buffer
    double phase = 0.0;
    uint32_t bufferIndex = 0;
    while (bufferIndex < audioBufferSizeBytes) {
        phase += (2 * pi) / samplesPerCycle;
        int16_t sample = (int16_t)(sin(phase) * INT16_MAX * volume);
        buffer[bufferIndex++] = (uint8_t)sample; // values are little endian
        buffer[bufferIndex++] = (uint8_t)(sample >> 8);
    }

    XAUDIO2_BUFFER xAudio2Buffer;
    xAudio2Buffer.Flags = XAUDIO2_END_OF_STREAM;
    xAudio2Buffer.AudioBytes = audioBufferSizeBytes;
    xAudio2Buffer.pAudioData = buffer.data();
    xAudio2Buffer.PlayBegin = 0;
    xAudio2Buffer.PlayLength = 0;
    xAudio2Buffer.LoopBegin = 0;
    xAudio2Buffer.LoopLength = 0;
    xAudio2Buffer.LoopCount = XAUDIO2_LOOP_INFINITE;

    hr = m_xAudio2SourceVoice->SubmitSourceBuffer(&xAudio2Buffer);
    hr = m_xAudio2SourceVoice->Start(0);

    auto start = std::chrono::steady_clock::now();
    while (true) {
        auto timepoint = std::chrono::steady_clock::now();

        if (std::chrono::duration_cast<std::chrono::milliseconds>(timepoint - start) ==
            std::chrono::milliseconds(2000)) {
            break;
        }
    }

    start = std::chrono::steady_clock::now();
    m_xAudio2SourceVoice->Stop();

    while (true) {
        auto timepoint = std::chrono::steady_clock::now();

        if (std::chrono::duration_cast<std::chrono::milliseconds>(timepoint - start) ==
            std::chrono::milliseconds(2000)) {
            break;
        }
    }

    return 0;
}