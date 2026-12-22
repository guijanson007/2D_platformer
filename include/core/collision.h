#pragma once

#include "core/components.h"
#include "core/entity.h"
#include "core/math.h"

#include <optional>
#include <type_traits>
#include <vector>

namespace Game
{
    struct CollisionContext
    {
        std::vector<SoundId> *sounds = nullptr;
    };

    inline std::optional<RectF> findOverlap(const Body &a, const Body &b)
    {
        const RectF rectA(a.position.x + a.collider.x, a.position.y + a.collider.y, a.collider.w, a.collider.h);
        const RectF rectB(b.position.x + b.collider.x, b.position.y + b.collider.y, b.collider.w, b.collider.h);
        return RectF::intersect(rectA, rectB);
    }

    inline void resolveOverlap(Body &dynamicBody, const RectF &overlap) noexcept
    {
        if (overlap.w < overlap.h)
        {
            if (dynamicBody.velocity.x > 0.0f)
            {
                dynamicBody.position.x -= overlap.w;
            }
            else if (dynamicBody.velocity.x < 0.0f)
            {
                dynamicBody.position.x += overlap.w;
            }
            dynamicBody.velocity.x = 0.0f;
        }
        else
        {
            if (dynamicBody.velocity.y > 0.0f)
            {
                dynamicBody.position.y -= overlap.h;
            }
            else if (dynamicBody.velocity.y < 0.0f)
            {
                dynamicBody.position.y += overlap.h;
            }
            dynamicBody.velocity.y = 0.0f;
        }
    }

    // --- PRIMARY TEMPLATE ---

    template<typename A, typename B>
    struct CollisionPolicy
    {
        static constexpr bool enabled = false;
    };

    // --- SPECIALIZATIONS ---

    template<>
    struct CollisionPolicy<Player, Tile>
    {
        static constexpr bool enabled = true;

        static void resolve(Player &player, const Tile & /*tile*/, const RectF &overlap,
                            CollisionContext & /*ctx*/) noexcept
        {
            resolveOverlap(player.body, overlap);
        }
    };

    template<>
    struct CollisionPolicy<Player, Enemy>
    {
        static constexpr bool enabled = true;

        static void resolve(Player &player, const Enemy &enemy, const RectF & /*overlap*/,
                            CollisionContext & /*ctx*/) noexcept
        {
            if (enemy.behaviour.data.state != EnemyState::dead)
            {
                player.body.velocity = glm::vec2(-100.0f * player.body.direction.x, 0.0f);
            }
        }
    };

    template<>
    struct CollisionPolicy<Bullet, Tile>
    {
        static constexpr bool enabled = true;

        static void resolve(Bullet &bullet, const Tile & /*tile*/, const RectF &overlap, CollisionContext &ctx)
        {
            if (bullet.behaviour.data.state != BulletState::moving)
            {
                return;
            }

            if (ctx.sounds != nullptr)
            {
                ctx.sounds->push_back(SoundId::ShootHit);
            }
            resolveOverlap(bullet.body, overlap);
            bullet.body.velocity = glm::vec2(0.0f);
            bullet.behaviour.data.state = BulletState::colliding;
            bullet.sprite.texture = TextureId::BulletHit;
            bullet.sprite.currentAnimation = AnimationIndex::BulletHit;
        }
    };

    template<>
    struct CollisionPolicy<Bullet, Enemy>
    {
        static constexpr bool enabled = true;

        static void resolve(Bullet &bullet, Enemy &enemy, const RectF &overlap, CollisionContext &ctx)
        {
            if (bullet.behaviour.data.state != BulletState::moving || enemy.behaviour.data.state == EnemyState::dead)
            {
                return;
            }

            enemy.body.direction.x = -bullet.body.direction.x;
            enemy.sprite.shouldFlash = true;
            enemy.sprite.flashTimer.reset();
            enemy.sprite.texture = TextureId::EnemyHit;
            enemy.sprite.currentAnimation = AnimationIndex::EnemyHit;
            enemy.behaviour.data.state = EnemyState::damaged;
            enemy.behaviour.data.healthPoints -= 10;

            if (enemy.behaviour.data.healthPoints <= 0)
            {
                enemy.behaviour.data.state = EnemyState::dead;
                enemy.sprite.texture = TextureId::EnemyDie;
                enemy.sprite.currentAnimation = AnimationIndex::EnemyDie;
            }

            if (ctx.sounds != nullptr)
            {
                ctx.sounds->push_back(SoundId::EnemyHit);
            }

            resolveOverlap(bullet.body, overlap);
            bullet.body.velocity = glm::vec2(0.0f);
            bullet.behaviour.data.state = BulletState::colliding;
            bullet.sprite.texture = TextureId::BulletHit;
            bullet.sprite.currentAnimation = AnimationIndex::BulletHit;
        }
    };

    template<>
    struct CollisionPolicy<Enemy, Tile>
    {
        static constexpr bool enabled = true;

        static void resolve(Enemy &enemy, const Tile & /*tile*/, const RectF &overlap,
                            CollisionContext & /*ctx*/) noexcept
        {
            resolveOverlap(enemy.body, overlap);
        }
    };

    template<>
    struct CollisionPolicy<Enemy, Player>
    {
        static constexpr bool enabled = true;

        static void resolve(Enemy &enemy, const Player & /*player*/, const RectF &overlap,
                            CollisionContext & /*ctx*/) noexcept
        {
            resolveOverlap(enemy.body, overlap);
        }
    };

    template<>
    struct CollisionPolicy<Enemy, Enemy>
    {
        static constexpr bool enabled = true;

        static void resolve(Enemy &enemyA, const Enemy & /*enemyB*/, const RectF &overlap,
                            CollisionContext & /*ctx*/) noexcept
        {
            resolveOverlap(enemyA.body, overlap);
        }
    };

    // --- DISPATCHER ---

    template<typename A, typename B>
    bool resolveCollision(A &a, B &b, CollisionContext &ctx)
    {
        // std::remove_cv_t is necessary to dispatch correctly when A or B is a const type, since the specializations
        // are defined for non-const types.
        using Policy = CollisionPolicy<std::remove_cv_t<A>, std::remove_cv_t<B>>;
        if constexpr (Policy::enabled)
        {
            if (const auto overlap = findOverlap(a.body, b.body))
            {
                Policy::resolve(a, b, *overlap, ctx);
                return true;
            }
        }
        return false;
    }
} // namespace Game
