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
#include <fstream>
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

    struct Rect
    {
        uint32_t x, y, width, height;
        bool operator==(const Rect &) const = default;
    };

    inline Rect fullSize(uint32_t bits)
    {
        return {0, 0, 1u << ((bits >> 6) & 15), 1u << ((bits >> 10) & 15)};
    }

    struct Entry
    {
        Key key{};
        uint64_t region = 0;
        Rect rect{};
        bool malformed = false;
    };

    inline std::optional<Entry> parseEntry(std::string_view name)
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
        Entry entry;
        auto &key = entry.key;
        const auto last = name.rfind('-');
        if (last == name.npos || !hex(name.substr(last + 1), key.bits))
            return std::nullopt;
        const auto digits = name.size() - last - 1;
        name = name.substr(0, last);
        key.bits &= ~(1u << 14);
        const uint32_t psm = key.bits & 63u;
        const bool indexed = psm == 0x13 || psm == 0x14;
        if (digits == 4 && indexed && name.ends_with("-0000"))
        {
            entry.malformed = true;
            name.remove_suffix(5);
            if (((key.bits >> 10) & 15) > 10)
                key.bits &= ~(1u << 13);
        }
        else if (digits != 8)
            return std::nullopt;

        // The port's textures never use TEXA, the bits above TCC.
        const auto full = fullSize(key.bits);
        if (key.bits >> 15 || full.width > 1024 || full.height > 1024)
            return std::nullopt;
        const auto r = name.rfind("-r");
        if (r != name.npos)
        {
            if (entry.malformed || !hex(name.substr(r + 2), entry.region))
                return std::nullopt;
            name = name.substr(0, r);
            uint32_t x = entry.region & 0xffff, right = (entry.region >> 16) & 0xffff;
            uint32_t y = (entry.region >> 32) & 0xffff, bottom = static_cast<uint32_t>(entry.region >> 48);
            if (!right)
            {
                // A Y-only clamp starting at zero uses GS block hashing.
                if (x || !y || !bottom)
                    return std::nullopt;
                right = full.width;
            }
            if (!bottom)
            {
                if (y)
                    return std::nullopt;
                bottom = full.height;
            }
            if (x >= right || y >= bottom || right > full.width || bottom > full.height)
                return std::nullopt;
            entry.rect = {x, y, right - x, bottom - y};
            if (entry.rect == full)
                return std::nullopt;
        }
        const auto first = name.find('-');
        if (!hex(name.substr(0, first), key.texels))
            return std::nullopt;
        if (indexed)
        {
            if (first == name.npos || !hex(name.substr(first + 1), key.palette))
                return std::nullopt;
        }
        else if (psm != 0 || first != name.npos)
            return std::nullopt;
        return entry;
    }

    inline std::optional<Key> parseName(std::string_view name)
    {
        if (const auto entry = parseEntry(name); entry && !entry->region)
            return entry->key;
        return std::nullopt;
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

    struct PackRow
    {
        fs::path file;
        std::optional<Entry> entry;
        size_t kept;
    };

    struct Index
    {
        std::unordered_map<Key, fs::path, KeyHash> files;
        std::unordered_map<Key, std::vector<size_t>, KeyHash> groups;
        std::vector<PackRow> rows;
        size_t duplicates = 0, ignored = 0, malformed = 0, regions = 0;
    };

    struct Match
    {
        fs::path file;
        uint32_t x, y, width, height;
    };

    inline std::vector<Match> find(const Index &index, const Key &key, const uint8_t *texels)
    {
        const auto full = fullSize(key.bits);
        if (const auto it = index.files.find(key); it != index.files.end())
            return {{it->second, 0, 0, full.width, full.height}};
        const auto group = index.groups.find({0, key.palette, key.bits});
        if (group == index.groups.end() || !texels)
            return {};

        const size_t bytes = (key.bits & 63) ? 1 : 4;
        std::vector<Match> matches;
        std::vector<std::pair<Rect, uint64_t>> hashes;
        for (size_t i : group->second)
        {
            const auto &row = index.rows[i];
            const auto &entry = *row.entry;
            const auto &r = entry.rect;
            const auto cached = std::find_if(hashes.begin(), hashes.end(), [&](const auto &item) {
                return item.first == r;
            });
            uint64_t hash;
            if (cached != hashes.end())
                hash = cached->second;
            else
            {
                XXH3_state_t state;
                XXH3_INITSTATE(&state);
                XXH3_64bits_reset(&state);
                for (uint32_t y = r.y; y < r.y + r.height; ++y)
                    XXH3_64bits_update(&state, texels + bytes * (y * full.width + r.x), bytes * r.width);
                hash = XXH3_64bits_digest(&state);
                hashes.emplace_back(r, hash);
            }
            if (hash == entry.key.texels)
                matches.push_back({row.file, r.x, r.y, r.width, r.height});
        }
        // A region may end with the first row or column of the next one, read by
        // the bilinear filter: sorted, the owner is pasted last. Any larger
        // overlap is ambiguous and keeps the original texels.
        std::sort(matches.begin(), matches.end(), [](const Match &a, const Match &b) {
            return std::pair(a.y, a.x) < std::pair(b.y, b.x);
        });
        std::vector<Match> clear;
        for (const auto &m : matches)
            if (std::none_of(matches.begin(), matches.end(), [&](const Match &o) {
                    return &o != &m && std::min(m.x + m.width, o.x + o.width) > std::max(m.x, o.x) + 1 &&
                           std::min(m.y + m.height, o.y + o.height) > std::max(m.y, o.y) + 1;
                }))
                clear.push_back(m);
        return clear;
    }

    inline bool writePackReport(const Index &index, const fs::path &path)
    {
        std::ofstream out(path);
        const auto writePath = [&](const fs::path &file) {
            const auto name = file.generic_u8string();
            const bool quote = name.find_first_of(u8",\"\r\n") != name.npos;
            if (quote)
                out.put('"');
            for (char8_t c : name)
            {
                if (c == '"')
                    out.put('"');
                out.put(static_cast<char>(c));
            }
            if (quote)
                out.put('"');
        };
        out << "file,kind,name,status,kept\n";
        for (size_t i = 0; i < index.rows.size(); ++i)
        {
            const auto &row = index.rows[i];
            writePath(row.file);
            if (!row.entry)
            {
                out << ",,,ignored,\n";
                continue;
            }
            const auto &entry = *row.entry;
            auto name = formatName(entry.key);
            if (entry.region)
            {
                char field[19];
                std::snprintf(field, sizeof(field), "-r%llx", static_cast<unsigned long long>(entry.region));
                name.insert(name.rfind('-'), field);
            }
            out << (entry.region ? ",region," : entry.malformed ? ",malformed," : ",standard,") << name;
            if (row.kept == i)
                out << ",indexed,";
            else
            {
                out << ",duplicate,";
                writePath(index.rows[row.kept].file);
            }
            out << '\n';
        }
        out.close();
        return out.good();
    }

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
                if (!extension(name, ".png") && !extension(name, ".dds"))
                    continue;
                const auto entry = parseEntry(name);
                const size_t i = index.rows.size();
                index.rows.push_back({path, entry, i});
                if (!entry)
                    ++index.ignored;
                else if (entry->region)
                {
                    ++index.regions;
                    const auto &key = entry->key;
                    auto &group = index.groups[{0, key.palette, key.bits}];
                    const auto same = std::find_if(group.begin(), group.end(), [&](size_t j) {
                        const auto &other = *index.rows[j].entry;
                        return other.rect == entry->rect && other.key.texels == key.texels;
                    });
                    if (same == group.end())
                        group.push_back(i);
                    else
                    {
                        index.rows[i].kept = *same;
                        ++index.duplicates;
                    }
                }
                else if (entry->malformed)
                    ++index.malformed;
            }

            std::unordered_map<Key, size_t, KeyHash> winners;
            for (bool malformed : {false, true})
                for (size_t i = 0; i < index.rows.size(); ++i)
                {
                    auto &row = index.rows[i];
                    if (!row.entry || row.entry->region || row.entry->malformed != malformed)
                        continue;
                    const auto &key = row.entry->key;
                    const auto [it, inserted] = winners.emplace(key, i);
                    if (inserted)
                        index.files.emplace(key, row.file);
                    else
                    {
                        row.kept = it->second;
                        ++index.duplicates;
                    }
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
