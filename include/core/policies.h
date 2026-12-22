#pragma once

#include "core/components.h"

#include <algorithm>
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
        const InputState &input;
        std::vector<BulletSpawnRequest> &bulletSpawns;
    };

    // --- CONCEPTS ---

    template<typename T>
    concept PhysicsPolicy = requires(T policy, Body &body, float deltaTime) {
        { policy.update(body, deltaTime) } -> std::same_as<void>;
    };

    template<typename T>
    concept BehaviourPolicy = requires(T policy, Body &body, Sprite &sprite, float deltaTime, UpdateContext &ctx) {
        { policy.update(body, sprite, deltaTime, ctx) } -> std::same_as<void>;
    };

    // --- PHYSICS POLICIES ---

    struct StaticPhysics
    {
        void update(Body &, float) const noexcept {}
    };

    struct GroundedPhysics
    {
        void update(Body &body, float deltaTime) const noexcept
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
        void update(Body &body, float deltaTime) const noexcept { body.position += body.velocity * deltaTime; }
    };

    // --- BEHAVIOUR POLICIES ---

    struct NoBehaviour
    {
        void update(Body &, Sprite &, float, UpdateContext &) const noexcept {}
    };

    struct PlayerBehaviour
    {
        PlayerData data{};

        void update(Body &body, Sprite &sprite, float deltaTime, UpdateContext &ctx)
        {
            handleInput(body, ctx.input, deltaTime);
            updateStateMachine(body, sprite, ctx.input.shoot);
            handleShooting(body, deltaTime, ctx);
        }

    private:
        static void handleInput(Body &body, const InputState &input, float deltaTime) noexcept
        {
            float moveDir = 0.0f;
            if (input.left)
            {
                moveDir -= 1.0f;
            }
            if (input.right)
            {
                moveDir += 1.0f;
            }

            if (moveDir != 0.0f)
            {
                body.direction.x = moveDir;
                body.acceleration.x = moveDir * PLAYER_ACCEL;
            }
            else
            {
                body.acceleration.x = 0.0f;
                if (body.velocity.x != 0.0f)
                {
                    const float decel = 1.5f * PLAYER_ACCEL * deltaTime;
                    if (std::abs(body.velocity.x) <= decel)
                    {
                        body.velocity.x = 0.0f;
                    }
                    else
                    {
                        body.velocity.x -= std::copysign(decel, body.velocity.x);
                    }
                }
            }

            if (input.jump && body.grounded)
            {
                body.velocity.y = -PLAYER_JUMP_SPEED;
                body.grounded = false;
            }
        }

        void updateStateMachine(const Body &body, Sprite &sprite, bool shooting) noexcept
        {
            const bool hasInput = std::abs(body.acceleration.x) > 0.01f;

            if (!body.grounded)
            {
                data.state = PlayerState::jumping;
            }
            else if (hasInput)
            {
                data.state = PlayerState::running;
            }
            else
            {
                data.state = PlayerState::idle;
            }

            switch (data.state)
            {
                case PlayerState::idle:
                    sprite.texture = shooting ? TextureId::PlayerShoot : TextureId::PlayerIdle;
                    sprite.currentAnimation = shooting ? AnimationIndex::PlayerShoot : AnimationIndex::PlayerIdle;
                    break;
                case PlayerState::running:
                    if (body.velocity.x * body.direction.x < 0.0f && body.grounded)
                    {
                        sprite.texture = shooting ? TextureId::PlayerSlideShoot : TextureId::PlayerSlide;
                        sprite.currentAnimation =
                                shooting ? AnimationIndex::PlayerSlideShoot : AnimationIndex::PlayerSlide;
                    }
                    else
                    {
                        sprite.texture = shooting ? TextureId::PlayerRunShoot : TextureId::PlayerRun;
                        sprite.currentAnimation = AnimationIndex::PlayerRun;
                    }
                    break;
                case PlayerState::jumping:
                    sprite.texture = shooting ? TextureId::PlayerRunShoot : TextureId::PlayerRun;
                    sprite.currentAnimation = AnimationIndex::PlayerRun;
                    break;
            }
        }

        void handleShooting(const Body &body, float deltaTime, UpdateContext &ctx)
        {
            data.weaponTimer.step(deltaTime);

            if (ctx.input.shoot && data.weaponTimer.isTimeout())
            {
                const float facing = (body.direction.x != 0.0f) ? body.direction.x : 1.0f;
                const glm::vec2 dir{facing, 0.0f};

                ctx.bulletSpawns.push_back(BulletSpawnRequest{
                        .position = body.position,
                        .velocity = dir * BULLET_SPEED,
                        .direction = dir,
                });

                data.weaponTimer.reset();
            }
        }
    };

    struct EnemyBehaviour
    {
        EnemyData data{};

        void update(Body &, Sprite &sprite, float deltaTime, UpdateContext &)
        {
            if (data.state == EnemyState::damaged)
            {
                data.damagedTimer.step(deltaTime);
                if (data.damagedTimer.isTimeout())
                {
                    if (data.healthPoints > 0)
                    {
                        data.state = EnemyState::shambling;
                        sprite.texture = TextureId::Enemy;
                        sprite.currentAnimation = AnimationIndex::EnemyShambling;
                    }
                    else
                    {
                        data.state = EnemyState::dead;
                        sprite.texture = TextureId::EnemyDie;
                        sprite.currentAnimation = AnimationIndex::EnemyDie;
                    }
                }
            }
        }
    };

    struct BulletBehaviour
    {
        BulletData data{};

        void update(Body &, Sprite &, float, UpdateContext &) noexcept {}
    };
} // namespace Game
