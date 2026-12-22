// Zero-allocation test: after a short warm-up, Game::tick() must not touch the heap, including while shooting and
// with the debug overlay open.
//
// This file replaces the global operator new/delete for the whole game_core_tests binary with counting versions.
// The array and nothrow forms forward to these by default. Over-aligned allocations are not counted; game_core has
// no over-aligned types.

#include "core/game.h"
#include "inputScript.h"
#include "mockPlatform.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <doctest/doctest.h>
#include <new>

namespace
{
    std::size_t gAllocationCount = 0;
} // namespace

void *operator new(std::size_t size)
{
    ++gAllocationCount;
    if (void *block = std::malloc(size == 0 ? 1 : size))
    {
        return block;
    }
    throw std::bad_alloc();
}

void operator delete(void *block) noexcept { std::free(block); }

void operator delete(void *block, std::size_t /*size*/) noexcept { std::free(block); }

namespace
{
    constexpr int WARM_UP_FRAMES = 120;
    constexpr int MEASURED_FRAMES = 600;
    constexpr std::uint32_t SEED = 42;
    constexpr std::size_t MAX_DEBUG_TEXT_LENGTH = 128; // size of the buffer in Game::render()

    static_assert(WARM_UP_FRAMES + MEASURED_FRAMES <= Tests::SCRIPT_FRAMES);

    struct AllocationReport
    {
        std::size_t allocations = 0;
        int allocatingFrames = 0;
        int firstAllocatingFrame = -1;
        std::size_t shotsFired = 0;
        bool debugMode = false;
        std::size_t debugTextLength = 0;
    };

    // Counts only what happens inside tick(): the script and doctest itself are free to allocate.
    AllocationReport measureSession(bool debugOverlay)
    {
        Tests::MockPlatform platform;
        Game::Game game(platform, SEED);

        if (debugOverlay)
        {
            platform.pushKey(Game::KeyInput::Escape, false); // the overlay toggles on key-up
        }

        const auto shots = [&platform]
        { return platform.mockAudio().soundCounts[static_cast<std::size_t>(Game::SoundId::Shoot)]; };

        for (int frame = 0; frame < WARM_UP_FRAMES; ++frame)
        {
            Tests::applyScript(platform, frame);
            game.tick(Tests::FIXED_DT);
        }

        AllocationReport report;
        const std::size_t shotsBefore = shots();
        for (int frame = WARM_UP_FRAMES; frame < WARM_UP_FRAMES + MEASURED_FRAMES; ++frame)
        {
            Tests::applyScript(platform, frame);

            const std::size_t before = gAllocationCount;
            game.tick(Tests::FIXED_DT);
            const std::size_t allocated = gAllocationCount - before;

            if (allocated > 0)
            {
                report.allocations += allocated;
                ++report.allocatingFrames;
                if (report.firstAllocatingFrame < 0)
                {
                    report.firstAllocatingFrame = frame;
                }
            }
        }
        report.shotsFired = shots() - shotsBefore;
        report.debugMode = game.state().debugMode;
        report.debugTextLength = platform.mockRenderer().debugTextLength;
        return report;
    }

    void checkNoAllocations(const AllocationReport &report)
    {
        CHECK(report.shotsFired > 0); // otherwise the shooting path was never measured
        INFO("allocating frames: " << report.allocatingFrames << ", first: " << report.firstAllocatingFrame);
        CHECK(report.allocations == 0);
    }
} // namespace

TEST_CASE("allocations: the counting operator new is in use")
{
    const std::size_t before = gAllocationCount;
    void *block = ::operator new(16);
    const std::size_t allocated = gAllocationCount - before;
    ::operator delete(block);

    CHECK(allocated == 1);
}

TEST_CASE("allocations: ticking the scripted session never allocates")
{
    const AllocationReport report = measureSession(false);
    REQUIRE_FALSE(report.debugMode);
    checkNoAllocations(report);
}

TEST_CASE("allocations: ticking with the debug overlay open never allocates")
{
    const AllocationReport report = measureSession(true);
    REQUIRE(report.debugMode);
    CHECK(report.debugTextLength > 0);
    CHECK(report.debugTextLength <= MAX_DEBUG_TEXT_LENGTH);
    checkNoAllocations(report);
}
