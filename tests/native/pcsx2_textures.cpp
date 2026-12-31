#include "sotc_pcsx2_textures.h"

#include <cassert>
#include <fstream>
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
        for (auto name : {"a-b-0000-0014.png", "a-b-00000014-r1.dds", "a-b-00000014.png.bak",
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
}

int main(int argc, char **argv)
{
    assert(argc == 2 || argc == 3);
    checkNames(argv[1]);
    checkHashes();
    if (argc == 3)
        checkReferenceVectors(argv[2]);
}
