#pragma once

#include "core/animation.h"
#include "core/assetIds.h"
#include "core/math.h"

#include <cstdint>
#include <glm/glm.hpp>
#include <variant>
#include <vector>

namespace Game
{
    // Boilerplate for overloaded lambdas (std::visit)
    template<class... Ts>
    struct overloaded : Ts...
    {
        using Ts::operator()...;
    };

    template<class... Ts>
    overloaded(Ts...) -> overloaded<Ts...>;

    enum class PlayerState : std::uint8_t
    {
        idle,
        running,
        jumping
    };

    enum class BulletState : std::uint8_t
    {
        moving,
        colliding,
        inactive
    };

    enum class EnemyState : std::uint8_t
    {
        shambling,
        damaged,
        dead
    };

    struct PlayerData
    {
        PlayerState state = PlayerState::idle;
        Timer weaponTimer{0.1f};
    };

    struct LevelData
    {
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

    using ObjectData = std::variant<PlayerData, LevelData, EnemyData, BulletData>;

    struct GameObject
    {
        ObjectData data{LevelData{}};
        glm::vec2 position{0.0f};
        glm::vec2 velocity{0.0f};
        glm::vec2 acceleration{0.0f};
        float direction = 1.0f;
        float maxSpeedX = 0.0f;
        std::vector<Animation> animations;
        int currentAnimation = -1;
        TextureId texture = TextureId::PlayerIdle;
        bool dynamic = false;
        bool grounded = false;
        RectF collider;
        Timer flashTimer{0.05f};
        bool shouldFlash = false;
        int spriteFrame = 1;
    };
} // namespace Game
