#pragma once

#include <cstdint>

namespace Game
{
    enum class TextureId : std::uint8_t
    {
        PlayerIdle,
        PlayerRun,
        Brick,
        Grass,
        Ground,
        Panel,
        PlayerSlide,
        Bg1,
        Bg2,
        Bg3,
        Bg4,
        Bullet,
        BulletHit,
        PlayerShoot,
        PlayerRunShoot,
        PlayerSlideShoot,
        Enemy,
        EnemyHit,
        EnemyDie,
        Count
    };

    enum class SoundId : std::uint8_t
    {
        Shoot,
        ShootHit,
        EnemyHit,
        Count
    };

    enum class MusicId : std::uint8_t
    {
        Main,
        Count
    };
} // namespace Game
