#pragma once

#include <algorithm>
#include <cstdint>
#include <optional>

namespace Game
{
    struct SizeF
    {
        float w = 0.0f;
        float h = 0.0f;
    };

    struct Color
    {
        uint8_t r = 255;
        uint8_t g = 255;
        uint8_t b = 255;
        uint8_t a = 255;
    };

    struct ColorMod
    {
        float r = 1.0f;
        float g = 1.0f;
        float b = 1.0f;
    };

    struct RectF
    {
        float x = 0.0f;
        float y = 0.0f;
        float w = 0.0f;
        float h = 0.0f;

        constexpr RectF() = default;
        constexpr RectF(float x, float y, float w, float h) : x(x), y(y), w(w), h(h) {}

        [[nodiscard]] static constexpr std::optional<RectF> intersect(const RectF &a, const RectF &b)
        {
            const float left = std::max(a.x, b.x);
            const float top = std::max(a.y, b.y);
            const float right = std::min(a.x + a.w, b.x + b.w);
            const float bottom = std::min(a.y + a.h, b.y + b.h);

            if (right > left && bottom > top)
            {
                return RectF{left, top, right - left, bottom - top};
            }
            return std::nullopt;
        }
    };
} // namespace Game
