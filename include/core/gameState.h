#pragma once

#include "core/entity.h"
#include "core/math.h"

#include <vector>

namespace Game
{
    struct GameState
    {
        Player player{};
        std::vector<Enemy> enemies;
        std::vector<Bullet> bullets;

        std::vector<Tile> tiles;
        std::vector<Tile> backgroundTiles;
        std::vector<Tile> foregroundTiles;

        float bg2Scroll = 0.0f;
        float bg3Scroll = 0.0f;
        float bg4Scroll = 0.0f;

        RectF mapViewPort{};
        bool debugMode = false;

        void initializeViewPort(float width, float height) { mapViewPort = RectF{0.0f, 0.0f, width, height}; }
    };
} // namespace Game
