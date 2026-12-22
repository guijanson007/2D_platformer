#pragma once

#include "core/animation.h"
#include "core/components.h"
#include "core/policies.h"

#include <vector>

namespace Game
{
    using AnimationSet = std::vector<Animation>;

    template<PhysicsPolicy Physics, BehaviourPolicy Behaviour>
    class Entity
    {
    public:
        using PhysicsType = Physics;
        using BehaviourType = Behaviour;

        Body body{};
        Sprite sprite{};
        AnimationSet animations;
        [[no_unique_address]] Physics physics{};
        [[no_unique_address]] Behaviour behaviour{};

        void update(float deltaTime, UpdateContext &ctx)
        {
            if (sprite.shouldFlash && sprite.flashTimer.step(deltaTime))
            {
                sprite.shouldFlash = false;
            }

            const int animIdx = static_cast<int>(sprite.currentAnimation);
            if (animIdx >= 0 && static_cast<size_t>(animIdx) < animations.size())
            {
                animations[animIdx].step(deltaTime);
            }

            behaviour.update(body, sprite, deltaTime, ctx);
            physics.update(body, deltaTime);
        }
    };

    using Tile = Entity<StaticPhysics, NoBehaviour>;
    using Player = Entity<GroundedPhysics, PlayerBehaviour>;
    using Enemy = Entity<GroundedPhysics, EnemyBehaviour>;
    using Bullet = Entity<BallisticPhysics, BulletBehaviour>;
} // namespace Game
