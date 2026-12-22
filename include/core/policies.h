#pragma once

#include "core/animation.h"
#include "core/components.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <concepts>
#include <vector>

namespace Game
{
    constexpr float GRAVITY = 500.0f;
    constexpr float PLAYER_ACCEL = 300.0f;
    constexpr float PLAYER_JUMP_SPEED = 200.0f;
    constexpr float BULLET_SPEED = 600.0f;

    // --- SIDE-EFFECT CONTEXT ---

    struct InputState
    {
        bool left = false;
        bool right = false;
        bool jump = false;
        bool shoot = false;
    };

    struct BulletSpawnRequest
    {
        glm::vec2 position{};
        glm::vec2 velocity{};
        glm::vec2 direction{};
    };

    struct UpdateContext
    {
        const InputState *input = nullptr;
        glm::vec2 playerPosition{};
        const RectF *viewport = nullptr;
        std::vector<BulletSpawnRequest> *bulletSpawns = nullptr;
    };

    // --- CONCEPTS ---

    template<typename T>
    concept PhysicsPolicy = requires(T policy, Body &body, float deltaTime) {
        { policy.update(body, deltaTime) } -> std::same_as<void>;
    };

    template<typename T>
    concept BehaviourPolicy = requires(T policy, Body &body, Sprite &sprite, const AnimationSet &animations,
                                       float deltaTime, UpdateContext &ctx) {
        { policy.update(body, sprite, animations, deltaTime, ctx) } -> std::same_as<void>;
    };

    // --- PHYSICS POLICIES ---

    struct StaticPhysics
    {
        static void update(Body & /*body*/, float /*deltaTime*/) noexcept {}
    };

    struct GroundedPhysics
    {
        static void update(Body &body, float deltaTime) noexcept
        {
            if (!body.grounded)
            {
                body.velocity.y += GRAVITY * deltaTime;
            }

            body.velocity.x += body.acceleration.x * deltaTime;
            body.velocity.x = std::clamp(body.velocity.x, -body.maxSpeedX, body.maxSpeedX);
            body.position += body.velocity * deltaTime;
        }
    };

    struct BallisticPhysics
    {
        static void update(Body &body, float deltaTime) noexcept { body.position += body.velocity * deltaTime; }
    };

    // --- BEHAVIOUR POLICIES ---

    struct NoBehaviour
    {
        void update(Body & /*body*/, Sprite & /*sprite*/, const AnimationSet & /*animations*/, float /*deltaTime*/,
                    UpdateContext & /*ctx*/) const noexcept
        {
        }
    };

    struct PlayerBehaviour
    {
        PlayerData data{};

        void update(Body &body, Sprite &sprite, const AnimationSet & /*animations*/, float deltaTime,
                    UpdateContext &ctx)
        {
            assert(ctx.input != nullptr && ctx.bulletSpawns != nullptr);
            const float moveDir = (ctx.input->right ? 1.0f : 0.0f) - (ctx.input->left ? 1.0f : 0.0f);

            data.weaponTimer.step(deltaTime);

            const auto applyAction =
                    [&](TextureId tex, TextureId shootTex, AnimationIndex anim, AnimationIndex shootAnim)
            {
                if (ctx.input->shoot)
                {
                    sprite.texture = shootTex;
                    sprite.currentAnimation = shootAnim;

                    if (data.weaponTimer.isTimeout())
                    {
                        data.weaponTimer.reset();

                        const float facing = (body.direction.x != 0.0f) ? body.direction.x : 1.0f;
                        const glm::vec2 dir{facing, 0.0f};
                        ctx.bulletSpawns->push_back(BulletSpawnRequest{
                                .position = body.position,
                                .velocity = glm::vec2(body.velocity.x + (facing * BULLET_SPEED), 0.0f),
                                .direction = dir,
                        });
                    }
                }
                else
                {
                    sprite.texture = tex;
                    sprite.currentAnimation = anim;
                }
            };

            switch (data.state)
            {
                case PlayerState::idle:
                {
                    if (moveDir != 0.0f)
                    {
                        data.state = PlayerState::running;
                    }
                    else if (body.velocity.x != 0.0f)
                    {
                        const float factor = body.velocity.x > 0.0f ? -1.5f : 1.5f;
                        const float amount = factor * PLAYER_ACCEL * deltaTime;
                        if (std::abs(body.velocity.x) < std::abs(amount))
                        {
                            body.velocity.x = 0.0f;
                        }
                        else
                        {
                            body.velocity.x += amount;
                        }
                    }
                    applyAction(TextureId::PlayerIdle, TextureId::PlayerShoot, AnimationIndex::PlayerIdle,
                                AnimationIndex::PlayerShoot);
                    break;
                }
                case PlayerState::running:
                {
                    if (moveDir == 0.0f)
                    {
                        data.state = PlayerState::idle;
                    }

                    if (body.velocity.x * body.direction.x < 0.0f && body.grounded)
                    {
                        applyAction(TextureId::PlayerSlide, TextureId::PlayerSlideShoot, AnimationIndex::PlayerSlide,
                                    AnimationIndex::PlayerSlideShoot);
                    }
                    else
                    {
                        applyAction(TextureId::PlayerRun, TextureId::PlayerRunShoot, AnimationIndex::PlayerRun,
                                    AnimationIndex::PlayerRun);
                    }
                    break;
                }
                case PlayerState::jumping:
                {
                    applyAction(TextureId::PlayerRun, TextureId::PlayerRunShoot, AnimationIndex::PlayerRun,
                                AnimationIndex::PlayerRun);
                    break;
                }
            }

            if (moveDir != 0.0f)
            {
                body.direction.x = moveDir;
            }
            body.acceleration.x = moveDir * PLAYER_ACCEL;
        }

        void onLanded() { data.state = PlayerState::running; }
    };

    struct EnemyBehaviour
    {
        EnemyData data{};

        void update(Body &body, Sprite &sprite, const AnimationSet &animations, float deltaTime, UpdateContext &ctx)
        {
            switch (data.state)
            {
                case EnemyState::shambling:
                {
                    const glm::vec2 playerDir = ctx.playerPosition - body.position;
                    if (glm::length(playerDir) < 100.0f)
                    {
                        const float dir = playerDir.x > 0.0f ? 1.0f : -1.0f;
                        body.direction.x = dir;
                        body.acceleration.x = dir * 30.0f;
                    }
                    else
                    {
                        body.acceleration.x = 0.0f;
                        body.velocity.x = 0.0f;
                    }
                    break;
                }
                case EnemyState::damaged:
                {
                    body.acceleration.x = 0.0f;
                    if (data.damagedTimer.step(deltaTime))
                    {
                        data.state = EnemyState::shambling;
                        sprite.texture = TextureId::Enemy;
                        sprite.currentAnimation = AnimationIndex::EnemyShambling;
                    }
                    break;
                }
                case EnemyState::dead:
                {
                    body.acceleration.x = 0.0f;
                    body.velocity.x = 0.0f;

                    const int animIdx = static_cast<int>(sprite.currentAnimation);
                    if (animIdx >= 0 && static_cast<size_t>(animIdx) < animations.size() &&
                        animations[animIdx].isDone())
                    {
                        sprite.currentAnimation = AnimationIndex::None;
                        sprite.spriteFrame = 18;
                    }
                    break;
                }
            }
        }
    };

    struct BulletBehaviour
    {
        BulletData data{};

        [[nodiscard]] bool isActive() const noexcept { return data.state != BulletState::inactive; }

        void update(Body &body, Sprite &sprite, const AnimationSet &animations, float /*deltaTime*/,
                    UpdateContext &ctx) noexcept
        {
            switch (data.state)
            {
                case BulletState::moving:
                {
                    assert(ctx.viewport != nullptr);
                    const float relX = body.position.x - ctx.viewport->x;
                    const float relY = body.position.y - ctx.viewport->y;
                    if (relX < 0.0f || relX > ctx.viewport->w || relY < 0.0f || relY > ctx.viewport->h)
                    {
                        data.state = BulletState::inactive;
                    }
                    break;
                }
                case BulletState::colliding:
                {
                    const int animIdx = static_cast<int>(sprite.currentAnimation);
                    if (animIdx >= 0 && static_cast<size_t>(animIdx) < animations.size() &&
                        animations[animIdx].isDone())
                    {
                        data.state = BulletState::inactive;
                    }
                    break;
                }
                case BulletState::inactive:
                    break;
            }
        }
    };
} // namespace Game
