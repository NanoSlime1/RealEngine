// miniaudio decodes OGG only if stb_vorbis is declared before its implementation
#define STB_VORBIS_HEADER_ONLY
#include <stb_vorbis.c>

#define MINIAUDIO_IMPLEMENTATION
#include "Audio.h"

#include <iostream>

Audio::Audio()
{
    m_isInitialized = ma_engine_init(nullptr, &m_audioEngine) == MA_SUCCESS;
    if (!m_isInitialized)
    {
        std::cerr << "Failed to initialize audio" << std::endl;
        return;
    }

    ma_sound_group_init(&m_audioEngine, 0, nullptr, &m_sounds);
}

Audio::~Audio()
{
    if (m_hasMusic)
    {
        ma_sound_uninit(&m_music);
    }
    
    if (m_isInitialized)
    {
        for (int i = 0; i < VoiceCount; ++i)
        {
            if (m_isVoiceUsed[i])
            {
                ma_sound_uninit(&m_voices[i]);
            }
        }
        ma_sound_group_uninit(&m_sounds);
        ma_engine_uninit(&m_audioEngine);
    }
}

void Audio::Play(const char* path, float volume, float pitchSpread)
{
    if (!m_isInitialized)
    {
        return;
    }

    // Many copies of one sound at once turn into noise
    ma_uint64 now = ma_engine_get_time_in_milliseconds(&m_audioEngine);
    auto last = m_lastPlayed.find(path);
    if (last != m_lastPlayed.end() && now - last->second < 60)
    {
        return;
    }
    m_lastPlayed[path] = now;

    for (int i = 0; i < VoiceCount; ++i)
    {
        if (m_isVoiceUsed[i])
        {
            if (ma_sound_is_playing(&m_voices[i]))
            {
                continue;
            }
            ma_sound_uninit(&m_voices[i]);
            m_isVoiceUsed[i] = false;
        }

        ma_uint32 flags = MA_SOUND_FLAG_DECODE | MA_SOUND_FLAG_ASYNC | MA_SOUND_FLAG_NO_SPATIALIZATION;
        if (ma_sound_init_from_file(&m_audioEngine, path, flags, &m_sounds, nullptr, &m_voices[i]) != MA_SUCCESS)
        {
            std::cerr << "Failed to load sound: " << path << std::endl;
            return;
        }
        m_isVoiceUsed[i] = true;

        std::uniform_real_distribution<float> pitch(1.0f - pitchSpread, 1.0f + pitchSpread);
        ma_sound_set_pitch(&m_voices[i], pitch(m_random));
        ma_sound_set_volume(&m_voices[i], volume);
        ma_sound_start(&m_voices[i]);
        return;
    }
}

void Audio::SetMusicVolume(float volume)
{
    m_musicVolume = volume;
    if (m_hasMusic)
    {
        ma_sound_set_volume(&m_music, volume);
    }
}

void Audio::SetSoundVolume(float volume)
{
    m_soundVolume = volume;
    if (m_isInitialized)
    {
        ma_sound_group_set_volume(&m_sounds, volume);
    }
}

void Audio::PlayMusic(const char* path)
{
    if (!m_isInitialized || m_hasMusic)
    {
        return;
    }

    m_hasMusic = ma_sound_init_from_file(&m_audioEngine, path, MA_SOUND_FLAG_STREAM, nullptr, nullptr, &m_music) == MA_SUCCESS;
    if (!m_hasMusic)
    {
        std::cerr << "Failed to load music: " << path << std::endl;
        return;
    }

    ma_sound_set_looping(&m_music, MA_TRUE);
    ma_sound_set_volume(&m_music, m_musicVolume);
    ma_sound_start(&m_music);
}

#undef STB_VORBIS_HEADER_ONLY
#include <stb_vorbis.c>
