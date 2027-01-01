#pragma once

#include "sotc_texture_mods.h"

#define XXH_INLINE_ALL
#include "../../PS2Recomp/ps2xRuntime/third_party/xxhash/xxhash.h"
#undef XXH_INLINE_ALL

namespace sotc_texture_mods::cache
{
    constexpr uint32_t Version = 1;
    constexpr uint64_t GB = 1024ull * 1024 * 1024;
    using Key = std::array<uint64_t, 2>;

    inline std::optional<Key> makeKey(const fs::path &folder, const std::vector<Entry> &entries,
                                      const Texture &original, const Options &options, unsigned formats)
    {
        try
        {
            XXH3_state_t state;
            XXH3_INITSTATE(&state);
            XXH3_128bits_reset(&state);
            const auto add = [&](uint64_t value) { XXH3_128bits_update(&state, &value, sizeof(value)); };
            add(Version);
            add(original.width);
            add(original.height);
            add(options.maxDimension);
            add(options.mipmaps);
            add(formats);
            add(entries.size());
            // Two packs may hold files of the same name, size and date.
            const auto root = fs::canonical(folder);
            const auto rootName = root.generic_u8string();
            XXH3_128bits_update(&state, rootName.data(), rootName.size());
            for (const auto &entry : entries)
            {
                add(entry.x);
                add(entry.y);
                add(entry.width);
                add(entry.height);
                add(entry.gsAlpha);
                for (const auto *source : {&entry.path, &entry.fallback})
                {
                    if (source->empty())
                    {
                        add(0);
                        continue;
                    }
                    const auto path = fs::canonical(*source).lexically_relative(root).generic_u8string();
                    if (path.empty())
                        return {};
                    add(path.size());
                    XXH3_128bits_update(&state, path.data(), path.size());
                    add(fs::file_size(*source));
                    add(fs::last_write_time(*source).time_since_epoch().count());
                }
            }
            if (!original.pixels.empty())
                XXH3_128bits_update(&state, original.pixels.data(), original.pixels.size());
            const auto hash = XXH3_128bits_digest(&state);
            return Key{hash.low64, hash.high64};
        }
        catch (...) { return {}; }
    }

    struct Header
    {
        uint32_t magic = 0x43544f53, version = Version;
        Key key{};
        uint64_t bytes = 0, checksum = 0;
        uint32_t width = 0, height = 0, levels = 0, format = 0;
        uint8_t baseMin = 0, baseMax = 0, minimum = 0, maximum = 0;
        uint32_t dropped = 0;
    };

    inline bool valid(const Header &h, const Key &key, uint64_t size)
    {
        if (h.magic != Header{}.magic || h.version != Version || h.key != key ||
            !h.width || !h.height || h.width > MaxDimension || h.height > MaxDimension ||
            h.format > unsigned(TextureFormat::Bc7) || !h.levels ||
            h.levels > uint32_t(std::bit_width(std::max(h.width, h.height))) ||
            h.minimum > h.baseMin || h.baseMin > h.baseMax || h.baseMax > h.maximum ||
            h.dropped >= 32)
            return false;
        uint64_t bytes = 0;
        for (uint32_t i = 0; i < h.levels; ++i)
            bytes += textureLevelBytes(TextureFormat(h.format), std::max(1u, h.width >> i), std::max(1u, h.height >> i));
        return bytes == h.bytes && size == sizeof(Header) + bytes;
    }

    // Owned by the loading thread. Keep the directory scan across pack switches.
    class Cache
    {
        struct File
        {
            uint64_t bytes;
            fs::file_time_type time;
        };
        fs::path folder;
        std::unordered_map<fs::path, File> files;
        uint64_t total = 0, limit = 0;
        bool scanned = false;

        fs::path path(const Key &key) const
        {
            char name[48];
            std::snprintf(name, sizeof(name), "%016llx%016llx.sotctex",
                          static_cast<unsigned long long>(key[0]), static_cast<unsigned long long>(key[1]));
            return folder / name;
        }

        // Only names made by path().
        static bool ownName(const fs::path &name)
        {
            const auto stem = name.stem().native();
            return name.extension() == ".sotctex" && stem.size() == 32 && std::all_of(stem.begin(), stem.end(), [](auto c) {
                return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
            });
        }

        void erase(const fs::path &file)
        {
            std::error_code ec;
            const auto status = fs::symlink_status(file, ec);
            if (!fs::exists(status) || (fs::is_regular_file(status) && fs::remove(file, ec)))
                if (auto it = files.find(file); it != files.end())
                {
                    total -= it->second.bytes;
                    files.erase(it);
                }
        }

        void scan(bool clear)
        {
            scanned = false;
            files.clear();
            total = 0;
            for (const auto &item : fs::directory_iterator(folder))
            {
                const auto &file = item.path();
                const bool temp = file.extension() == ".tmp";
                if (!ownName(temp ? file.stem() : file.filename()) || !fs::is_regular_file(item.symlink_status()))
                    continue;
                std::error_code ec;
                if ((clear || temp) && fs::remove(file, ec))
                    continue;
                const auto bytes = item.file_size();
                files.emplace(file, File{bytes, item.last_write_time()});
                total += bytes;
            }
            scanned = true;
        }

        void trim()
        {
            if (!limit || total <= limit)
                return;
            std::vector<std::pair<fs::file_time_type, fs::path>> oldest;
            for (const auto &[file, info] : files)
                oldest.emplace_back(info.time, file);
            std::sort(oldest.begin(), oldest.end());
            for (const auto &item : oldest)
            {
                if (total <= limit - limit / 8)
                    break;
                erase(item.second);
            }
        }

    public:
        explicit Cache(const fs::path &dir)
        {
            std::error_code ec;
            if (!dir.empty())
                folder = fs::absolute(dir, ec).lexically_normal();
            if (ec)
                folder.clear();
        }

        uint64_t bytes() const { return total; }
        bool enabled() const { return limit != 0; }
        bool full() const { return total >= limit; }
        bool contains(const Key &key) const { return files.contains(path(key)); }

        void configure(uint64_t maximum, bool clear = false)
        {
            limit = 0;
            if (folder.empty() || (!maximum && !clear))
                return;
            try
            {
                if (maximum)
                    fs::create_directories(folder);
                if (!fs::is_directory(folder))
                    return;
                if (!scanned || clear)
                    scan(clear);
                limit = maximum;
                trim();
            }
            catch (...) { limit = 0; }
        }

        bool load(const Key &key, const Options &options, TextureImage &out)
        {
            if (!limit)
                return false;
            try
            {
                const auto file = path(key);
                auto it = files.find(file);
                if (it == files.end())
                    return false;
                const auto status = fs::symlink_status(file);
                if (!fs::is_regular_file(status))
                {
                    if (!fs::exists(status))
                        erase(file);
                    return false;
                }
                std::ifstream in(file, std::ios::binary);
                if (!in)
                    return false;
                Header h;
                TextureImage image;
                if (in.read(reinterpret_cast<char *>(&h), sizeof(h)) && valid(h, key, fs::file_size(file)) &&
                    (!options.maxDimension || std::max(h.width, h.height) <= options.maxDimension) &&
                    h.levels == (options.mipmaps ? uint32_t(std::bit_width(std::max(h.width, h.height))) : 1u) &&
                    (!h.format || (options.supports && options.supports(TextureFormat(h.format)))))
                {
                    if (h.bytes > options.room)
                        return false;
                    image.bytes.resize(size_t(h.bytes));
                    if (in.read(reinterpret_cast<char *>(image.bytes.data()), image.bytes.size()) &&
                        XXH3_64bits(image.bytes.data(), image.bytes.size()) == h.checksum)
                    {
                        image.width = h.width;
                        image.height = h.height;
                        image.levels = h.levels;
                        image.format = TextureFormat(h.format);
                        image.baseAlphaMin = h.baseMin;
                        image.baseAlphaMax = h.baseMax;
                        image.alphaMin = h.minimum;
                        image.alphaMax = h.maximum;
                        if (options.dropped)
                            *options.dropped = h.dropped;
                        out = std::move(image);
                        std::error_code ec;
                        it->second.time = fs::file_time_type::clock::now();
                        fs::last_write_time(file, it->second.time, ec);
                        return true;
                    }
                }
                in.close();
                erase(file);
            }
            catch (...) {}
            return false;
        }

        // False stops preloading before it would displace an existing file.
        bool store(const Key &key, const TextureImage &image, const Options &options, bool preload)
        {
            if (!limit || (options.crowded && *options.crowded) || (options.copied && *options.copied))
                return true;
            const uint64_t size = sizeof(Header) + image.bytes.size();
            if (size > limit || (preload && size > limit - std::min(limit, total)))
                return false;
            try
            {
                if (fs::space(folder).available < GB)
                    return false;
                const auto file = path(key);
                if (fs::is_symlink(fs::symlink_status(file)))
                    return false;
                auto temp = file;
                temp += ".tmp";
                Header h;
                h.key = key;
                h.bytes = image.bytes.size();
                h.checksum = XXH3_64bits(image.bytes.data(), image.bytes.size());
                h.width = image.width;
                h.height = image.height;
                h.levels = image.levels;
                h.format = unsigned(image.format);
                h.baseMin = image.baseAlphaMin;
                h.baseMax = image.baseAlphaMax;
                h.minimum = image.alphaMin;
                h.maximum = image.alphaMax;
                h.dropped = options.dropped ? *options.dropped : 0;
#ifdef _WIN32
                FILE *out = _wfopen(temp.c_str(), L"wbx");
#else
                FILE *out = std::fopen(temp.c_str(), "wbx");
#endif
                if (!out)
                    return false;
                const bool written = std::fwrite(&h, sizeof(h), 1, out) == 1 &&
                                     std::fwrite(image.bytes.data(), 1, image.bytes.size(), out) == image.bytes.size();
                const bool closed = std::fclose(out) == 0;
                std::error_code ec;
                if (written && closed)
                    fs::rename(temp, file, ec);
                if (!written || !closed || ec)
                {
                    fs::remove(temp, ec);
                    return false;
                }
                auto &info = files[file];
                total -= info.bytes;
                info = {size, fs::file_time_type::clock::now()};
                total += size;
                if (!preload)
                    trim();
                return true;
            }
            catch (...) { return false; }
        }
    };
}
