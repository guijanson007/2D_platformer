#pragma once

#include "core/entity.h"
#include "core/math.h"

#include <span>
#include <vector>

namespace Game
{
    struct GameState
    {
        Player player{};
        std::vector<Enemy> enemies;
        std::vector<Bullet> bullets;
        static constexpr size_t MAX_BULLETS = 64;

        std::vector<Tile> tiles;
        std::vector<Tile> backgroundTiles;
        std::vector<Tile> foregroundTiles;

        float bg2Scroll = 0.0f;
        float bg3Scroll = 0.0f;
        float bg4Scroll = 0.0f;

        RectF mapViewPort;
        bool debugMode = false;

        GameState() { bullets.reserve(MAX_BULLETS); }

        void initializeViewPort(float width, float height) { mapViewPort = RectF{0.0f, 0.0f, width, height}; }

        template<class T>
        std::span<T> getEntities()
        {
            if constexpr (std::same_as<T, Player>)
                return {&player, 1}; // singleton as a 1-element span
            else if constexpr (std::same_as<T, Enemy>)
                return enemies;
            else if constexpr (std::same_as<T, Bullet>)
                return bullets;
            else if constexpr (std::same_as<T, Tile>)
                return tiles; // solids only
            else
                static_assert(false, "no container for T"); // compile-time error if T is not handled
        }
    };
} // namespace Game
