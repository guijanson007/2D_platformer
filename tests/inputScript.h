#pragma once

#include "core/input.h"
#include "mockPlatform.h"

namespace Tests
{
    constexpr float FIXED_DT = 1.0f / 60.0f;
    constexpr int SCRIPT_FRAMES = 900;

    // Scripted input for frame `frame`: run right, jump onto the first platform, shoot the enemy there until it
    // dies, turn around, then keep running right, jumping and shooting.
    // Covers player states, bullet/level and bullet/enemy hits, enemy damage and death, and bullet reuse.
    inline void applyScript(MockPlatform &platform, int frame)
    {
        using Game::KeyInput;

        const auto between = [frame](int first, int last) { return frame >= first && frame < last; };

        const bool right = between(60, 200) || between(480, 560) || between(620, 900);
        const bool left = between(420, 480);
        const bool shoot =
                between(200, 420) || between(440, 470) || between(500, 600) || between(700, 760) || between(820, 880);

        platform.setHeld(KeyInput::Right, right);
        platform.setHeld(KeyInput::Left, left);
        platform.setHeld(KeyInput::Shoot, shoot);

        // Jump is event-driven (KeyDown), not a held key.
        if (frame == 150 || frame == 540 || frame == 650 || frame == 780)
        {
            platform.setHeld(KeyInput::Jump, true);
            platform.pushKey(KeyInput::Jump, true);
        }
        else if (frame == 151 || frame == 541 || frame == 651 || frame == 781)
        {
            platform.setHeld(KeyInput::Jump, false);
            platform.pushKey(KeyInput::Jump, false);
        }
    }
} // namespace Tests
