#pragma once

#include "backend/sdl/sdl_common.h"
#include "core/platform.h"

#include <array>
#include <string>

namespace Backend::SDL
{
    class SDLAudio final : public Game::IAudio
    {
    public:
        SDLAudio();
        ~SDLAudio() override = default;

        SDLAudio(const SDLAudio &) = delete;
        SDLAudio &operator=(const SDLAudio &) = delete;
        SDLAudio(SDLAudio &&) = delete;
        SDLAudio &operator=(SDLAudio &&) = delete;

        void playSound(Game::SoundId sound) override;
        void playMusic(Game::MusicId music, bool loop = true) override;
        void setMasterVolume(float gain) override;

    private:
        struct MixInitGuard
        {
            MixInitGuard();
            ~MixInitGuard();
            MixInitGuard(const MixInitGuard &) = delete;
            MixInitGuard &operator=(const MixInitGuard &) = delete;
            MixInitGuard(MixInitGuard &&) = delete;
            MixInitGuard &operator=(MixInitGuard &&) = delete;
        };

        static constexpr size_t SOUND_COUNT = static_cast<size_t>(Game::SoundId::Count);
        static constexpr size_t MUSIC_COUNT = static_cast<size_t>(Game::MusicId::Count);

        // Declaration order guarantees teardown: track -> audio -> mixer -> MIX_Quit
        MixInitGuard mMixGuard;
        UniqueMixer mMixer;
        std::array<UniqueAudio, SOUND_COUNT> mSounds;
        std::array<UniqueAudio, MUSIC_COUNT> mMusic;
        UniqueTrack mMusicTrack;

        void loadAudioAssets();
        [[nodiscard]] UniqueAudio loadAudioFile(const std::string &filepath);
    };
} // namespace Backend::SDL
