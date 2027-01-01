// Test tool, never part of a release: walks a list of places in one run, so that
// SOTC_TEXTURE_KEY_LOG sees textures no scripted route on foot can reach.
// Linked into a private game.exe only (docs/texture-system/AGENT_HANDOFF.md).
//
// SOTC_QA_TOUR="boss 3;area 44;area 45 -291 -236" (USA disc). SOTC_QA_DWELL is
// the stay in VBlanks after each load, 1200 by default. A step reuses the game's
// own debug reload (st_reloadtask), which streams an area in around Wander.
//   boss N         makes colossus N the current one and goes to its arena's entrance, then hops
//                  near the colossus. If it does not appear, starts its introduction (SCRFuncBootBoss)
//   area N         goes to area N (row * 10 + column) and hops around it
//   area N x z     goes to the ground at a world position and stays
//   area N x y z   the same at an exact height
//   win N          does what the death of colossus N does: marks it dead and returns to the shrine
//   fight N        starts a time attack against colossus N, as its stone does, and stays near it
//   item N         gives Wander time attack reward N and puts it on
//   event N        asks the game flow for an event: 1 game over, 4 ending, 5 return to the shrine
//                  after a victory over the current colossus

#include "game_overrides.h"
#include "ps2_runtime.h"
#include "ps2_runtime_macros.h"
#include "runtime/ee_scheduler.h"
#include "../../game/overrides/sotc_decomp.h"

#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>
#include <vector>

namespace
{
    constexpr uint32_t kUpdateCamera = 0x01162E30u;  // update_camera_obj: once a frame, in a guest thread
    constexpr uint32_t kBossIndex = 0x011DF6ECu;
    // What st_gameflow reads when a stone's menu closes: the menu was open, it was the time attack
    // one, "start" was chosen, and the colossus and mode to play.
    constexpr uint32_t kStoneMenu = 0x01465BCCu, kReplayMenu = 0x01465D2Cu, kStonePhase = 0x01466D34u;
    constexpr uint32_t kGiveItem = 0x0134FB58u; // omakeGetAndSelectSet: reward, from 0
    constexpr uint32_t kFightBoss = 0x011E4098u, kFightMode = 0x011E409Cu;
    constexpr uint32_t kSetDeadBoss = 0x0134A338u, kSetActiveBoss = 0x013494D8u;
    constexpr uint32_t kSetBossProgress = 0x0134A000u; // time attack's: every colossus before kBossIndex is dead
    constexpr uint32_t kStartBossDemo = 0x01349A98u; // bossStatStartDemo
    constexpr uint32_t kClipGroup = 0x0112D590u;     // segment against a collision group
    constexpr uint32_t kSetGeometry = 0x01341448u;   // actor, quaternion, position
    constexpr uint32_t kCollisionManager = 0x0118CB20u;
    constexpr uint32_t kReloadStage = 0x01465E04u, kReloadArea = 0x01465E08u; // read by st_reloadtask
    constexpr uint32_t kReloadPosition = 0x011E3EB0u, kReloadRotation = 0x011E3EC0u;
    constexpr uint32_t kCurrentStage = 0x0146595Cu;
    constexpr uint32_t kPlayer = 0x01465EA4u, kAttract = 0x01465E38u, kGameFlowEvent = 0x011E0150u, kCanDie = 0x01465E48u;
    constexpr uint32_t kBossGroup = 0x01465908u, kActorTable = 0x0021B900u; // group: actor index in the low half; 24-byte rows
    constexpr uint32_t kBossRecord = 0xECu;
    constexpr float kApproach = 60.f;
    constexpr uint64_t kHop = 120;
    constexpr uint64_t kSettle = 420;
    constexpr uint64_t kIntroSkipped = 6600; // the route skips the opening at VBlank 6490; the title screen passes the checks below

    struct Step
    {
        std::string kind;
        int number = 0;
        std::vector<float> at;
    };

    PS2Runtime::RecompiledFunction g_updateCamera = nullptr;
    std::vector<Step> g_steps;
    size_t g_next = 0;
    uint64_t g_since = 0, g_logged = 0, g_dwell = 1200;
    enum class Move { Stay, Drop, Hop, Boss };
    Move g_move = Move::Stay;
    std::array<float, 3> g_centre{};
    int g_point = 0;
    uint64_t g_hopped = 0;
    bool g_failed = false;

    template <typename T>
    T get(const uint8_t *ram, uint32_t address)
    {
        T value;
        std::memcpy(&value, ram + (address & 0x01FFFFFFu), sizeof(value));
        return value;
    }
    template <typename T>
    void put(uint8_t *ram, uint32_t address, const T &value) { std::memcpy(ram + (address & 0x01FFFFFFu), &value, sizeof(value)); }

    uint32_t call(uint8_t *ram, const R5900Context &from, PS2Runtime *runtime, uint32_t target, std::array<uint32_t, 4> args)
    {
        R5900Context ctx = from;
        for (int i = 0; i < 4; ++i)
            SET_GPR_U32(&ctx, 4 + i, args[i]);
        sotc_decomp::callGuest(ram, &ctx, runtime, target, GPR_U32(&from, 31), GPR_U32(&from, 29) - 0x800u);
        return GPR_U32(&ctx, 2);
    }

    // Records of the boss status sheet, found the way sotc_achievements.h does.
    uint32_t bossRecord(const uint8_t *ram, int boss)
    {
        const uint32_t sheet = (get<uint32_t>(ram, 0x0134A4D4u) << 16) + static_cast<int16_t>(get<uint32_t>(ram, 0x0134A4DCu) & 0xFFFFu);
        return get<uint32_t>(ram, sheet + 0xCu) == 16u ? get<uint32_t>(ram, sheet + 0x10u) + (boss - 1) * kBossRecord : 0;
    }

    std::array<float, 3> areaCentre(int area)
    {
        return {2700.f - 600.f * (area % 10), 0.f, 600.f * (area / 10) - 2700.f};
    }

    // The highest solid ground under a point, over every collision group. The world
    // has a floor at -300 and a ceiling at 300 that are not places to stand on.
    bool ground(uint8_t *ram, const R5900Context &ctx, PS2Runtime *runtime, float x, float z, float &height)
    {
        const uint32_t manager = get<uint32_t>(ram, kCollisionManager);
        if (!manager)
            return false;
        const uint32_t work = GPR_U32(&ctx, 29) - 0x400u;
        bool found = false;
        for (uint32_t group = manager + 0x64u, end = group + 64u; group < end; group += 4u)
        {
            if (!get<uint32_t>(ram, group))
                continue;
            std::memset(ram + (work & 0x01FFFFFFu), 0, 0x80);
            put(ram, work + 0x80u, std::array<float, 4>{x, 299.f, z, 1.f});
            put(ram, work + 0x90u, std::array<float, 4>{x, -299.f, z, 1.f});
            if (!call(ram, ctx, runtime, kClipGroup, {work, work + 0x80u, work + 0x90u, group}))
                continue;
            const float y = get<float>(ram, work + 0x44u);
            if (!std::isfinite(y))
                continue;
            height = found ? std::max(height, y) : y;
            found = true;
        }
        return found;
    }

    void place(uint8_t *ram, const R5900Context &ctx, PS2Runtime *runtime, uint32_t player, float x, float y, float z)
    {
        const uint32_t work = GPR_U32(&ctx, 29) - 0x400u;
        put(ram, work, std::array<float, 4>{0.f, 0.f, 0.f, 1.f});
        put(ram, work + 16u, std::array<float, 4>{x, y, z, 1.f});
        call(ram, ctx, runtime, kSetGeometry, {player, work, work + 16u, 0});
    }

    bool approachBoss(uint8_t *ram, const R5900Context &ctx, PS2Runtime *runtime, uint32_t player, const std::array<float, 3> &at)
    {
        const uint32_t index = get<uint32_t>(ram, kBossGroup) & 0xFFFFu;
        const auto colossus = [&](uint32_t slot) {
            const uint32_t object = get<uint32_t>(ram, kActorTable + slot * 24u);
            return object >= 0x00100000u && object < 0x02000000u - 0xACu && ram[object + 8u] == 9u ? object : 0u;
        };
        // Animals have the same type: only the active group tells them apart.
        const uint32_t actor = index ? colossus(index) : 0u;
        if (!actor)
            return false;
        const auto boss = get<std::array<float, 3>>(ram, actor + 0xA0u);
        const float dx = at[0] - boss[0], dz = at[2] - boss[2], distance = std::hypot(dx, dz);
        std::fprintf(stderr, "[tour] colossus at %.1f %.1f %.1f, distance %.1f\n", boss[0], boss[1], boss[2], distance);
        const float scale = kApproach / std::max(distance, 1.f);
        const float x = boss[0] + dx * scale, z = boss[2] + dz * scale;
        float height = 0.f;
        if (distance > kApproach && ground(ram, ctx, runtime, x, z, height))
            place(ram, ctx, runtime, player, x, height + 1.f, z);
        return true;
    }

    // The next point with ground on a spiral that covers most of an area.
    void hop(uint8_t *ram, const R5900Context &ctx, PS2Runtime *runtime, uint32_t player)
    {
        for (int tries = 0; tries < 56; ++tries)
        {
            const float radius = 38.f * std::sqrt(static_cast<float>(g_point)), angle = 2.39996f * static_cast<float>(g_point);
            const float x = g_centre[0] + radius * std::cos(angle), z = g_centre[2] + radius * std::sin(angle);
            float height = 0.f;
            g_point = (g_point + 1) % 56;
            if (!ground(ram, ctx, runtime, x, z, height))
                continue;
            std::fprintf(stderr, "[tour] ground at %.1f %.1f %.1f\n", x, height, z);
            place(ram, ctx, runtime, player, x, height + 1.f, z);
            return;
        }
        std::fputs("[tour] no ground\n", stderr);
    }

    void go(uint8_t *ram, const R5900Context &ctx, PS2Runtime *runtime, const Step &step)
    {
        g_move = Move::Stay;
        if (step.kind == "event")
        {
            put(ram, kGameFlowEvent, step.number);
            std::fprintf(stderr, "[tour] step %zu event %d\n", g_next, step.number);
            return;
        }
        if (step.kind == "item")
        {
            call(ram, ctx, runtime, kGiveItem, {static_cast<uint32_t>(step.number) - 1u, 0, 0, 0});
            std::fprintf(stderr, "[tour] step %zu item %d\n", g_next, step.number);
            return;
        }
        if (step.kind == "fight")
        {
            put(ram, kFightBoss, step.number - 1);
            put(ram, kFightMode, 0);
            put(ram, kReplayMenu, 0);
            put(ram, kStonePhase, 8);
            put(ram, kStoneMenu, 1);
            g_move = Move::Boss;
            g_point = 2; // it starts by itself
            std::fprintf(stderr, "[tour] step %zu fight %d\n", g_next, step.number);
            return;
        }
        if (step.kind == "win")
        {
            const uint32_t record = bossRecord(ram, step.number);
            if (!record)
            {
                std::fprintf(stderr, "[tour] skipped win %d: no boss table\n", step.number);
                g_failed = true;
                return;
            }
            call(ram, ctx, runtime, kSetDeadBoss, {record, 0, 0, 0});
            call(ram, ctx, runtime, kSetActiveBoss, {step.number < 16 ? record + kBossRecord : 0u, 0, 0, 0});
            put(ram, kGameFlowEvent, 5);
            std::fprintf(stderr, "[tour] step %zu win %d\n", g_next, step.number);
            return;
        }
        int area = step.number;
        std::array<float, 4> offset{0.f, 300.f, 0.f, 0.f}, rotation{0.f, 0.f, 0.f, 1.f};
        if (step.kind == "boss")
        {
            const uint32_t record = bossRecord(ram, step.number);
            if (!record)
            {
                std::fprintf(stderr, "[tour] skipped boss %d: no boss table\n", step.number);
                g_failed = true;
                return;
            }
            put(ram, kBossIndex, step.number - 1);
            call(ram, ctx, runtime, kSetBossProgress, {});
            area = ram[(record + 0x51u) & 0x01FFFFFFu];
            // The game's own arrival point for this arena (bossStatSekibanJumpSetHorsePos).
            offset = {-get<float>(ram, record + 0x64u), get<float>(ram, record + 0x68u) + 2.f, -get<float>(ram, record + 0x6Cu), 0.f};
        }
        else if (step.at.size() >= 2)
        {
            const auto centre = areaCentre(area);
            offset[0] = step.at.front() - centre[0];
            offset[2] = step.at.back() - centre[2];
            if (step.at.size() == 3)
                offset[1] = step.at[1];
        }
        g_centre = areaCentre(area);
        g_point = 0;
        g_move = step.kind == "boss" ? Move::Boss : step.at.empty() ? Move::Hop : step.at.size() == 2 ? Move::Drop : Move::Stay;
        put(ram, kReloadPosition, offset);
        put(ram, kReloadRotation, rotation);
        put(ram, kReloadArea, area);
        put(ram, kReloadStage, get<uint32_t>(ram, kCurrentStage));
        std::fprintf(stderr, "[tour] step %zu %s %d area %d offset %.1f %.1f %.1f\n", g_next, step.kind.c_str(), step.number, area,
                     offset[0], offset[1], offset[2]);
    }

    void tick(uint8_t *ram, const R5900Context &ctx, PS2Runtime *runtime)
    {
        const uint64_t now = runtime->eeScheduler().currentVSyncTick();
        const bool playing = now > kIntroSkipped && !get<uint32_t>(ram, kAttract) && !get<uint32_t>(ram, kGameFlowEvent) && get<uint32_t>(ram, kCanDie) == 1u;
        const bool loading = get<int32_t>(ram, kReloadStage) != -1;
        if (!playing || loading)
        {
            g_since = now;
            return;
        }
        const uint32_t player = get<uint32_t>(ram, kPlayer);
        if (!player)
            return;
        const auto at = get<std::array<float, 3>>(ram, player + 0xA0u);
        if (now >= g_logged + 120)
        {
            g_logged = now;
            std::fprintf(stderr, "[tour] vblank %llu step %zu at %.1f %.1f %.1f\n", static_cast<unsigned long long>(now), g_next, at[0], at[1], at[2]);
        }
        // A boss step first stays at the entrance, where the introduction starts.
        if (g_move != Move::Stay && now >= std::max(g_hopped, g_since) + (g_move == Move::Boss && now < g_since + 2 * kHop ? 2 * kHop : kHop / 2))
        {
            g_hopped = now;
            float height = 0.f;
            if (g_move == Move::Drop)
            {
                if (ground(ram, ctx, runtime, at[0], at[2], height))
                {
                    place(ram, ctx, runtime, player, at[0], height + 1.f, at[2]);
                    g_move = Move::Stay;
                }
            }
            else if (g_move == Move::Hop)
                hop(ram, ctx, runtime, player);
            else if (!approachBoss(ram, ctx, runtime, player, at) && g_point++ == 1)
            {
                std::fputs("[tour] starting the colossus\n", stderr);
                call(ram, ctx, runtime, kStartBossDemo, {});
            }
            g_hopped += kHop / 2;
        }
        if (g_next < g_steps.size() && now >= g_since + (g_next ? g_dwell : kSettle))
        {
            go(ram, ctx, runtime, g_steps[g_next]);
            ++g_next;
            g_since = now;
        }
        else if (g_next == g_steps.size() && now >= g_since + g_dwell)
        {
            std::fputs("[tour] done\n", stderr);
            std::fflush(stderr);
            std::_Exit(g_failed ? 1 : 0);
        }
    }

    void updateCameraHook(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        static bool busy = false;
        if (!busy)
        {
            busy = true;
            const R5900Context saved = *ctx;
            tick(ram, saved, runtime);
            *ctx = saved;
            busy = false;
        }
        g_updateCamera(ram, ctx, runtime);
    }

    void install(PS2Runtime &runtime)
    {
        const char *tour = std::getenv("SOTC_QA_TOUR");
        if (!tour || g_updateCamera || std::getenv("PS2X_MODULE_CAPTURE") || !runtime.hasFunction(kUpdateCamera))
            return;
        if (const char *dwell = std::getenv("SOTC_QA_DWELL"))
            g_dwell = std::strtoull(dwell, nullptr, 10);
        std::stringstream all(tour);
        for (std::string text; std::getline(all, text, ';');)
        {
            std::stringstream fields(text);
            Step step;
            fields >> step.kind >> step.number;
            const bool valid = !fields.fail();
            for (float value; fields >> value;)
                step.at.push_back(value);
            const bool area = step.kind == "area";
            const size_t numbers = step.at.size();
            if (!valid || !fields.eof() || (!area && step.kind != "boss" && step.kind != "win" && step.kind != "fight" && step.kind != "item" && step.kind != "event") || step.number < (area ? 0 : 1) ||
                step.number > (area ? 99 : step.kind == "event" ? 8 : 16) || (area ? numbers == 1 || numbers > 3 : numbers != 0))
            {
                std::fprintf(stderr, "[tour] bad step: %s\n", text.c_str());
                g_failed = true;
                continue;
            }
            g_steps.push_back(step);
        }
        g_updateCamera = runtime.lookupFunction(kUpdateCamera);
        runtime.registerFunction(kUpdateCamera, updateCameraHook);
        std::fprintf(stderr, "[tour] %zu steps\n", g_steps.size());
    }
}

PS2_REGISTER_GAME_OVERRIDE("Texture tour (test tool)", "SCUS_974.72", 0u, 0u, install)
