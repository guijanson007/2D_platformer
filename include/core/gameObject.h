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
