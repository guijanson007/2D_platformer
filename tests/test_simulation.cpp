// Golden-master test: runs the real Game headlessly for a scripted 900-frame session with a fixed seed and
// compares periodic snapshots of the world against tests/golden/simulation_baseline.txt.
//
// Floats are printed as hexadecimal (std::format "{:a}"), so the comparison is bit-exact.
// To regenerate the baseline after an intentional behaviour change:
//   SIMPLE_GAME_UPDATE_GOLDEN=1 ./build/game_core_tests -tc="simulation*"
// and say why in the commit message.

#include "core/game.h"
#include "inputScript.h"
#include "mockPlatform.h"

#include <algorithm>
#include <cstdlib>
#include <doctest/doctest.h>
#include <format>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace
{
    constexpr int SNAPSHOT_EVERY = 60;
    constexpr std::uint32_t SEED = 42;

    // The only part of this test that knows how GameState stores entities.
    std::string snapshot(int frame, const Game::GameState &gs, const Tests::MockPlatform &platform)
    {
        std::string out = std::format("frame {}\n", frame);

        const Game::GameObject &player = gs.player();
        const auto &playerData = std::get<Game::PlayerData>(player.data);
        out += std::format("  player pos=({:a},{:a}) vel=({:a},{:a}) dir={:a} grounded={} state={}\n",
                           player.position.x, player.position.y, player.velocity.x, player.velocity.y, player.direction,
                           player.grounded, static_cast<int>(playerData.state));

        const auto &characters = gs.layers[Game::LAYER_IDX_CHARACTER];
        for (std::size_t i = 0; i < characters.size(); ++i)
        {
            const Game::GameObject &obj = characters[i];
            if (const auto *enemy = std::get_if<Game::EnemyData>(&obj.data))
            {
                out += std::format("  enemy pos=({:a},{:a}) vel=({:a},{:a}) hp={} state={}\n", obj.position.x,
                                   obj.position.y, obj.velocity.x, obj.velocity.y, enemy->healthPoints,
                                   static_cast<int>(enemy->state));
            }
        }

        // Bullets are recorded sorted by position so the result does not depend on how they are stored.
        std::vector<std::pair<float, float>> bullets;
        for (const Game::GameObject &bullet: gs.bullets)
        {
            if (std::get<Game::BulletData>(bullet.data).state != Game::BulletState::inactive)
            {
                bullets.emplace_back(bullet.position.x, bullet.position.y);
            }
        }
        std::ranges::sort(bullets);
        out += std::format("  bullets live={}", bullets.size());
        for (const auto &[x, y]: bullets)
        {
            out += std::format(" ({:a},{:a})", x, y);
        }
        out += '\n';

        const auto &sounds = platform.mockAudio().soundCounts;
        out += std::format("  sounds shoot={} hit={} enemyHit={}\n", sounds[0], sounds[1], sounds[2]);
        return out;
    }

    std::string runSession()
    {
        Tests::MockPlatform platform;
        Game::Game game(platform, SEED);

        std::string log;
        for (int frame = 0; frame < Tests::SCRIPT_FRAMES; ++frame)
        {
            Tests::applyScript(platform, frame);
            game.tick(Tests::FIXED_DT);
            if ((frame + 1) % SNAPSHOT_EVERY == 0)
            {
                log += snapshot(frame + 1, game.state(), platform);
            }
        }
        return log;
    }

    std::vector<std::string> splitLines(const std::string &text)
    {
        std::vector<std::string> lines;
        std::istringstream stream(text);
        for (std::string line; std::getline(stream, line);)
        {
            lines.push_back(line);
        }
        return lines;
    }

    const char *const BASELINE_PATH = GOLDEN_DIR "/simulation_baseline.txt";
} // namespace

TEST_CASE("simulation: scripted session matches the golden baseline")
{
    const std::string actual = runSession();

    if (const char *update = std::getenv("SIMPLE_GAME_UPDATE_GOLDEN"); update != nullptr && update[0] == '1')
    {
        std::ofstream(BASELINE_PATH, std::ios::binary) << actual;
        MESSAGE("Golden baseline rewritten: " << std::string(BASELINE_PATH));
        return;
    }

    std::ifstream file(BASELINE_PATH, std::ios::binary);
    REQUIRE_MESSAGE(file.good(),
                    "Missing baseline " << std::string(BASELINE_PATH) << "; run with SIMPLE_GAME_UPDATE_GOLDEN=1");
    const std::string expected((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

    // Report the first differing line instead of two multi-kilobyte strings.
    const std::vector<std::string> expectedLines = splitLines(expected);
    const std::vector<std::string> actualLines = splitLines(actual);
    for (std::size_t i = 0; i < std::min(expectedLines.size(), actualLines.size()); ++i)
    {
        INFO("baseline line " << (i + 1));
        REQUIRE(actualLines[i] == expectedLines[i]);
    }
    REQUIRE(actualLines.size() == expectedLines.size());
}

TEST_CASE("simulation: same seed gives the same session") { CHECK(runSession() == runSession()); }
