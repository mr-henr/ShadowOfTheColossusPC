#include "texture_packs.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <mutex>
#include <string_view>
#include <utility>

namespace texture_packs
{
    namespace
    {
        namespace fs = std::filesystem;
        constexpr uint32_t maxId = (1u << 24) - 1;

        std::string environment(const char *name)
        {
#ifdef _WIN32
            const std::string_view key(name);
            const auto *value = _wgetenv(std::wstring(key.begin(), key.end()).c_str());
            if (!value)
                return {};
            const auto bytes = fs::path(value).u8string();
            return {bytes.begin(), bytes.end()};
#else
            const auto *value = std::getenv(name);
            return value ? value : "";
#endif
        }

        // Reject invalid UTF-8 before converting paths on the game thread.
        bool validLine(std::string_view text)
        {
            while (!text.empty())
            {
                const auto first = uint8_t(text.front());
                text.remove_prefix(1);
                if (first < 0x80)
                {
                    if (first < 32 && first != '\t')
                        return false;
                    continue;
                }
                const unsigned count = first < 0xe0 ? 1 : first < 0xf0 ? 2 : 3;
                if (first < 0xc2 || first > 0xf4 || text.size() < count)
                    return false;
                const auto second = uint8_t(text.front());
                if ((first == 0xe0 && second < 0xa0) || (first == 0xed && second >= 0xa0) ||
                    (first == 0xf0 && second < 0x90) || (first == 0xf4 && second >= 0x90))
                    return false;
                for (unsigned i = 0; i < count; ++i)
                    if ((uint8_t(text[i]) & 0xc0) != 0x80)
                        return false;
                text.remove_prefix(count);
            }
            return true;
        }

        bool parse(std::string_view line, Pack &pack)
        {
            if (line.ends_with('\r'))
                line.remove_suffix(1);
            if (!validLine(line))
                return false;
            std::array<std::string_view, 4> fields;
            for (auto &field : fields)
            {
                const auto end = line.find('\t');
                if (end == line.npos)
                    return false;
                field = line.substr(0, end);
                line.remove_prefix(end + 1);
            }
            const auto id = fields[0];
            const auto end = id.data() + id.size();
            const auto parsed = std::from_chars(id.data(), end, pack.id);
            if (parsed.ec != std::errc{} || parsed.ptr != end || !pack.id || pack.id > maxId ||
                fields[1].empty() || fields[2].empty() || (!line.empty() && line != "gs" && line != "gs+names"))
                return false;
            pack.name = fields[1];
            pack.folder = fields[2];
            pack.map = fields[3];
            pack.gsAlpha = !line.empty();
            pack.namesToo = line == "gs+names";
            return true;
        }

        struct Catalog
        {
            const std::string list = environment("SOTC_TEXTURE_PACKS");
            const std::string folder = environment("SOTC_TEXTURE_MOD_DIR");
            const bool single = list.empty() && !folder.empty();
            std::vector<Pack> entries;

            Catalog()
            {
                if (single)
                    entries.push_back({1, folder, folder, environment("SOTC_TEXTURE_MOD_MAP"),
                                       environment("SOTC_TEXTURE_MOD_ALPHA") == "gs"});
                if (list.empty())
                    return;
                std::ifstream input(fs::path(std::u8string(list.begin(), list.end())), std::ios::binary);
                std::string line;
                std::getline(input, line);
                while (std::getline(input, line))
                {
                    Pack pack;
                    if (parse(line, pack) && std::none_of(entries.begin(), entries.end(),
                            [&](const Pack &other) { return other.id == pack.id; }))
                        entries.push_back(std::move(pack));
                }
            }
        };

        const Catalog &catalog()
        {
            static const Catalog value;
            return value;
        }

        std::mutex mutex;
        Requests requests;
        Status report;

        Settings &choices()
        {
            static Settings value = [] {
                Settings initial;
                if (catalog().single)
                    initial.pack = 1;
                return initial;
            }();
            return value;
        }
    }

    const std::vector<Pack> &packs() { return catalog().entries; }
    bool supported() { return !catalog().list.empty() || catalog().single; }
    bool cacheAvailable()
    {
        static const bool available = !environment("SOTC_TEXTURE_CACHE_DIR").empty();
        return available;
    }

    Settings settings()
    {
        std::lock_guard lock(mutex);
        return choices();
    }

    void setSettings(const Settings &value)
    {
        std::lock_guard lock(mutex);
        auto &s = choices();
        s = value;
        s.pack = catalog().single ? 1u : std::min(s.pack, maxId);
        s.quality = std::clamp(s.quality, 0, QualityCount - 1);
        s.memoryMb = std::max(0, s.memoryMb);
        s.cacheGb = std::max(0, s.cacheGb);
    }

    bool restore(const char *key, float value)
    {
        std::lock_guard lock(mutex);
        auto &s = choices();
        const std::string_view name(key);
        const int number = std::isnan(value) ? 0 : int(std::clamp<double>(value, 0, std::numeric_limits<int>::max()));
        if (name == "custom_textures") s.enabled = catalog().single || number != 0;
        else if (name == "texture_pack") s.pack = catalog().single ? 1u : std::min(uint32_t(number), maxId);
        else if (name == "texture_quality") s.quality = std::min(number, QualityCount - 1);
        else if (name == "texture_memory") s.memoryMb = number;
        else if (name == "texture_background") s.background = number != 0;
        else if (name == "texture_preload") s.preload = number != 0;
        else if (name == "texture_cache") s.cacheGb = number;
        else return false;
        return true;
    }

    std::string saved()
    {
        const auto s = settings();
        return "custom_textures=" + std::to_string(s.enabled) +
               "\ntexture_pack=" + std::to_string(s.pack) +
               "\ntexture_quality=" + std::to_string(s.quality) +
               "\ntexture_memory=" + std::to_string(s.memoryMb) +
               "\ntexture_background=" + std::to_string(s.background) +
               "\ntexture_preload=" + std::to_string(s.preload) +
               "\ntexture_cache=" + std::to_string(s.cacheGb) + "\n";
    }

    void requestReload() { std::lock_guard lock(mutex); requests.reload = true; }
    void requestClearCache() { std::lock_guard lock(mutex); requests.clearCache = true; }

    Requests takeRequests()
    {
        std::lock_guard lock(mutex);
        const auto result = requests;
        requests = {};
        return result;
    }

    Status status() { std::lock_guard lock(mutex); return report; }
    void publish(const Status &value) { std::lock_guard lock(mutex); report = value; }
}
