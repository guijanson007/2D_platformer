#pragma once

#include <utility>
#include "core/entity.h"

namespace Game
{
    template<class... Ts>
    struct TypeList
    {
    };

    // Calls f.template operator()<T>() for each T, in order.
    template<class... Ts, class F>
    constexpr void forEachType(TypeList<Ts...> /*unused*/, const F &f)
    {
        (f.template operator()<Ts>(), ...);
    }

    using CollidableTypes = TypeList<Tile, Player, Enemy>; // order matters for the golden test
    using RenderableTypes = TypeList<Tile, Player, Enemy, Bullet>; // order matters for the golden test
} // namespace Game
