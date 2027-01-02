#include "sotc_texture_mods.h"
#include "sotc_texture_stream.h"

#include <atomic>
#include <cassert>
#include <future>

namespace mods = sotc_texture_mods;
using native_renderer::TextureFormat;
using native_renderer::TextureImage;

namespace
{
    const auto gameThread = std::this_thread::get_id();
    std::vector<uint64_t> uploads;
    uint64_t budget = 0;
    native_renderer::TextureUse usage{32, 16, 1};

    std::vector<uint8_t> bc3(uint32_t levels)
    {
        std::vector<uint8_t> file(128);
        std::memcpy(file.data(), "DDS ", 4);
        file[4] = 124;
        file[12] = file[16] = 8;
        file[28] = uint8_t(levels);
        file[76] = 32;
        file[80] = 4;
        std::memcpy(file.data() + 84, "DXT5", 4);
        for (uint32_t i = 0; i < levels + 3; ++i)
        {
            std::array<uint8_t, 16> block{uint8_t(i < 4 ? 128 : 64), 0, 0, 0, 0, 0, 0, 0, 0, 0xf8};
            if (i == 6)
                block[2] = 8; // Transparent second texel is outside the 1x1 level.
            file.insert(file.end(), block.begin(), block.end());
        }
        return file;
    }

    void writeFile(const mods::fs::path &path, const std::vector<uint8_t> &bytes)
    {
        std::ofstream file(path, std::ios::binary);
        file.write(reinterpret_cast<const char *>(bytes.data()), bytes.size());
        file.close();
        assert(file);
    }

    void images(const mods::fs::path &folder)
    {
        const auto path = folder / "chain.dds";
        const auto full = bc3(4);
        writeFile(path, full);
        TextureImage image;
        mods::Options options;
        options.supports = [](TextureFormat f) { return f == TextureFormat::Bc3; };
        const auto load = [&] { return mods::loadImage(path, 2, 2, true, options, image); };
        bool copied = false;
        options.copied = &copied;
        options.preload = true;
        assert(!load());
        options.preload = false;
        assert(load() && copied);
        assert(image.format == TextureFormat::Bc3 && image.levels == 4);
        assert(std::equal(image.bytes.begin(), image.bytes.end(), full.begin() + 128, full.end()));
        assert(image.baseAlphaMin == 128 && image.baseAlphaMax == 128 && image.alphaMin == 64 && image.alphaMax == 128);
        options.maxDimension = 4;
        assert(load() && image.width == 4 && image.bytes.size() == 48 && image.baseAlphaMax == 64);
        options.maxDimension = 0;
        options.room = 32;
        assert(load() && image.width == 2 && image.levels == 2);
        bool crowded = false;
        options.crowded = &crowded;
        assert(load() && crowded);
        options.room = 31;
        assert(!load());
        crowded = false;
        options.room = UINT64_MAX;
        options.maxDimension = 1;
        assert(!load() && !crowded);
        options.maxDimension = 0;
        options.crowded = nullptr;
        assert(mods::loadImage(path, 16, 16, true, options, image) && image.width == 8); // smaller than the original
        writeFile(path, bc3(1));
        assert(load() && !copied && image.levels == 4 && image.bytes.size() == 112);
        mods::dds::Header header{1, 1, 1, mods::dds::Compression::BC3, false};
        const auto pixel = mods::dds::decodeBlock(image.bytes.data() + 96, header)[0];
        assert(pixel[0] >= 248 && pixel[1] < 8 && pixel[2] < 8 && pixel[3] == 128);
        assert(image.alphaMin == 128 && image.alphaMax == 128);
        options.room = 32;
        assert(load() && image.width == 2 && image.levels == 2 && image.alphaMin == 128);
        options.mipmaps = false;
        assert(load() && image.width == 4 && image.bytes.size() == 16);
        options.mipmaps = true;
        options.room = UINT64_MAX;
        writeFile(path, bc3(2));
        assert(load() && image.alphaMin == 64);
        assert(mods::dds::decodeBlock(image.bytes.data() + 96, header)[0][3] == 64);
        assert(mods::loadImage(path, 2, 2, false, options, image));
        assert(image.format == TextureFormat::Rgba8 && image.baseAlphaMax == 64);
        auto bc1 = bc3(1);
        bc1[87] = '1';
        bc1.resize(128 + 4 * 8);
        std::fill(bc1.begin() + 128, bc1.end(), 0);
        writeFile(path, bc1);
        options.supports = [](TextureFormat) { return true; };
        assert(load() && image.format == TextureFormat::Bc1 && image.bytes.size() == 56);
        bc1[132] = 3;
        writeFile(path, bc1);
        assert(load() && image.format == TextureFormat::Rgba8 && image.baseAlphaMin == 0);
        auto bc2 = bc3(1);
        bc2[87] = '3';
        writeFile(path, bc2);
        assert(load() && image.format == TextureFormat::Rgba8 && image.levels == 4);
        auto bad = full;
        bad.pop_back();
        writeFile(path, bad);
        assert(!load());
        writeFile(path, {1, 2});
        assert(!load());

        const auto png = mods::texturePath(folder, 1);
        const auto second = mods::texturePath(folder, 2);
        const uint8_t red[] = {255, 0, 0, 128, 255, 0, 0, 128, 255, 0, 0, 128, 255, 0, 0, 128};
        const uint8_t green[] = {0, 255, 0, 64};
        mods::dump(folder, 1, 2, 2, red);
        mods::dump(folder, 2, 1, 1, green);
        assert(mods::loadImage(png, 1, 1, false, options, image));
        assert(image.format == TextureFormat::Rgba8 && image.levels == 2 && image.alphaMin == 128);
        mods::Texture original{3, 1, 1, {0, 0, 255, 128, 0, 0, 255, 128, 0, 0, 255, 128}};
        const std::vector<mods::Entry> entries{{png, 0, 0, 1, 1, false}, {path, 1, 0, 1, 1, false},
                                               {second, 2, 0, 1, 1, false}};
        assert(mods::compose(original, entries, options, image));
        assert(image.width == 6 && image.height == 2 && image.levels == 3);
        assert(image.bytes[0] == 255 && image.bytes[10] == 255 && image.bytes[17] == 255 && image.bytes[19] == 64);
        options.room = 16;
        assert(mods::compose(original, entries, options, image) && image.width == 3);
        assert(!mods::compose(original, {entries[1]}, options, image));
    }
}

namespace native_renderer
{
    bool hasTexture(uint64_t id)
    {
        assert(std::this_thread::get_id() == gameThread);
        return id != 3;
    }

    bool uploadTextureImage(uint64_t id, TextureImage &&image)
    {
        assert(std::this_thread::get_id() == gameThread && !image.bytes.empty());
        uploads.push_back(id);
        return true;
    }

    TextureUse textureUse()
    {
        assert(std::this_thread::get_id() == gameThread);
        return usage;
    }

    void setTextureBudget(uint64_t bytes) { budget = bytes; }
}

int main(int argc, char **argv)
{
    assert(argc == 2);
    images(argv[1]);
    sotc_texture_stream::Stream stream;
    stream.setLimits({64, 0, 8});
    stream.deliver();
    assert(budget == 64);
    const auto job = [](uint64_t room) {
        assert(std::this_thread::get_id() != gameThread && room >= 4);
        TextureImage image;
        image.width = image.height = 1;
        image.bytes.resize(4);
        return image;
    };
    const auto unexpected = [](uint64_t) -> std::optional<TextureImage> { assert(false); return {}; };
    const auto barrier = [&](uint64_t id, uint64_t expected) {
        auto signal = std::make_shared<std::promise<uint64_t>>();
        auto result = signal->get_future();
        stream.request(id, [signal](uint64_t room) -> std::optional<TextureImage> {
            signal->set_value(room);
            return {};
        });
        assert(result.get() == expected);
    };
    stream.request(1, job);
    stream.request(1, unexpected);
    stream.request(2, job);
    stream.request(3, job);
    stream.request(4, job);
    stream.request(5, [](uint64_t) -> TextureImage { throw std::bad_alloc(); });
    stream.request(6, [](uint64_t) -> TextureImage { throw 1; });
    barrier(7, 32);
    stream.request(2, unexpected);
    stream.deliver();
    assert((uploads == std::vector<uint64_t>{1, 2}));
    stream.deliver();
    assert((uploads == std::vector<uint64_t>{1, 2, 4}));
    barrier(8, 36);
    usage.recent = 24;
    ++usage.sample;
    stream.setLimits({64, 0, 1});
    stream.deliver();
    barrier(9, 40);
    stream.request(5, job);
    stream.request(6, job);
    barrier(10, 32);
    stream.deliver();
    assert(uploads.size() == 4 && uploads.back() == 5);
    stream.deliver();
    assert(uploads.back() == 6);

    // A texture reduced for lack of room is asked for again once there is twice as much, if it is still drawn.
    std::atomic<unsigned> tries = 0;
    const auto reduced = [&](uint64_t room) {
        ++tries;
        stream.recordResult(false, 1, room < 2 * sotc_texture_stream::MB);
        return job(room);
    };
    usage = {0, 63 * sotc_texture_stream::MB, usage.sample + 1};
    stream.setLimits({64 * sotc_texture_stream::MB, 0, 64});
    stream.deliver();
    stream.request(20, reduced);
    stream.request(3, reduced); // no longer in the renderer
    barrier(21, sotc_texture_stream::MB - 8);
    stream.deliver();
    ++usage.sample;
    stream.deliver();
    barrier(22, sotc_texture_stream::MB);
    assert(tries == 2 && stream.status().reduced == 2);
    const auto replaced = stream.status().replaced;
    usage = {0, 0, usage.sample + 1};
    stream.deliver();
    barrier(23, 64 * sotc_texture_stream::MB - 4);
    assert(tries == 3);
    stream.deliver();
    ++usage.sample;
    stream.deliver();
    barrier(24, 64 * sotc_texture_stream::MB);
    assert(tries == 3);
    assert(uploads.back() == 20);
    assert(stream.status().replaced == replaced); // the full size of the same texture

    // Refused for lack of room: kept for later, not a failure.
    {
        stream.deliver(nullptr, false); // the worker counts barrier 24 only after its signal
        const auto before = stream.status();
        stream.request(28, [&](uint64_t) -> std::optional<TextureImage> {
            stream.recordResult(false, 0, true);
            return std::nullopt;
        });
        stream.deliver(nullptr, false);
        const auto after = stream.status();
        assert(after.failed == before.failed && after.waiting == before.waiting + 1);
    }

    // Drop ready, running and queued jobs, even if the new pack uses the same ids.
    std::promise<void> entered, resume;
    auto gate = resume.get_future();
    stream.request(29, job);
    stream.request(30, [&](uint64_t room) {
        entered.set_value();
        gate.wait();
        stream.recordResult(false, 2, true);
        return job(room);
    });
    entered.get_future().wait();
    stream.request(31, unexpected);
    stream.reset();
    uploads.clear();
    stream.setLimits({0, 0, 1});
    stream.request(30, job);
    stream.request(31, [](uint64_t) {
        TextureImage image;
        image.bytes.resize(65 * sotc_texture_stream::MB);
        return image;
    });
    stream.request(32, job);
    resume.set_value();
    stream.deliver(nullptr, false);
    assert((uploads == std::vector<uint64_t>{30, 31, 32}));
    const auto status = stream.status();
    assert(status.seen == 3 && status.replaced == 3 && !status.waiting && !status.reduced);

    // Dropping the queued job releases the running one.
    auto queued = std::make_shared<std::promise<void>>();
    auto released = queued->get_future();
    std::promise<void> running;
    stream.request(11, [&](uint64_t room) {
        running.set_value();
        released.wait();
        return job(room);
    });
    running.get_future().wait();
    stream.request(11, unexpected);
    stream.request(12, [queued, unexpected](uint64_t room) { return unexpected(room); });
    queued.reset();
    stream.stop();
}
