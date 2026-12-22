#pragma once
#include <array>
#include <random>
#include <string>
#include <unordered_map>
#include "miniaudio.h"

class Audio
{

public:
    Audio();
    ~Audio();

    // pitchSpread 0.1 means a random pitch from 0.9 to 1.1
    void Play(const char* path, float volume = 1.0f, float pitchSpread = 0.0f);
    void PlayMusic(const char* path);

    void SetMusicVolume(float volume);
    void SetSoundVolume(float volume);
    float GetMusicVolume() const { return m_musicVolume; }
    float GetSoundVolume() const { return m_soundVolume; }

protected:
    ma_engine m_audioEngine;
    bool m_isInitialized = false;

    ma_sound_group m_sounds;
    float m_soundVolume = 1.0f;

    // One voice per sound that is playing, so each can have its own pitch
    static const int VoiceCount = 32;
    std::array<ma_sound, VoiceCount> m_voices;
    std::array<bool, VoiceCount> m_isVoiceUsed = {};
    std::mt19937 m_random;

    ma_sound m_music;
    bool m_hasMusic = false;
    float m_musicVolume = 0.25f;

    std::unordered_map<std::string, ma_uint64> m_lastPlayed;

};
