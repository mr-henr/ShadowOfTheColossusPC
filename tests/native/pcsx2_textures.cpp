#include "sotc_pcsx2_textures.h"

#include <cassert>
#include <fstream>
#include <set>
#include <sstream>

using namespace sotc_pcsx2_textures;

namespace
{
    void checkNames(const fs::path &folder)
    {
        const Key indexed{0xa, 0xb, 0x14}, direct{0xffffffffffffffffull, 0, 0x400};
        assert(parseName("0A-b-00004014.PnG") == indexed);
        assert(parseName("FFFFFFFFFFFFFFFF-00000400.DdS") == direct);
        assert(parseName("1-0-00000013.dds"));
        assert(formatName(indexed) == "a-b-00000014");
        assert(formatName(direct) == "ffffffffffffffff-00000400");
        assert(parseName("a-b-0000-0014.png") == indexed);
        assert(parseName("a-b-0000-7994.png") == parseName("a-b-00001994.png"));
        assert(parseName("a-b-0000-2813.dds") == parseName("a-b-00002813.png"));
        assert((parseEntry("a-b-r610050008a0080-00002214.png")->rect == Rect{128, 80, 10, 17}));
        assert((parseEntry("a-b-r400000-00001dd4.png")->rect == Rect{0, 0, 64, 128}));
        assert((parseEntry("a-r0004000200000000-00001100.png")->rect == Rect{0, 2, 16, 2}));
        for (auto name : {"a-b-00008014.png", "a-r0000000100020000-00001100.png", "a-r0004000200000001-00001100.png",
                          "a-b-0000-02d4.png", "a-0000-0000.png", "a-b-0001-0014.png",
                          "a-r-00001100.png", "a-r10000000000000000-00001100.png", "a-r2x2-00001100.png",
                          "a-r4000000000000-00001100.png", "a-r100000-00001100.png", "a-r110000-00001100.png",
                          "a-r20002-00001100.png", "a-r20003-00001100.png", "a-r0-00001100.png",
                          "a-b-r20000-00001100.png", "a-r20000-00001114.png"})
            assert(!parseEntry(name));
        for (auto name : {"a-b-00000014-r1.dds", "a-b-00000014.png.bak",
                          "a-b-00000014x.png", "a-00000013.png", "a-00000014.png", "a-b-00000000.png",
                          "a-00000001.png", "a-0000000.png", "a-000000000.png", "a-00000000.jpg",
                          "a--00000013.png", "-00000000.png", "g-00000000.png", "1-0000000g.png",
                          "10000000000000000-00000000.png", "1-10000000000000000-00000013.png"})
            assert(!parseName(name));

        fs::create_directories(folder / "Texture Pack");
        fs::create_directories(folder / "Mods/sub");
        for (auto name : {"Texture Pack/a-b-00000014.png", "Mods/sub/0a-B-00004014.DDS",
                          "1-00000000.png", "bad.PNG", "bad.dds", "readme.txt"})
            assert(std::ofstream(folder / name));
        const auto index = buildIndex(folder);
        assert(index.files.size() == 2 && index.duplicates == 1 && index.ignored == 2);
        assert(index.files.at(indexed) == fs::path("Mods/sub/0a-B-00004014.DDS"));
        assert(buildIndex(folder / "missing").files.empty());
    }

    void checkReport(const fs::path &folder)
    {
        fs::create_directories(folder / "A,1");
        for (auto name : {"A,1/a-b-0000-3994.png", "A,1/c-d-00001994.dds", "a-b-00001994.png",
                          "c-d-0000-3994.png", "e-f-0000-3994.dds", "1-2-rA0000-00001113.dds",
                          "1-2-r0a0000-00001113.png", "bad.png"})
            assert(std::ofstream(folder / name));
        const auto index = buildIndex(folder);
        assert(index.malformed == 3 && index.regions == 2 && index.duplicates == 3 && index.ignored == 1);
        assert(index.files.at({10, 11, 0x1994}) == "a-b-00001994.png");
        assert(index.files.at({12, 13, 0x1994}) == fs::path("A,1/c-d-00001994.dds"));
        assert(index.files.at({14, 15, 0x1994}) == "e-f-0000-3994.dds");
        assert(writePackReport(index, folder / "pack.csv"));
        std::ifstream input(folder / "pack.csv");
        std::ostringstream data;
        data << input.rdbuf();
        const auto csv = data.str();
        assert(csv.starts_with("file,kind,name,status,kept\n"));
        assert(csv.find("\"A,1/a-b-0000-3994.png\",malformed,a-b-00001994,duplicate,a-b-00001994.png\n") != csv.npos);
        assert(csv.find("c-d-0000-3994.png,malformed,c-d-00001994,duplicate,\"A,1/c-d-00001994.dds\"\n") != csv.npos);
        assert(csv.find("a-b-00001994.png,standard,a-b-00001994,indexed,\n") != csv.npos);
        assert(csv.find(",region,1-2-ra0000-00001113,indexed,\n") != csv.npos);
        assert(csv.find("bad.png,,,ignored,\n") != csv.npos);
    }

    void checkRegions(const fs::path &folder, uint32_t psm)
    {
        fs::create_directories(folder);
        uint32_t palette[256]{};
        uint8_t pixels[16 * 16 * 4]{};
        const size_t bytes = psm ? 1 : 4;
        for (size_t i = 0; i < sizeof(pixels); ++i)
            pixels[i] = i % 15;
        const auto key = makeKey(psm, 16, 16, pixels, palette);
        const auto add = [&](char prefix, size_t x, const char *region, bool wrong, size_t width = 2) {
            uint8_t raster[24];
            for (size_t y = 0; y < 2; ++y)
                std::memcpy(raster + y * width * bytes, pixels + ((y + 3) * 16 + x) * bytes, width * bytes);
            auto name = formatName({XXH3_64bits(raster, 2 * width * bytes) ^ wrong, key.palette, key.bits});
            name.insert(name.rfind('-'), region);
            const auto path = fs::path(std::string(1, prefix)) / (name + ".png");
            fs::create_directories(folder / path.parent_path());
            assert(std::ofstream(folder / path));
            return path;
        };
        add('a', 2, "-r5000300040002", true);
        const auto first = add('b', 2, "-r5000300040002", false);
        add('d', 2, "-r5000300040002", false);
        const auto last = add('c', 3, "-r5000300050003", false);
        add('e', 8, "-r50003000b0008", false, 3);
        add('f', 9, "-r50003000c0009", false, 3);
        const auto index = buildIndex(folder);
        assert(index.duplicates == 1);
        const auto matches = find(index, key, pixels);
        assert(matches.size() == 2 && matches[0].file == first && matches[1].file == last);
        assert(matches[0].x == 2 && matches[0].y == 3 && matches[0].width == 2 && matches[0].height == 2);
        assert(find(index, {key.texels, key.palette ^ 1, key.bits}, pixels).empty());
        const auto file = formatName(key) + ".dds";
        assert(std::ofstream(folder / file));
        const auto full = find(buildIndex(folder), key, pixels);
        assert(full.size() == 1 && full[0].file == file && !full[0].x && !full[0].y);
        assert(full[0].width == 16 && full[0].height == 16);
    }

    void checkHashes()
    {
        uint32_t palette[256]{};
        palette[15] = 0x12345678;
        palette[255] = 0xabcdef01;
        for (uint32_t psm : {0u, 0x13u, 0x14u})
        {
            const uint64_t clut = !psm ? 0 : XXH3_64bits(palette, psm == 0x13 ? 1024 : 64);
            uint8_t small[32 * 4 * 4]{1, 2, 3, 4, 5};
            small[127] = 9;
            const Key raster{XXH3_64bits(small, psm ? 128 : 512), clut, psm | (5u << 6) | (2u << 10)};
            assert(makeKey(psm, 32, 4, small, palette) == raster);

            uint8_t blocks[1024]{}, pixels[2048]{};
            const uint32_t w = !psm ? 16 : (psm == 0x13 ? 32 : 64), h = !psm ? 16 : 32;
            if (!psm)
            {
                pixels[2 * 4 + 3] = blocks[19] = 7;
                pixels[w * 4] = blocks[8] = 8;
            }
            else if (psm == 0x13)
            {
                pixels[8] = blocks[2] = 7;
                pixels[2 * w] = blocks[33] = 8;
            }
            else
            {
                pixels[0] = 7;
                pixels[2 * w + 4] = 8;
                blocks[0] = 0x87;
                pixels[8] = blocks[1] = 4;
            }
            const uint32_t stride = psm ? w : 4 * w;
            pixels[stride / 2] = blocks[256] = 1;
            pixels[stride * h / 2] = blocks[512] = 2;
            pixels[stride * h / 2 + stride / 2] = blocks[768] = 3;
            const Key expected{XXH3_64bits(blocks, sizeof(blocks)), clut,
                               !psm ? 0x1100u : (psm == 0x13 ? 0x1553u : 0x1594u)};
            assert(makeKey(psm, w, h, pixels, palette) == expected);
        }
    }

    std::vector<uint8_t> hexBytes(const std::string &text)
    {
        assert(text.size() % 2 == 0);
        std::vector<uint8_t> bytes(text.size() / 2);
        for (size_t i = 0; i < bytes.size(); ++i)
        {
            const char *p = text.data() + i * 2;
            const auto parsed = std::from_chars(p, p + 2, bytes[i], 16);
            assert(parsed.ec == std::errc{} && parsed.ptr == p + 2);
        }
        return bytes;
    }

    void checkReferenceVectors(const char *path)
    {
        std::ifstream input(path);
        assert(input && input.peek() != EOF);
        for (std::string line; std::getline(input, line);)
        {
            std::istringstream row(line);
            uint32_t psm, w, h;
            std::string pixels, colors, expected, extra;
            assert(row >> psm >> w >> h >> pixels >> colors >> expected);
            assert(!(row >> extra));
            assert(psm == 0 || psm == 0x13 || psm == 0x14);
            assert(std::has_single_bit(w) && std::has_single_bit(h));
            const auto texels = hexBytes(pixels);
            assert(texels.size() == size_t(w) * h * (psm ? 1 : 4));
            uint32_t palette[256]{};
            if (psm)
            {
                const auto bytes = hexBytes(colors);
                assert(bytes.size() == (psm == 0x13 ? 1024 : 64));
                std::memcpy(palette, bytes.data(), bytes.size());
            }
            else
                assert(colors == "-");
            assert(formatName(makeKey(psm, w, h, texels.data(), palette)) == expected);
        }
        assert(input.eof());
    }

    // The game rotates entries 9 to 15, the pack has the cycle over 8 to 13.
    void checkCycles(const fs::path &folder)
    {
        fs::create_directories(folder);
        Animation game{{}, 9, 15, 4, 1, true};
        for (uint32_t i = 0; i < 16; ++i)
            game.source[i] = i * 0x0b17050bu;
        auto pack = game;
        pack.lo = 8;
        pack.hi = 13;
        const auto key = [](const auto &palette) { return Key{0x1234, XXH3_64bits(palette.data(), 64), 0x1554}; };
        const auto add = [&](uint32_t rotation, uint32_t frame) {
            const auto path = formatName(key(animatedPalette(pack, rotation, frame, 4))) + ".png";
            assert(std::ofstream(folder / path));
            return fs::path(path);
        };
        std::vector<fs::path> images;
        for (uint32_t rotation = 0; rotation < 5; ++rotation)
            for (uint32_t frame : {0u, 2u, 3u})
                images.push_back(add(rotation, frame));

        const auto state = [&](uint32_t rotation, uint32_t frame) { return animatedPalette(game, rotation, frame, 4); };
        const auto image = [&](const Index &index, const Animation &a, const std::array<uint32_t, 16> &palette) {
            Cycles cycles;
            const auto *file = cycles.find(index, key(palette), a, palette.data());
            return file ? *file : fs::path{};
        };
        assert(image(buildIndex(folder), game, state(0, 0)).empty()); // one rotation is missing
        images.push_back(add(5, 0));
        images.push_back(add(5, 3));
        const auto index = buildIndex(folder);
        size_t last = 0;
        std::set<size_t> used;
        for (uint32_t rotation = 0; rotation < 7; ++rotation)
            for (uint32_t frame = 0; frame < 4; ++frame)
            {
                const auto at = static_cast<size_t>(std::find(images.begin(), images.end(), image(index, game, state(rotation, frame))) - images.begin());
                assert(at < images.size() && (at >= last || (!at && rotation == 6)));
                used.insert(last = at);
            }
        assert(used.size() == images.size());
        // Two cycles as close as each other: keep the original.
        game.lo = 9;
        game.hi = 13;
        assert(!image(index, game, state(1, 0)).empty());
        pack.lo = 9;
        pack.hi = 14;
        for (uint32_t rotation = 0; rotation < 6; ++rotation)
            add(rotation, 0);
        assert(image(buildIndex(folder), game, state(1, 0)).empty());
        game.hi = 15;
        auto other = state(3, 2);
        other[15] ^= 1;
        assert(image(index, game, other).empty());
        game.step = 2;
        assert(image(index, game, game.source).empty());
    }
}

int main(int argc, char **argv)
{
    assert(argc == 2 || argc == 3);
    checkNames(argv[1]);
    checkReport(fs::path(argv[1]) / "report");
    for (uint32_t psm : {0u, 0x13u, 0x14u})
        checkRegions(fs::path(argv[1]) / std::to_string(psm), psm);
    checkCycles(fs::path(argv[1]) / "cycles");
    checkHashes();
    if (argc == 3)
        checkReferenceVectors(argv[2]);
}
