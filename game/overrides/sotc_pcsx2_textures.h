#pragma once

#include "runtime/gs/ps2_gs_psmct32.h"
#include "runtime/gs/ps2_gs_psmt4.h"
#include "runtime/gs/ps2_gs_psmt8.h"

#define XXH_INLINE_ALL
#include "../../PS2Recomp/ps2xRuntime/third_party/xxhash/xxhash.h"
#undef XXH_INLINE_ALL

#include <algorithm>
#include <bit>
#include <charconv>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace sotc_pcsx2_textures
{
    namespace fs = std::filesystem;

    struct Key
    {
        uint64_t texels, palette;
        uint32_t bits;
        bool operator==(const Key &) const = default;
    };

    struct KeyHash
    {
        size_t operator()(const Key &key) const noexcept
        {
            return static_cast<size_t>(key.texels ^ std::rotl(key.palette, 23) ^ key.bits);
        }
    };

    inline bool extension(std::string_view name, std::string_view suffix)
    {
        if (name.size() < suffix.size())
            return false;
        return std::equal(suffix.begin(), suffix.end(), name.end() - suffix.size(), [](char lower, char c) {
            return lower == c || (c >= 'A' && c <= 'Z' && c + ('a' - 'A') == lower);
        });
    }

    inline std::optional<Key> parseName(std::string_view name)
    {
        if (!extension(name, ".png") && !extension(name, ".dds"))
            return std::nullopt;
        name.remove_suffix(4);
        const auto hex = [](std::string_view field, auto &value) {
            if (field.empty() || field.size() > 16)
                return false;
            const auto end = field.data() + field.size();
            const auto parsed = std::from_chars(field.data(), end, value, 16);
            return parsed.ec == std::errc{} && parsed.ptr == end;
        };
        Key key{};
        const auto first = name.find('-'), last = name.rfind('-');
        if (last == name.npos || name.size() - last != 9 || !hex(name.substr(0, first), key.texels) ||
            !hex(name.substr(last + 1), key.bits))
            return std::nullopt;
        key.bits &= ~(1u << 14);
        const uint32_t psm = key.bits & 63u;
        if (psm == 0x13 || psm == 0x14)
        {
            if (first == last || !hex(name.substr(first + 1, last - first - 1), key.palette))
                return std::nullopt;
        }
        else if (psm != 0 || first != last)
            return std::nullopt;
        return key;
    }

    inline std::string formatName(Key key)
    {
        char name[43];
        const auto texels = static_cast<unsigned long long>(key.texels);
        if (key.bits & 63u)
            std::snprintf(name, sizeof(name), "%llx-%llx-%08x", texels, static_cast<unsigned long long>(key.palette), key.bits);
        else
            std::snprintf(name, sizeof(name), "%llx-%08x", texels, key.bits);
        return name;
    }

    struct Index
    {
        std::unordered_map<Key, fs::path, KeyHash> files;
        size_t duplicates = 0, ignored = 0;
    };

    inline Index buildIndex(const fs::path &folder) noexcept
    {
        Index index;
        try
        {
            std::error_code ec;
            const auto root = fs::canonical(folder, ec);
            if (ec)
                return index;
            std::vector<fs::path> paths;
            fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec), end;
            for (; it != end; it.increment(ec))
            {
                const auto status = it->symlink_status(ec);
                if (ec || fs::is_symlink(status))
                    it.disable_recursion_pending();
                else if (fs::is_directory(status))
                {
                    // Windows junctions can appear as ordinary directories.
                    if (fs::canonical(it->path(), ec) != it->path() || ec)
                        it.disable_recursion_pending();
                }
                else if (fs::is_regular_file(status))
                    paths.push_back(it->path().lexically_relative(root));
            }
            std::sort(paths.begin(), paths.end());
            for (const auto &path : paths)
            {
                const auto utf8 = path.filename().u8string();
                const std::string_view name(reinterpret_cast<const char *>(utf8.data()), utf8.size());
                if (const auto key = parseName(name))
                {
                    if (!index.files.emplace(*key, path).second)
                        ++index.duplicates;
                }
                else if (extension(name, ".png") || extension(name, ".dds"))
                    ++index.ignored;
            }
        }
        catch (const std::exception &)
        {
            // A partial pack is still usable.
        }
        return index;
    }

    inline Key makeKey(uint32_t psm, uint32_t width, uint32_t height, const uint8_t *texels, const uint32_t *palette)
    {
        const uint32_t bw = psm == 0 ? 8 : (psm == 0x13 ? 16 : 32), bh = psm == 0 ? 8 : 16;
        const uint32_t bits = psm | (std::countr_zero(width) << 6) | (std::countr_zero(height) << 10);
        const uint64_t clut = psm == 0 ? 0 : XXH3_64bits(palette, psm == 0x13 ? 1024 : 64);
        if (width < bw || height < bh)
            return {XXH3_64bits(texels, size_t(width) * height * (psm == 0 ? 4 : 1)), clut, bits};

        XXH3_state_t state;
        XXH3_INITSTATE(&state);
        XXH3_64bits_reset(&state);
        for (uint32_t by = 0; by < height; by += bh)
            for (uint32_t bx = 0; bx < width; bx += bw)
            {
                uint8_t block[256]{};
                for (uint32_t y = 0; y < bh; ++y)
                    for (uint32_t x = 0; x < bw; ++x)
                    {
                        const size_t i = size_t(by + y) * width + bx + x;
                        if (psm == 0)
                            std::memcpy(block + GSPSMCT32::addrPSMCT32(0, 1, x, y), texels + 4 * i, 4);
                        else if (psm == 0x13)
                            block[GSPSMT8::addrPSMT8(0, 2, x, y)] = texels[i];
                        else
                        {
                            const uint32_t n = GSPSMT4::addrPSMT4(0, 2, x, y);
                            block[n / 2] |= static_cast<uint8_t>((texels[i] & 15u) << (4 * (n & 1u)));
                        }
                    }
                XXH3_64bits_update(&state, block, sizeof(block));
            }
        return {XXH3_64bits_digest(&state), clut, bits};
    }
}
