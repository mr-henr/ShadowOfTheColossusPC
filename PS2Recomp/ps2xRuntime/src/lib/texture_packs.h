#pragma once
// The texture pack choices of the player, between the settings menu and the
// game code that loads the packs. Any thread may call these functions.

#include <cstdint>
#include <string>
#include <vector>

namespace texture_packs
{
    struct Pack
    {
        uint32_t id = 0; // chosen by the launcher, below 2^24: the settings file keeps numbers as floats
        std::string name, folder, map; // UTF-8; `map` is empty for packs found by file name
        bool gsAlpha = false; // the map's images already use the GS alpha scale (0x80 is opaque)
        bool namesToo = false; // the map only covers some textures; the others are found by file name
    };

    // Largest side of a pack texture. Smaller images are never enlarged.
    enum Quality : int { Automatic, OriginalSize, Max512, Max1K, Max2K, Max4K, PackSize, QualityCount };

    struct Settings
    {
        bool enabled = true;
        uint32_t pack = 0; // Pack::id; the pack is kept while `enabled` is off
#if defined(__ANDROID__)
        int quality = PackSize;
#else
        int quality = Automatic;
#endif
        int memoryMb = 0;       // 0: a share of the computer's memory
        bool background = true; // off: the game waits for a pack texture instead of showing the original first
        bool preload = false;   // prepares the pack's files in the disk cache while nothing else is loading
        int cacheGb = 2;        // 0: no disk cache
        bool operator==(const Settings &) const = default;
    };

    // Written by the game, read by the menu.
    struct Status
    {
        bool active = false, indexing = false;
        uint64_t files = 0, usable = 0, duplicates = 0, ignored = 0; // in the pack
        uint64_t seen = 0, replaced = 0, unmatched = 0, failed = 0, reduced = 0, waiting = 0; // since the pack was loaded
        uint64_t cacheHits = 0, cacheMisses = 0, cacheBytes = 0;
        uint64_t prepared = 0, toPrepare = 0; // preloading
        uint64_t memoryBytes = 0, memoryLimit = 0; // all textures on the GPU
        uint32_t maxSize = 0; // the limit in force, 0: none
        float indexMs = 0, longestWaitMs = 0;
    };

    // SOTC_TEXTURE_PACKS names a UTF-8 list written by the launcher: a header line, then
    // id, name, folder, map and alpha ("gs" or empty) separated by tabs. Without it,
    // SOTC_TEXTURE_MOD_DIR, _MAP and _ALPHA describe a single pack, chosen from the start.
    const std::vector<Pack> &packs();
    bool supported(); // this edition can load packs, even when none was found
    bool cacheAvailable(); // SOTC_TEXTURE_CACHE_DIR is set

    Settings settings();
    void setSettings(const Settings &value);
    // The settings file: true when the key is one of these. Values out of range are clamped.
    bool restore(const char *key, float value);
    std::string saved(); // "key=value\n" lines for the settings file

    void requestReload();     // read the pack's folder again
    void requestClearCache(); // delete the disk cache's files
    // The requests made since the last call.
    struct Requests { bool reload = false, clearCache = false; };
    Requests takeRequests();

    Status status();
    void publish(const Status &value);
}
