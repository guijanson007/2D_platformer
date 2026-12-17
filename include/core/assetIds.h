#pragma once

#include <cstddef>

namespace Game
{
enum class TextureId : size_t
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

enum class SoundId : size_t
{
    Shoot,
    ShootHit,
    EnemyHit,
    Count
};

enum class MusicId : size_t
{
    Main,
    Count
};
} // namespace Game
