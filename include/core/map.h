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
    Map(int width, int height, int tileSize = 32);
    ~Map() = default;

    void loadInto(GameState &gs, const AnimationLibrary &anims) const;

  private:
    using Grid = std::array<std::array<short, MAP_COLS>, MAP_ROWS>;

    int mWidth;
    int mHeight;
    int mTileSize;
    Grid mMap{};
    Grid mForegroundMap{};
    Grid mBackgroundMap{};

    [[nodiscard]] GameObject createObject(int row, int col, TextureId tex,
                                          ObjectData data = LevelData{}) const;
};
} // namespace Game
