#pragma once

#include "core/animation.h"
#include "core/gameState.h"

#include <array>

namespace Game
{
    constexpr int MAP_ROWS = 5;
    constexpr int MAP_COLS = 50;

    class Map
    {
    public:
        explicit Map(int height, int tileSize = 32);

        void loadInto(GameState &gs, const AnimationLibrary &anims) const;

    private:
        using Grid = std::array<std::array<short, MAP_COLS>, MAP_ROWS>;

        int mHeight;
        int mTileSize;
        Grid mMap{};
        Grid mForegroundMap{};
        Grid mBackgroundMap{};

        template<typename EntityT>
        [[nodiscard]] EntityT createEntity(int row, int col, TextureId tex) const;
    };
} // namespace Game
