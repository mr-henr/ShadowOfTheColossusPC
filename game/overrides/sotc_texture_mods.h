#pragma once

#include "raylib.h"
#include "sotc_texture_dds.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <memory>
#include <mutex>
#include <new>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace sotc_texture_mods
{
    namespace fs = std::filesystem;
    constexpr uint32_t MaxDimension = 4096;
    constexpr uintmax_t MaxImageBytes = 64u * 1024u * 1024u;
    inline constexpr uint64_t DumpBudget = 512u * 1024u * 1024u;

    struct Texture
    {
        uint32_t width{}, height{}, levels{};
        std::vector<uint8_t> pixels;
    };

    inline fs::path directory(const char *name)
    {
#ifdef _WIN32
        const std::string_view key(name);
        const wchar_t *value = _wgetenv(std::wstring(key.begin(), key.end()).c_str());
        return value ? fs::path(value) : fs::path{};
#else
        const char *value = std::getenv(name);
        if (!value || !*value)
            return {};
        const std::string_view utf8(value);
        return fs::path(std::u8string(utf8.begin(), utf8.end()));
#endif
    }

    inline const fs::path &replacements()
    {
        static const fs::path path = directory("SOTC_TEXTURE_MOD_DIR");
        return path;
    }

    inline const fs::path &dumps()
    {
        static const fs::path path = directory("SOTC_TEXTURE_EXPORT_DIR");
        return path;
    }

    inline fs::path texturePath(const fs::path &folder, uint64_t key, const char *extension = "png")
    {
        char filename[21];
        std::snprintf(filename, sizeof(filename), "%016llx.%s", static_cast<unsigned long long>(key), extension);
        return folder / filename;
    }

    inline uint32_t pngUint32(const uint8_t *p)
    {
        return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | uint32_t(p[3]);
    }

    inline bool pngSize(const uint8_t *header, uint32_t &width, uint32_t &height)
    {
        constexpr uint8_t prefix[] = {137, 80, 78, 71, 13, 10, 26, 10, 0, 0, 0, 13, 'I', 'H', 'D', 'R'};
        if (!std::equal(std::begin(prefix), std::end(prefix), header))
            return false;
        width = pngUint32(header + 16);
        height = pngUint32(header + 20);
        return width && height && width <= MaxDimension && height <= MaxDimension;
    }

    inline uint32_t pngCrc(const uint8_t *data, size_t size)
    {
        static constexpr auto table = [] {
            std::array<uint32_t, 256> values{};
            for (uint32_t i = 0; i < values.size(); ++i)
            {
                uint32_t crc = i;
                for (unsigned bit = 0; bit < 8; ++bit)
                    crc = (crc >> 1) ^ ((crc & 1u) ? 0xedb88320u : 0u);
                values[i] = crc;
            }
            return values;
        }();
        uint32_t crc = 0xffffffffu;
        for (size_t i = 0; i < size; ++i)
            crc = (crc >> 8) ^ table[(crc ^ data[i]) & 0xffu];
        return crc ^ 0xffffffffu;
    }

    // Raylib's PNG decoder does not verify chunk CRCs.
    inline bool validPngChunks(const std::vector<uint8_t> &encoded)
    {
        constexpr size_t signatureSize = 8;
        constexpr size_t chunkOverhead = 12;
        if (encoded.size() < signatureSize)
            return false;
        bool hasImageData = false;
        for (size_t offset = signatureSize; encoded.size() - offset >= chunkOverhead;)
        {
            const auto *chunk = encoded.data() + offset;
            const size_t length = pngUint32(chunk);
            if (length > encoded.size() - offset - chunkOverhead)
                return false;
            const auto *type = chunk + 4;
            const auto *storedCrc = type + 4 + length;
            if (pngCrc(type, 4 + length) != pngUint32(storedCrc))
                return false;
            const std::string_view name(reinterpret_cast<const char *>(type), 4);
            if (name == "IHDR" && offset != signatureSize)
                return false;
            offset += chunkOverhead + length;
            if (name == "IEND")
                return hasImageData && length == 0 && offset == encoded.size();
            hasImageData |= name == "IDAT";
        }
        return false;
    }

    inline void filterLevel(const uint8_t *source, uint32_t w, uint32_t h, uint8_t *target, uint32_t nextW, uint32_t nextH)
    {
        for (uint32_t y = 0; y < nextH; ++y)
            for (uint32_t x = 0; x < nextW; ++x)
            {
                uint32_t rgba[4] = {};
                uint32_t count = 0;
                for (uint32_t sy = y * h / nextH; sy < (y + 1u) * h / nextH; ++sy)
                    for (uint32_t sx = x * w / nextW; sx < (x + 1u) * w / nextW; ++sx)
                    {
                        const uint8_t *pixel = source + (size_t(sy) * w + sx) * 4u;
                        for (uint32_t channel = 0; channel < 3; ++channel)
                            rgba[channel] += uint32_t(pixel[channel]) * pixel[3];
                        rgba[3] += pixel[3];
                        ++count;
                    }
                for (uint32_t channel = 0; channel < 3; ++channel)
                    target[channel] = rgba[3] ? static_cast<uint8_t>((rgba[channel] + rgba[3] / 2u) / rgba[3]) : 0;
                target[3] = static_cast<uint8_t>((rgba[3] + count / 2u) / count);
                target += 4;
            }
    }

    inline void appendMips(Texture &texture)
    {
        uint32_t w = texture.width, h = texture.height;
        size_t offset = 0;
        for (uint32_t level = 1; level < texture.levels; ++level)
        {
            offset += size_t(w) * h * 4u;
            w = std::max(1u, w / 2u);
            h = std::max(1u, h / 2u);
        }
        size_t bytes = texture.pixels.size();
        for (uint32_t x = w, y = h; x > 1 || y > 1;)
        {
            x = std::max(1u, x / 2u);
            y = std::max(1u, y / 2u);
            bytes += size_t(x) * y * 4;
        }
        texture.pixels.reserve(bytes);
        while (w > 1 || h > 1)
        {
            const uint32_t nextW = std::max(1u, w / 2u), nextH = std::max(1u, h / 2u);
            const size_t next = texture.pixels.size();
            texture.pixels.resize(next + size_t(nextW) * nextH * 4u);
            const uint8_t *source = texture.pixels.data() + offset;
            uint8_t *target = texture.pixels.data() + next;
            filterLevel(source, w, h, target, nextW, nextH);
            offset = next;
            w = nextW;
            h = nextH;
            ++texture.levels;
        }
    }

    inline void normalizeAlpha(Texture &texture)
    {
        // Native shaders use the PS2 alpha range, with 0x80 fully opaque.
        for (size_t i = 3; i < texture.pixels.size(); i += 4u)
            texture.pixels[i] = static_cast<uint8_t>((uint32_t(texture.pixels[i]) + 1u) / 2u);
    }

    inline bool load(const fs::path &path, uint32_t originalWidth, uint32_t originalHeight,
                     bool mipmaps, Texture &result, bool gsAlpha = false)
    {
        try
        {
            std::error_code ec;
            if (!fs::is_regular_file(path, ec))
                return false;
            const auto bytes = fs::file_size(path, ec);
            if (ec || bytes < 33 || bytes > MaxImageBytes)
                return false;
            std::ifstream stream(path, std::ios::binary);
            uint8_t header[24];
            uint32_t width = 0, height = 0;
            if (!stream.read(reinterpret_cast<char *>(header), sizeof(header)) || !pngSize(header, width, height) ||
                uint64_t(width) * originalHeight != uint64_t(height) * originalWidth)
                return false;
            std::vector<unsigned char> encoded(static_cast<size_t>(bytes));
            std::copy(std::begin(header), std::end(header), encoded.begin());
            if (!stream.read(reinterpret_cast<char *>(encoded.data() + sizeof(header)), encoded.size() - sizeof(header)) ||
                !validPngChunks(encoded))
                return false;
            Image image = LoadImageFromMemory(".png", encoded.data(), static_cast<int>(encoded.size()));
            struct Unload
            {
                Image &image;
                ~Unload() { if (image.data) UnloadImage(image); }
            } release{image};
            if (!image.data || image.width != static_cast<int>(width) || image.height != static_cast<int>(height))
                return false;
            ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
            if (!image.data || image.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8)
                return false;
            const auto *pixels = static_cast<const uint8_t *>(image.data);
            Texture decoded{width, height, 1, {pixels, pixels + size_t(width) * height * 4u}};
            // Truecolor without an alpha channel still gets binary transparency from tRNS.
            if (!gsAlpha || encoded[25] == 2)
                normalizeAlpha(decoded);
            if (mipmaps)
                appendMips(decoded);
            result = std::move(decoded);
            return true;
        }
        catch (const std::bad_alloc &)
        {
            return false;
        }
    }

    inline bool openDds(const fs::path &path, uint32_t originalWidth, uint32_t originalHeight,
                        std::ifstream &stream, dds::Header &header)
    {
        std::error_code ec;
        if (!fs::is_regular_file(path, ec))
            return false;
        const auto bytes = fs::file_size(path, ec);
        if (ec || bytes < 128 || bytes > MaxImageBytes)
            return false;
        stream.open(path, std::ios::binary);
        if (!dds::readHeader(stream, bytes, MaxDimension, header) ||
            uint64_t(header.width) * originalHeight != uint64_t(header.height) * originalWidth)
            return false;
        return true;
    }

    inline void skipLevels(std::ifstream &stream, dds::Header &header, uint32_t count)
    {
        while (count--)
        {
            stream.seekg(dds::levelSize(header.width, header.height, header), std::ios::cur);
            header.width = std::max(1u, header.width / 2);
            header.height = std::max(1u, header.height / 2);
            --header.levels;
        }
    }

    inline bool decodeDds(std::ifstream &stream, const dds::Header &header, bool mipmaps, bool gsAlpha, Texture &result)
    {
        Texture decoded{header.width, header.height, mipmaps ? header.levels : 1u, {}};
        uint32_t width = decoded.width, height = decoded.height;
        size_t rgbaBytes = 0;
        for (uint32_t level = 0; level < decoded.levels; ++level)
            rgbaBytes += size_t(std::max(1u, width >> level)) * std::max(1u, height >> level) * 4u;
        decoded.pixels.reserve(rgbaBytes);
        std::vector<uint8_t> encoded;
        for (uint32_t level = 0; level < decoded.levels; ++level)
        {
            encoded.resize(dds::levelSize(width, height, header));
            if (!stream.read(reinterpret_cast<char *>(encoded.data()), encoded.size()))
                return false;
            const size_t offset = decoded.pixels.size();
            decoded.pixels.resize(offset + size_t(width) * height * 4u);
            if (!dds::decodeLevel(encoded.data(), header, width, height, decoded.pixels.data() + offset))
                return false;
            width = std::max(1u, width / 2u);
            height = std::max(1u, height / 2u);
        }
        if (!gsAlpha)
            normalizeAlpha(decoded);
        result = std::move(decoded);
        return true;
    }

    inline bool loadDds(const fs::path &path, uint32_t originalWidth, uint32_t originalHeight,
                        bool mipmaps, Texture &result, bool gsAlpha = false)
    {
        try
        {
            std::ifstream stream;
            dds::Header header{};
            if (!openDds(path, originalWidth, originalHeight, stream, header))
                return false;
            Texture decoded;
            if (!decodeDds(stream, header, mipmaps, gsAlpha, decoded))
                return false;
            if (mipmaps)
                appendMips(decoded);
            result = std::move(decoded);
            return true;
        }
        catch (const std::bad_alloc &)
        {
            return false;
        }
    }

    using native_renderer::TextureFormat;
    using native_renderer::TextureImage;

    struct Options
    {
        bool mipmaps = true;
        uint32_t maxDimension = 0;
        uint64_t room = UINT64_MAX;
        std::function<bool(TextureFormat)> supports{};
        uint32_t *dropped = nullptr;
        bool *crowded = nullptr; // set when `room` alone kept a size out
    };

    inline uint32_t half(uint32_t n) { return std::max(1u, n / 2); }

    inline bool fit(TextureImage &image, uint32_t originalWidth, uint32_t originalHeight,
                    const Options &options, uint32_t &skip)
    {
        uint64_t bytes = 0;
        const uint32_t levels = std::bit_width(std::max(image.width, image.height));
        for (uint32_t i = 0; i < levels; ++i)
            bytes += textureLevelBytes(image.format, std::max(1u, image.width >> i), std::max(1u, image.height >> i));
        for (skip = 0; skip < levels; ++skip)
        {
            if (skip && (image.width < originalWidth || image.height < originalHeight))
                return false;
            const auto base = textureLevelBytes(image.format, image.width, image.height);
            if (!options.maxDimension || std::max(image.width, image.height) <= options.maxDimension)
            {
                if ((options.mipmaps ? bytes : base) <= options.room)
                {
                    image.levels = options.mipmaps ? levels - skip : 1;
                    if (options.dropped)
                        *options.dropped = skip;
                    return true;
                }
                if (options.crowded)
                    *options.crowded = true;
            }
            bytes -= base;
            image.width = half(image.width);
            image.height = half(image.height);
        }
        return false;
    }

    inline void rgbaBounds(TextureImage &image)
    {
        image.alphaMin = 255;
        image.alphaMax = 0;
        for (size_t i = 3; i < image.bytes.size(); i += 4)
        {
            image.alphaMin = std::min(image.alphaMin, image.bytes[i]);
            image.alphaMax = std::max(image.alphaMax, image.bytes[i]);
            if (i + 1 == size_t(image.width) * image.height * 4)
            {
                image.baseAlphaMin = image.alphaMin;
                image.baseAlphaMax = image.alphaMax;
            }
        }
    }

    inline bool finishRgba(Texture &texture, uint32_t width, uint32_t height, const Options &options, TextureImage &out)
    {
        TextureImage image;
        image.width = texture.width;
        image.height = texture.height;
        uint32_t skip;
        if (!fit(image, width, height, options, skip))
            return false;
        size_t offset = 0;
        while (skip--)
        {
            const auto w = half(texture.width), h = half(texture.height);
            if (texture.levels > 1)
            {
                offset += size_t(texture.width) * texture.height * 4;
                --texture.levels;
            }
            else
            {
                auto *base = texture.pixels.data() + offset;
                filterLevel(base, texture.width, texture.height, base, w, h);
            }
            texture.width = w;
            texture.height = h;
        }
        const size_t size = texture.levels == 1 ? size_t(texture.width) * texture.height * 4 : texture.pixels.size() - offset;
        if (offset || size != texture.pixels.size())
            texture.pixels = std::vector<uint8_t>(texture.pixels.begin() + offset, texture.pixels.begin() + offset + size);
        if (options.mipmaps)
            appendMips(texture);
        image.bytes = std::move(texture.pixels);
        rgbaBounds(image);
        out = std::move(image);
        return true;
    }

    inline bool loadBlocks(std::ifstream &stream, dds::Header header, TextureImage &image, uint32_t skip)
    {
        const uint32_t storedSkip = std::min(skip, header.levels - 1);
        skipLevels(stream, header, storedSkip);
        skip -= storedSkip;
        auto w = header.width, h = header.height;
        std::vector<uint8_t> pixels;
        image.bytes.reserve(dds::encodedSize({image.width, image.height, image.levels, header.compression, false}));
        image.alphaMin = 255;
        image.alphaMax = 0;
        // If the first kept mip is missing, start from the last level in the file.
        if (skip)
        {
            std::vector<uint8_t> source(dds::levelSize(w, h, header));
            pixels.resize(size_t(w) * h * 4);
            if (!stream.read(reinterpret_cast<char *>(source.data()), source.size()) ||
                !dds::decodeLevel(source.data(), header, w, h, pixels.data(), &image) ||
                (image.format == TextureFormat::Bc1 && image.alphaMin == 0))
                return false;
            image.alphaMin = 255;
            image.alphaMax = 0;
            header.levels = 0;
            while (skip--)
            {
                filterLevel(pixels.data(), w, h, pixels.data(), half(w), half(h));
                w = half(w);
                h = half(h);
            }
        }
        for (uint32_t i = 0; i < image.levels; ++i)
        {
            const size_t size = dds::levelSize(w, h, header);
            const size_t offset = image.bytes.size();
            image.bytes.resize(offset + size);
            auto *block = image.bytes.data() + offset;
            uint8_t *decoded = nullptr;
            if (i < header.levels)
            {
                if (!stream.read(reinterpret_cast<char *>(block), size))
                    return false;
                if (i + 1 == header.levels && i + 1 < image.levels)
                {
                    pixels.resize(size_t(w) * h * 4);
                    decoded = pixels.data();
                }
            }
            else
                dds::encodeLevel(pixels.data(), header, w, h, block);

            if (!dds::decodeLevel(block, header, w, h, decoded, &image))
                return false;
            if (image.format == TextureFormat::Bc1 && image.alphaMin == 0 && header.levels < image.levels)
                return false;
            if (!i)
            {
                image.baseAlphaMin = image.alphaMin;
                image.baseAlphaMax = image.alphaMax;
            }
            if (!pixels.empty() && i + 1 < image.levels)
                filterLevel(pixels.data(), w, h, pixels.data(), half(w), half(h));
            w = half(w);
            h = half(h);
        }
        return true;
    }

    inline bool loadImage(const fs::path &path, uint32_t width, uint32_t height, bool gsAlpha,
                          const Options &options, TextureImage &out)
    {
        Texture texture;
        auto ext = path.extension().string();
        for (char &c : ext)
            if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        if (ext == ".dds")
        {
            std::ifstream stream;
            dds::Header header{};
            if (!openDds(path, width, height, stream, header))
                return false;
            TextureImage image;
            image.width = header.width;
            image.height = header.height;
            const auto dataStart = stream.tellg();
            const auto format = dds::format(header.compression);
            uint32_t skip;
            if (gsAlpha && !header.opaque && options.supports && options.supports(format))
            {
                image.format = format;
                if (!fit(image, width, height, options, skip))
                    return false;
                if ((header.levels >= skip + image.levels || format == TextureFormat::Bc1 || format == TextureFormat::Bc3) &&
                    loadBlocks(stream, header, image, skip))
                {
                    out = std::move(image);
                    return true;
                }
                image = TextureImage{};
                image.width = header.width;
                image.height = header.height;
            }
            stream.clear();
            stream.seekg(dataStart);
            if (!fit(image, width, height, options, skip))
                return false;
            const uint32_t storedSkip = std::min(skip, header.levels - 1);
            skipLevels(stream, header, storedSkip);
            if (!decodeDds(stream, header, options.mipmaps, gsAlpha, texture))
                return false;
            Options remaining = options;
            remaining.dropped = nullptr;
            return finishRgba(texture, width, height, remaining, out);
        }
        return load(path, width, height, false, texture, gsAlpha) && finishRgba(texture, width, height, options, out);
    }

    struct Entry
    {
        fs::path path;
        uint32_t x, y, width, height;
        bool gsAlpha;
        fs::path fallback{};
    };

    inline bool loadEntry(const Entry &entry, const Options &options, TextureImage &image)
    {
        return loadImage(entry.path, entry.width, entry.height, entry.gsAlpha, options, image) ||
               (!entry.fallback.empty() && loadImage(entry.fallback, entry.width, entry.height, entry.gsAlpha, options, image));
    }

    struct ReplacementPaths
    {
        fs::path png;
        fs::path dds;
    };

    using ReplacementMap = std::unordered_map<uint64_t, ReplacementPaths>;

    inline bool validUtf8(std::string_view text)
    {
        for (size_t i = 0; i < text.size();)
        {
            const uint8_t first = static_cast<uint8_t>(text[i++]);
            if (first < 0x80u)
                continue;
            if (first < 0xc2u || first > 0xf4u)
                return false;
            const size_t continuation = first < 0xe0u ? 1u : (first < 0xf0u ? 2u : 3u);
            if (continuation > text.size() - i)
                return false;
            const auto second = static_cast<uint8_t>(text[i]);
            if ((first == 0xe0u && second < 0xa0u) || (first == 0xedu && second >= 0xa0u) ||
                (first == 0xf0u && second < 0x90u) || (first == 0xf4u && second >= 0x90u))
                return false;
            for (size_t end = i + continuation; i < end; ++i)
                if ((static_cast<uint8_t>(text[i]) & 0xc0u) != 0x80u)
                    return false;
        }
        return true;
    }

    inline bool validRelativePath(std::string_view path)
    {
        if (!validUtf8(path) || std::any_of(path.begin(), path.end(), [](unsigned char c) {
                return c < 32u || c == 127u || std::string_view(R"(:\<>|?*")").find(c) != std::string_view::npos;
            }))
            return false;
        while (true)
        {
            const size_t slash = path.find('/');
            const auto component = path.substr(0, slash);
            if (component.empty() || component.back() == '.' || component.back() == ' ')
                return false;
            if (slash == std::string_view::npos)
                return true;
            path.remove_prefix(slash + 1);
        }
    }

    inline std::optional<ReplacementMap> readReplacementMap(const fs::path &path)
    {
        constexpr uintmax_t maxMapBytes = 8u * 1024u * 1024u;
        constexpr size_t maxRows = 50000;
        constexpr std::string_view header = "SOTC_TEXTURE_MAP_V1";

        try
        {
            std::error_code ec;
            if (!path.is_absolute() || !fs::is_regular_file(path, ec))
                return std::nullopt;
            const auto bytes = fs::file_size(path, ec);
            if (ec || bytes < header.size() || bytes > maxMapBytes)
                return std::nullopt;
            std::ifstream stream(path, std::ios::binary);
            std::string contents(static_cast<size_t>(bytes), '\0');
            if (!stream.read(contents.data(), contents.size()) || stream.peek() != std::char_traits<char>::eof())
                return std::nullopt;
            std::string_view remaining(contents);
            if (remaining.substr(0, remaining.find('\n')) != header)
                return std::nullopt;
            remaining.remove_prefix(std::min(header.size() + 1, remaining.size()));

            ReplacementMap entries;
            for (size_t row = 0; !remaining.empty(); ++row)
            {
                const auto line = remaining.substr(0, remaining.find('\n'));
                if (row >= maxRows || line.size() < 22 || line[16] != '\t')
                    return std::nullopt;
                remaining.remove_prefix(std::min(line.size() + 1, remaining.size()));

                uint64_t key = 0;
                const auto end = line.data() + 16;
                const auto parsed = std::from_chars(line.data(), end, key, 16);
                if (parsed.ec != std::errc{} || parsed.ptr != end || !key)
                    return std::nullopt;
                const auto relative = line.substr(17);
                if (!validRelativePath(relative))
                    return std::nullopt;
                std::string extension(relative.substr(relative.size() - 4));
                std::transform(extension.begin(), extension.end(), extension.begin(), [](char c) {
                    return c >= 'A' && c <= 'Z' ? static_cast<char>(c + ('a' - 'A')) : c;
                });
                if (extension != ".png" && extension != ".dds")
                    return std::nullopt;

                auto &paths = entries[key];
                auto &target = extension == ".png" ? paths.png : paths.dds;
                if (!target.empty())
                    return std::nullopt;
                target = fs::path(std::u8string(relative.begin(), relative.end()));
            }
            return entries;
        }
        catch (const std::exception &)
        {
            return std::nullopt;
        }
    }

    inline fs::path mappedImage(const fs::path &root, const fs::path &relative)
    {
        if (relative.empty())
            return {};
        std::error_code ec;
        const fs::path canonicalRoot = fs::canonical(root, ec);
        if (ec)
            return {};
        const fs::path file = fs::canonical(canonicalRoot / relative, ec);
        if (ec)
            return {};
        const auto [rootEnd, filePart] = std::mismatch(canonicalRoot.begin(), canonicalRoot.end(), file.begin(), file.end());
        return rootEnd == canonicalRoot.end() && filePart != file.end() ? file : fs::path{};
    }

    inline std::vector<Entry> nativeEntries(const fs::path &folder, uint64_t key, uint32_t width, uint32_t height,
                                            const fs::path &mapPath)
    {
        ReplacementPaths paths;
        bool gsAlpha = false;
        if (mapPath.empty())
        {
            std::error_code ec;
            paths.png = texturePath(folder, key);
            paths.dds = texturePath(folder, key, "dds");
            if (!fs::is_regular_file(paths.png, ec)) paths.png.clear();
            if (!fs::is_regular_file(paths.dds, ec)) paths.dds.clear();
        }
        else
        {
            // The worker owns the map until its last job returns.
            thread_local const auto map = readReplacementMap(mapPath);
            if (!map)
                return {};
            const auto match = map->find(key);
            if (match == map->end())
                return {};
            paths.png = mappedImage(folder, match->second.png);
            paths.dds = mappedImage(folder, match->second.dds);
            gsAlpha = directory("SOTC_TEXTURE_MOD_ALPHA") == "gs";
        }
        if (paths.png.empty())
            std::swap(paths.png, paths.dds);
        if (paths.png.empty())
            return {};
        return {{paths.png, 0, 0, width, height, gsAlpha, paths.dds}};
    }

    inline void paste(Texture &atlas, uint32_t left, uint32_t top, uint32_t width, uint32_t height,
                      const uint8_t *pixels, uint32_t w, uint32_t h)
    {
        for (uint32_t y = 0; y < height; ++y)
        {
            const float v = std::clamp((y + 0.5f) * h / height - 0.5f, 0.f, float(h - 1));
            const auto row = uint32_t(v);
            for (uint32_t x = 0; x < width; ++x)
            {
                const float u = std::clamp((x + 0.5f) * w / width - 0.5f, 0.f, float(w - 1));
                const auto col = uint32_t(u);
                auto *dst = atlas.pixels.data() + 4 * (size_t(top + y) * atlas.width + left + x);
                for (unsigned c = 0; c < 4; ++c)
                {
                    const auto sample = [&](uint32_t r) {
                        const auto *line = pixels + 4 * size_t(r) * w + c;
                        return std::lerp(float(line[4 * col]), float(line[4 * std::min(col + 1, w - 1)]), u - col);
                    };
                    dst[c] = uint8_t(std::lerp(sample(row), sample(std::min(row + 1, h - 1)), v - row) + 0.5f);
                }
            }
        }
    }

    inline bool compose(const Texture &original, const std::vector<Entry> &entries, const Options &options, TextureImage &out)
    {
        std::vector<std::pair<const Entry *, TextureImage>> parts;
        uint32_t scale = 1;
        for (const auto &entry : entries)
        {
            if (!entry.width || !entry.height || uint64_t(entry.x) + entry.width > original.width ||
                uint64_t(entry.y) + entry.height > original.height)
                continue;
            TextureImage part;
            if (!loadEntry(entry, Options{false}, part))
                continue;
            scale = std::max(scale, part.width / entry.width);
            parts.emplace_back(&entry, std::move(part));
        }
        if (parts.empty())
            return false;
        TextureImage target;
        target.width = original.width * scale;
        target.height = original.height * scale;
        uint32_t skip;
        if (!fit(target, original.width, original.height, options, skip) ||
            std::max(target.width, target.height) > MaxDimension)
            return false;
        Texture atlas{target.width, target.height, 1, {}};
        atlas.pixels.resize(size_t(atlas.width) * atlas.height * 4);
        paste(atlas, 0, 0, atlas.width, atlas.height, original.pixels.data(), original.width, original.height);
        for (auto &[entry, part] : parts)
        {
            const auto left = entry->x * scale >> skip, top = entry->y * scale >> skip;
            const auto right = (entry->x + entry->width) * scale >> skip;
            const auto bottom = (entry->y + entry->height) * scale >> skip;
            paste(atlas, left, top, right - left, bottom - top, part.bytes.data(), part.width, part.height);
            part = TextureImage{};
        }
        Options remaining = options;
        remaining.dropped = nullptr;
        return finishRgba(atlas, original.width, original.height, remaining, out);
    }

    inline void dump(const fs::path &folder, uint64_t key, uint32_t width, uint32_t height, const uint8_t *pixels)
    {
        static std::mutex mutex;
        static uint64_t written = 0;
        std::lock_guard lock(mutex);
        try
        {
            if (written >= DumpBudget)
                return;
            std::error_code ec;
            const fs::path path = texturePath(folder, key);
            if (fs::exists(path, ec) || ec)
                return;
            std::vector<uint8_t> standard(pixels, pixels + size_t(width) * height * 4u);
            for (size_t i = 3; i < standard.size(); i += 4u)
                standard[i] = static_cast<uint8_t>(std::min(255u, 2u * uint32_t(standard[i])));
            Image image{standard.data(), static_cast<int>(width), static_cast<int>(height), 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
            int size = 0;
            std::unique_ptr<unsigned char, decltype(&MemFree)> encoded(ExportImageToMemory(image, ".png", &size), MemFree);
            if (!encoded || size <= 0 || uint64_t(size) > DumpBudget - written)
                return;
            fs::path pending = path;
            pending += "." + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".part";
            {
                std::ofstream stream(pending, std::ios::binary | std::ios::trunc);
                stream.write(reinterpret_cast<const char *>(encoded.get()), size);
                stream.close();
                if (stream)
                    fs::rename(pending, path, ec);
                else
                    ec = std::make_error_code(std::errc::io_error);
            }
            if (ec)
                fs::remove(pending, ec);
            else
                written += static_cast<uint64_t>(size);
        }
        catch (const std::bad_alloc &)
        {
            // Export is optional. Rendering can continue with the original.
        }
    }
}
