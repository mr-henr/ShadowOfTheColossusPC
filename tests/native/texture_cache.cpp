#include "sotc_texture_cache.h"
#include "texture_packs.h"

#include <cassert>
#include <cstddef>
#include <sstream>

namespace mods = sotc_texture_mods;
namespace cache = mods::cache;
namespace fs = std::filesystem;

static void choices(const fs::path &dir)
{
    using namespace texture_packs;
    const auto list = dir / "packs.tsv";
    std::ofstream(list, std::ios::binary) << "header\n"
                           "0\tzero\tfoo\t\t\n"
                           "7\t\xff\tfoo\t\t\n"
                           "12x\tbad\tfoo\t\t\n"
                           "16777216\tlarge\tfoo\t\t\n"
                           "1\tmissing\tfoo\t\n"
                           "2\tbad\tfoo\t\tother\n"
                           "3\tbad\t\t\tgs\n"
                           "4\tbad\tfoo\t\tgs\textra\n"
                           "16777215\tfirst\tfoo\t\t\r\n"
                           "16777215\tduplicate\tbar\t\t\n"
                           "5\tsecond\tbar\tmap.tsv\tgs\n"
                           "6\tpaired\tbaz\tmap.tsv\tgs+names\n";
#ifdef _WIN32
    _wputenv_s(L"SOTC_TEXTURE_PACKS", list.c_str());
#else
    setenv("SOTC_TEXTURE_PACKS", list.c_str(), 1);
#endif
    assert(supported() && packs().size() == 3);
    assert(packs()[0].name == "first" && packs()[0].map.empty() && !packs()[0].gsAlpha);
    assert(packs()[1].id == 5 && packs()[1].folder == "bar" && packs()[1].map == "map.tsv" && packs()[1].gsAlpha);
    assert(!packs()[1].namesToo && packs()[2].gsAlpha && packs()[2].namesToo);
    const Settings expected{false, 16777215, Max2K, 1536, false, true, 8};
    setSettings(expected);
    const auto text = saved();
    assert(text.find("texture_pack=16777215\n") != text.npos);
    setSettings({});
    std::istringstream input(text);
    std::string line;
    while (std::getline(input, line))
    {
        const auto at = line.find('=');
        assert(restore(line.substr(0, at).c_str(), std::stof(line.substr(at + 1))));
    }
    assert(settings() == expected && !restore("other", 1));
    assert(restore("texture_quality", 30) && settings().quality == PackSize);
    assert(restore("texture_memory", -1) && !settings().memoryMb);
    requestReload();
    requestClearCache();
    const auto requests = takeRequests();
    assert(requests.reload && requests.clearCache);
    const auto after = takeRequests();
    assert(!after.reload && !after.clearCache);
}

int main(int argc, char **argv)
{
    if (argc == 1)
    {
        using namespace texture_packs;
        assert(supported() && packs().size() == 1 && packs().front().id == 1);
        assert(restore("custom_textures", 0) && restore("texture_pack", 42));
        assert(settings().enabled && settings().pack == 1);
        return 0;
    }
    if (argc != 2)
        return 1;
    const auto root = fs::absolute(argv[1]);
    if (!fs::create_directory(root))
        return 1;
    choices(root);
    const auto source = root / "source.png";
    std::ofstream(source) << "source";
    const auto dir = root / "cache";
    cache::Cache disk(dir);
    disk.configure(cache::GB);
    assert(disk.enabled());
    mods::Options options;
    mods::Texture original{2, 2, 1, {}};
    std::vector<mods::Entry> entries{{source, 0, 0, 2, 2, true}};
    const auto key = [&] { return cache::makeKey(root, entries, original, options, 0).value(); };
    const auto first = key();
    mods::TextureImage image, result;
    image.width = image.height = image.levels = 2;
    image.bytes.assign(20, 123);
    mods::rgbaBounds(image);
    assert(disk.store(first, image, options, false));
    const auto size = disk.bytes();
    assert(size == sizeof(cache::Header) + 20);
    assert(disk.load(first, options, result));
    assert(result.bytes == image.bytes && result.width == 2 && result.levels == 2 && result.alphaMin == 123);
    options.room = 19;
    assert(key() == first && !disk.load(first, options, result));
    options.room = UINT64_MAX;
    assert(disk.load(first, options, result));
    const auto file = fs::directory_iterator(dir)->path();
    for (int mode = 0; mode < 4; ++mode)
    {
        if (mode == 0)
            fs::resize_file(file, size - 1);
        else
        {
            std::fstream stream(file, std::ios::binary | std::ios::in | std::ios::out);
            const uint32_t bad = UINT32_MAX;
            stream.seekp(mode == 1 ? offsetof(cache::Header, version) :
                         mode == 2 ? offsetof(cache::Header, width) : sizeof(cache::Header));
            stream.write(reinterpret_cast<const char *>(&bad), sizeof(bad));
        }
        assert(!disk.load(first, options, result) && !fs::exists(file) && !disk.bytes());
        assert(disk.store(first, image, options, false));
    }
    original.pixels.assign(16, 1);
    const auto composition = key();
    original.pixels[0] = 2;
    assert(composition != first && composition != key());
    original.pixels.clear();
    std::ofstream(source, std::ios::app) << "changed";
    const auto second = key();
    assert(first != second && !disk.load(second, options, result));
    fs::last_write_time(source, fs::last_write_time(source) - std::chrono::hours(1));
    const auto third = key();
    assert(second != third);
    // The same file in another pack.
    const auto other = root / "other";
    fs::create_directory(other);
    fs::copy_file(source, other / "source.png");
    fs::last_write_time(other / "source.png", fs::last_write_time(source));
    std::vector<mods::Entry> copy{{other / "source.png", 0, 0, 2, 2, true}};
    assert(third != cache::makeKey(other, copy, original, options, 0).value());
    assert(disk.contains(first) && !disk.contains(third));
    bool crowded = true;
    options.crowded = &crowded;
    disk.store(second, image, options, false);
    assert(disk.bytes() == size);
    crowded = false;
    bool copied = true;
    options.copied = &copied;
    disk.store(second, image, options, false);
    assert(disk.bytes() == size);
    copied = false;
    assert(disk.store(second, image, options, false));
    for (const auto &item : fs::directory_iterator(dir))
        fs::last_write_time(item.path(), fs::file_time_type::clock::now() - std::chrono::hours(item.path() == file ? 2 : 1));

    cache::Cache reopened(dir);
    reopened.configure(size * 5 / 2);
    assert(reopened.bytes() == 2 * size);
    assert(reopened.load(first, options, result));
    assert(!reopened.store(third, image, options, true));
    assert(reopened.bytes() == 2 * size);
    assert(reopened.store(third, image, options, false));
    assert(reopened.bytes() == size * 2 && !reopened.load(second, options, result));
    assert(reopened.load(first, options, result) && reopened.load(third, options, result));
    std::ofstream(dir / "other.tmp") << "keep";
    const auto old = dir / "0123456789abcdef0123456789abcdef.sotctex.tmp";
    std::ofstream(old) << "temporary";
    std::ofstream(dir / "mine.sotctex") << "keep";
    std::error_code ec;
    const auto link = dir / "fedcba9876543210fedcba9876543210.sotctex";
    fs::create_symlink(source, link, ec);
    reopened.configure(0, true);
    assert(!reopened.bytes() && fs::exists(dir / "other.tmp") && fs::exists(dir / "mine.sotctex") && !fs::exists(old));
    assert(fs::exists(source) && (ec || fs::is_symlink(link)));
    fs::remove_all(root);
}
