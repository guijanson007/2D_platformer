#pragma once

#include "core/gameObject.h"
#include "core/math.h"

#include <array>
#include <vector>

namespace Game
{
    constexpr size_t LAYER_IDX_LEVEL = 0;
    constexpr size_t LAYER_IDX_CHARACTER = 1;

    struct GameState
    {
        std::array<std::vector<GameObject>, 2> layers;
        std::vector<GameObject> backgroundTiles;
        std::vector<GameObject> foregroundTiles;
        std::vector<GameObject> bullets;
        float bg2Scroll = 0.0f;
        float bg3Scroll = 0.0f;
        float bg4Scroll = 0.0f;
        int playerIndex = -1;
        RectF mapViewPort;
        bool debugMode = false;

        void initializeViewPort(float width, float height) { mapViewPort = RectF{0.0f, 0.0f, width, height}; }

        GameObject &player() { return layers[LAYER_IDX_CHARACTER][playerIndex]; }
        [[nodiscard]] const GameObject &player() const { return layers[LAYER_IDX_CHARACTER][playerIndex]; }
    };
} // namespace Game
