#pragma once

#include <cstdint>
#include <glm/glm.hpp>
#include "core/assetIds.h"
#include "core/math.h"
#include "core/timer.h"

namespace Game
{
    enum class AnimationIndex : std::int8_t
    {
        None = -1,

        PlayerIdle = 0,
        PlayerRun = 1,
        PlayerSlide = 2,
        PlayerShoot = 3,
        PlayerSlideShoot = 4,

        BulletMoving = 0,
        BulletHit = 1,

        EnemyShambling = 0,
        EnemyHit = 1,
        EnemyDie = 2,
    };

    struct Body
    {
        glm::vec2 position;
        glm::vec2 velocity;
        glm::vec2 acceleration;
        glm::vec2 direction;
        float maxSpeedX{};
        RectF collider;
        bool grounded{};
    };

    struct Sprite
    {
        TextureId texture{};
        AnimationIndex currentAnimation{AnimationIndex::None};
        int spriteFrame{};
        Timer flashTimer{0.05f};
        bool shouldFlash{};
    };

    enum class PlayerState : std::uint8_t
    {
        idle,
        running,
        jumping,
    };

    enum class BulletState : std::uint8_t
    {
        moving,
        colliding,
        inactive,
    };

    enum class EnemyState : std::uint8_t
    {
        shambling,
        damaged,
        dead,
    };


    struct PlayerData
    {
        PlayerState state = PlayerState::idle;
        Timer weaponTimer{0.1f};
    };

    struct EnemyData
    {
        EnemyState state = EnemyState::shambling;
        Timer damagedTimer{0.5f};
        int healthPoints = 100;
    };

    struct BulletData
    {
        BulletState state = BulletState::moving;
    };
}; // namespace Game
