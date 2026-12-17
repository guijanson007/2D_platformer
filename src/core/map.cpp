#include "core/map.h"

#include <cassert>
#include <utility>

namespace Game
{
Map::Map(int width, int height, int tileSize)
    : mWidth(width),
      mHeight(height),
      mTileSize(tileSize)
{
    /*
     * 1 - Ground
     * 2 - Panel
     * 3 - Enemy
     * 4 - Player
     * 5 - Grass
     * 6 - Brick
     */

    // clang-format off
    mMap = {{
        {0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 2, 0, 0, 0, 0, 0, 2, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 2, 0, 0, 0},
        {0, 0, 4, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 3, 0, 0},
        {0, 0, 0, 0, 0, 0, 2, 3, 0, 0, 0, 0, 0, 0, 0, 2, 3, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 2, 2, 2, 2, 2, 0, 0, 0, 0, 2, 2, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0},
        {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1}
    }};

    mForegroundMap = {{
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {5, 0, 0, 5, 5, 5, 0, 5, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}
    }};

    mBackgroundMap = {{
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 6, 6, 6, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 6, 0, 6, 6, 6, 6, 0, 0, 0, 0, 6, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}
    }};
    // clang-format on
}

GameObject Map::createObject(int row, int col, TextureId tex,
                             ObjectData data) const
{
    GameObject o;
    o.data = std::move(data);
    o.position = glm::vec2(static_cast<float>(col * mTileSize),
                           static_cast<float>(mHeight - (MAP_ROWS - row) * mTileSize));
    o.texture = tex;
    o.collider = RectF(0.0f, 0.0f, static_cast<float>(mTileSize),
                       static_cast<float>(mTileSize));
    return o;
}

void Map::loadInto(GameState &gs, const AnimationLibrary &anims) const
{
    const auto loadLayer = [this, &gs, &anims](const Grid &layer)
    {
        for (int r = 0; r < MAP_ROWS; ++r)
        {
            for (int c = 0; c < MAP_COLS; ++c)
            {
                switch (layer[r][c])
                {
                    case 1: // Ground
                    {
                        gs.layers[LAYER_IDX_LEVEL].push_back(
                            createObject(r, c, TextureId::Ground, LevelData{}));
                        break;
                    }
                    case 2: // Panel
                    {
                        gs.layers[LAYER_IDX_LEVEL].push_back(
                            createObject(r, c, TextureId::Panel, LevelData{}));
                        break;
                    }
                    case 3: // Enemy
                    {
                        GameObject enemy =
                            createObject(r, c, TextureId::Enemy, EnemyData{});
                        enemy.currentAnimation = AnimationLibrary::ANIM_ENEMY;
                        enemy.animations = anims.enemyAnims;
                        enemy.collider = RectF(10.0f, 4.0f, 12.0f, 28.0f);
                        enemy.maxSpeedX = 15.0f;
                        enemy.dynamic = true;
                        gs.layers[LAYER_IDX_CHARACTER].push_back(
                            std::move(enemy));
                        break;
                    }
                    case 4: // Player
                    {
                        GameObject player = createObject(
                            r, c, TextureId::PlayerIdle, PlayerData{});
                        player.animations = anims.playerAnims;
                        player.currentAnimation =
                            AnimationLibrary::ANIM_PLAYER_IDLE;
                        player.acceleration = glm::vec2(300.0f, 0.0f);
                        player.maxSpeedX = 100.0f;
                        player.dynamic = true;
                        player.collider = RectF(11.0f, 6.0f, 10.0f, 26.0f);
                        gs.layers[LAYER_IDX_CHARACTER].push_back(
                            std::move(player));
                        gs.playerIndex =
                            static_cast<int>(
                                gs.layers[LAYER_IDX_CHARACTER].size()) -
                            1;
                        break;
                    }
                    case 5: // Grass
                    {
                        gs.foregroundTiles.push_back(
                            createObject(r, c, TextureId::Grass, LevelData{}));
                        break;
                    }
                    case 6: // Brick
                    {
                        gs.backgroundTiles.push_back(
                            createObject(r, c, TextureId::Brick, LevelData{}));
                        break;
                    }
                    default:
                        break;
                }
            }
        }
    };

    loadLayer(mMap);
    loadLayer(mBackgroundMap);
    loadLayer(mForegroundMap);

    assert(gs.playerIndex != -1);
}
} // namespace Game
