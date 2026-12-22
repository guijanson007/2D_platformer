#pragma once

#include "core/timer.h"

#include <algorithm>
#include <array>
#include <cassert>

namespace Game
{
    class Animation
    {
    private:
        Timer m_timer;
        int m_frameCount;

    public:
        Animation() : m_timer(0.0f), m_frameCount(0) {}

        Animation(int frameCount, float length) : m_timer(length), m_frameCount(frameCount) {}

        [[nodiscard]] float getLength() const { return m_timer.getLength(); }

        [[nodiscard]] int currentFrame() const
        {
            if (m_frameCount <= 0 || m_timer.getLength() <= 0.0f)
            {
                return 0;
            }
            const int frame =
                    static_cast<int>(m_timer.getTime() / m_timer.getLength() * static_cast<float>(m_frameCount));
            return std::clamp(frame, 0, m_frameCount - 1);
        }

        void step(float deltaTime) { m_timer.step(deltaTime); }
        [[nodiscard]] bool isDone() const { return m_timer.isTimeout(); }
    };

    inline constexpr size_t MAX_ANIMS = 5;

    struct AnimationSet
    {
        std::array<Animation, MAX_ANIMS> animations;
        std::size_t count{0};

        void resize(size_t countNew)
        {
            assert(countNew <= MAX_ANIMS);
            for (size_t i = 0; i < countNew; ++i)
            {
                animations[i] = Animation();
            }
            count = countNew;
        }

        [[nodiscard]] size_t size() const { return count; }

        Animation &operator[](size_t index)
        {
            assert(index <= count);
            return animations[index];
        }

        const Animation &operator[](size_t index) const
        {
            assert(index <= count);
            return animations[index];
        }
    };

    struct AnimationLibrary
    {
        static constexpr int ANIM_PLAYER_IDLE = 0;
        static constexpr int ANIM_PLAYER_RUN = 1;
        static constexpr int ANIM_PLAYER_SLIDE = 2;
        static constexpr int ANIM_PLAYER_SHOOT = 3;
        static constexpr int ANIM_PLAYER_SLIDE_SHOOT = 4;

        static constexpr int ANIM_BULLET_MOVING = 0;
        static constexpr int ANIM_BULLET_HIT = 1;

        static constexpr int ANIM_ENEMY = 0;
        static constexpr int ANIM_ENEMY_HIT = 1;
        static constexpr int ANIM_ENEMY_DIE = 2;

        AnimationSet playerAnims;
        AnimationSet bulletAnims;
        AnimationSet enemyAnims;

        AnimationLibrary()
        {
            playerAnims.resize(5);
            playerAnims[ANIM_PLAYER_IDLE] = Animation(8, 1.6f);
            playerAnims[ANIM_PLAYER_RUN] = Animation(4, 0.5f);
            playerAnims[ANIM_PLAYER_SLIDE] = Animation(1, 1.0f);
            playerAnims[ANIM_PLAYER_SHOOT] = Animation(4, 0.5f);
            playerAnims[ANIM_PLAYER_SLIDE_SHOOT] = Animation(4, 0.5f);

            bulletAnims.resize(2);
            bulletAnims[ANIM_BULLET_MOVING] = Animation(4, 0.5f);
            bulletAnims[ANIM_BULLET_HIT] = Animation(4, 0.15f);

            enemyAnims.resize(3);
            enemyAnims[ANIM_ENEMY] = Animation(8, 1.0f);
            enemyAnims[ANIM_ENEMY_HIT] = Animation(8, 1.0f);
            enemyAnims[ANIM_ENEMY_DIE] = Animation(18, 2.0f);
        }
    };
} // namespace Game
