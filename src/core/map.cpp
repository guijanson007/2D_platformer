#include "core/map.h"

#include <cassert>
#include <utility>

namespace Game
{
    Map::Map(int height, int tileSize) : mHeight(height), mTileSize(tileSize)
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

    template<typename EntityT>
    EntityT Map::createEntity(int row, int col, TextureId tex) const
    {
        EntityT e{};
        e.body.position = glm::vec2(static_cast<float>(col * mTileSize),
                                    static_cast<float>(mHeight - ((MAP_ROWS - row) * mTileSize)));
        e.body.direction = glm::vec2(1.0f, 0.0f);
        e.body.collider = RectF(0.0f, 0.0f, static_cast<float>(mTileSize), static_cast<float>(mTileSize));
        e.sprite.texture = tex;
        return e;
    }

    void Map::loadInto(GameState &gs, const AnimationLibrary &anims) const
    {
        [[maybe_unused]] bool playerSpawned = false;

        const auto loadLayer = [this, &gs, &anims, &playerSpawned](const Grid &layer)
        {
            for (int r = 0; r < MAP_ROWS; ++r)
            {
                for (int c = 0; c < MAP_COLS; ++c)
                {
                    switch (layer[r][c])
                    {
                        case 1: // Ground
                        {
                            gs.tiles.push_back(createEntity<Tile>(r, c, TextureId::Ground));
                            break;
                        }
                        case 2: // Panel
                        {
                            gs.tiles.push_back(createEntity<Tile>(r, c, TextureId::Panel));
                            break;
                        }
                        case 3: // Enemy
                        {
                            auto enemy = createEntity<Enemy>(r, c, TextureId::Enemy);
                            enemy.sprite.currentAnimation = AnimationIndex::EnemyShambling;
                            enemy.animations = anims.enemyAnims;
                            enemy.body.collider = RectF(10.0f, 4.0f, 12.0f, 28.0f);
                            enemy.body.maxSpeedX = 15.0f;
                            gs.enemies.push_back(std::move(enemy));
                            break;
                        }
                        case 4: // Player
                        {
                            auto player = createEntity<Player>(r, c, TextureId::PlayerIdle);
                            player.animations = anims.playerAnims;
                            player.sprite.currentAnimation = AnimationIndex::PlayerIdle;
                            player.body.acceleration = glm::vec2(300.0f, 0.0f);
                            player.body.maxSpeedX = 100.0f;
                            player.body.collider = RectF(11.0f, 6.0f, 10.0f, 26.0f);
                            gs.player = std::move(player);
                            playerSpawned = true;
                            break;
                        }
                        case 5: // Grass
                        {
                            gs.foregroundTiles.push_back(createEntity<Tile>(r, c, TextureId::Grass));
                            break;
                        }
                        case 6: // Brick
                        {
                            gs.backgroundTiles.push_back(createEntity<Tile>(r, c, TextureId::Brick));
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

        assert(playerSpawned);
    }
} // namespace Game
