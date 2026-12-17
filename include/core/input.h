#pragma once

#include <variant>

namespace Game
{
enum class KeyInput
{
    Left,
    Right,
    Jump,
    Shoot,
    ToggleFullscreen,
    Escape,
    None
};

enum class EventType
{
    NoEvent,
    Quit,
    WindowResized,
    KeyDown,
    KeyUp
};

struct KeyEventData
{
    KeyInput key = KeyInput::None;
};

struct WindowResizeData
{
    int width = 0;
    int height = 0;
};

struct Event
{
    EventType type = EventType::NoEvent;
    std::variant<std::monostate, KeyEventData, WindowResizeData> payload{};
};
} // namespace Game
