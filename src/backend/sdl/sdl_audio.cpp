#include "backend/sdl/sdl_audio.h"

#include <format>
#include <stdexcept>

namespace Backend::SDL
{
    SDLAudio::MixInitGuard::MixInitGuard()
    {
        if (!MIX_Init())
        {
            throw std::runtime_error(std::format("Error initializing SDL_mixer: {}", SDL_GetError()));
        }
    }

    SDLAudio::MixInitGuard::~MixInitGuard() { MIX_Quit(); }

    SDLAudio::SDLAudio()
    {
        MIX_Mixer *rawMixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
        if (!rawMixer)
        {
            throw std::runtime_error(std::format("Error creating audio device: {}", SDL_GetError()));
        }
        mMixer.reset(rawMixer);
        MIX_SetMixerGain(mMixer.get(), 0.05f);

        loadAudioAssets();

        MIX_Track *rawTrack = MIX_CreateTrack(mMixer.get());
        if (!rawTrack)
        {
            throw std::runtime_error(std::format("Error creating music track: {}", SDL_GetError()));
        }
        mMusicTrack.reset(rawTrack);
        MIX_SetTrackGain(mMusicTrack.get(), 1.0f / 3.0f);
    }

    UniqueAudio SDLAudio::loadAudioFile(const std::string &filepath)
    {
        MIX_Audio *raw = MIX_LoadAudio(mMixer.get(), filepath.c_str(), true);
        if (!raw)
        {
            throw std::runtime_error(std::format("Failed to load audio '{}': {}", filepath, SDL_GetError()));
        }
        return UniqueAudio(raw);
    }

    void SDLAudio::loadAudioAssets()
    {
        using Game::MusicId;
        using Game::SoundId;

        mSounds[static_cast<size_t>(SoundId::Shoot)] = loadAudioFile(DATA_PATH "audio/shoot.wav");
        mSounds[static_cast<size_t>(SoundId::ShootHit)] = loadAudioFile(DATA_PATH "audio/wall_hit.wav");
        mSounds[static_cast<size_t>(SoundId::EnemyHit)] = loadAudioFile(DATA_PATH "audio/enemy_hit.wav");

        mMusic[static_cast<size_t>(MusicId::Main)] =
                loadAudioFile(DATA_PATH "audio/Juhani Junkala [Retro Game Music Pack] Level 1.mp3");
    }

    void SDLAudio::playSound(Game::SoundId sound)
    {
        const auto index = static_cast<size_t>(sound);
        if (index >= SOUND_COUNT || !mSounds[index])
        {
            throw std::out_of_range("Invalid or unloaded SoundId");
        }
        MIX_PlayAudio(mMixer.get(), mSounds[index].get());
    }

    void SDLAudio::playMusic(Game::MusicId music, bool loop)
    {
        const auto index = static_cast<size_t>(music);
        if (index >= MUSIC_COUNT || !mMusic[index])
        {
            throw std::out_of_range("Invalid or unloaded MusicId");
        }
        MIX_SetTrackAudio(mMusicTrack.get(), mMusic[index].get());
        MIX_SetTrackLoops(mMusicTrack.get(), loop ? -1 : 0);
        MIX_PlayTrack(mMusicTrack.get(), 0);
    }

    void SDLAudio::setMasterVolume(float gain) { MIX_SetMixerGain(mMixer.get(), gain); }
} // namespace Backend::SDL
