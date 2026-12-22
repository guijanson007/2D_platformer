#pragma once

#include <glm/glm.hpp>
#include "core/assetIds.h"
#include "core/math.h"
#include "core/timer.h"

namespace Game
{
    enum class AnimationIndex : int
    {
    };

    struct Body
    {
        glm::vec2 position;
        glm::vec2 velocity;
        glm::vec2 acceleration;
        glm::vec2 direction;
        float maxSpeedX;
        RectF collider;
        bool grounded;
    };

    struct Sprite
    {
        TextureId texture{};
        AnimationIndex currentAnimation{};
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
