#pragma once
// The port's settings inside the game's own Options screen (SCUS-97472): the
// title menu's Options and the pause menu's are the same screen.
//
// The screen gets a row of tabs on top: Game is the original page, untouched;
// Graphics, Effects, Textures and Display are the pages of the settings menu
// (game_settings.h), drawn by the game's own 2D path, in its own letters, on
// its own background. L1/R1 change the tab (on a keyboard, the keys of the
// D-pad's left and right, Q and E), Up/Down the row, Left/Right or X the
// value; Triangle or Circle closes Options as it does on the original page.
//
// optionMenuScript calls kState once per frame, before the sprite menu's
// update and draw. While a page is open its OPTION_TOP layer is hidden and
// its input kept off by the delay the screen has when it opens.
//
// SOTC_GAME_SETTINGS=0 leaves the Options screen as it was.
#include "ps2_runtime.h"
#include "ps2_runtime_macros.h"
#include "sotc_decomp.h"
#include "sotc_menu_font.h"
#include "sotc_option_input.h"
#include "../../PS2Recomp/ps2xRuntime/src/lib/game_settings.h"
#include "runtime/desktop_input.h"
#include "runtime/host_menu.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <optional>
#include <string>
#include <vector>

uint32_t sotcNativeMenuFonts(uint32_t known, std::array<std::optional<std::vector<sotc_menu_font::Letter>>, sotc_menu_font::LetterAtlases> &letters); // sotc_native.cpp

namespace sotc_game_settings
{
    namespace F = sotc_menu_font;
    using hostmenu::pages::Kind;

    constexpr uint32_t kState = 0x013AE1E8u;    // the Options screen's state function: a0 menu, a2 its block
    constexpr uint32_t kCallback = 0x013AC758u; // OPTION_TOP's events: menu, block, events, selected id
    constexpr uint32_t kTicks = 0x014657B8u;    // the clock the input delay is measured on
    constexpr uint32_t kSounds = 0x01702FC8u;   // sound numbers: +0 confirm, +4 cancel, +0x14 move
    constexpr uint32_t kSound = 0x01158750u;    // sePlaySystemSound
    constexpr uint32_t kShowLayer = 0x01111AC8u; // SpriteMenuSetDispFlagNoFade(menu, layer, shown)
    constexpr uint32_t kPad = 0x0118D680u;      // +8 pressed, +0x10 repeated, +0x54 left stick
    constexpr uint32_t kPushLayer = 0x001C0210u, kPopLayer = 0x001BF8C0u, kRequestTexture = 0x010AAD48u;
    constexpr uint32_t kRegBegin = 0x001C39E8u, kReg = 0x001C5B00u, kRegEnd = 0x001C3AD0u;
    // The return address of spriteDrawSprite's last register write: the native
    // renderer takes the writes of the game's 2D functions by it.
    constexpr uint32_t kSpriteReturn = 0x010A4100u;
    constexpr uint32_t kLayer = 29u; // the sprite menu's: priority 4 + 25

    enum Pad : uint32_t
    {
        L1 = 0x04u,
        R1 = 0x08u,
        Triangle = 0x10u,
        Circle = 0x20u,
        Cross = 0x40u,
        Up = 0x1000u,
        Right = 0x2000u,
        Down = 0x4000u,
        Left = 0x8000u
    };

    // A direction held on the stick (or on the camera keys): at once, then repeated.
    struct Repeat
    {
        int direction = 0, frames = 0;
        int step(int now)
        {
            if (now != direction)
            {
                direction = now;
                frames = 0;
                return now;
            }
            if (!now || ++frames < 24)
                return 0;
            frames = 19;
            return now;
        }
    };

    constexpr int kVisibleRows = 11;
    struct State
    {
        int tab = 0; // 0: the game's own page
        std::array<int, 8> row{}, first{};
        float shown = 0.0f; // the tabs fade with the screen
        bool portuguese = false;
        Repeat horizontal, vertical;
        std::shared_ptr<const std::vector<hostmenu::pages::Page>> pages;
        std::array<uint32_t, F::AtlasCount> texture{}; // the game's texture objects
        int search = 0;       // frames until the missing ones are looked for again
        bool restored = true; // a state may have been loaded: the layer may not be what `tab` says
        uint32_t fontVersion = ~0u;
        F::Font font;
    };
    inline State &state()
    {
        static State s;
        return s;
    }
    inline PS2Runtime::RecompiledFunction &original()
    {
        static PS2Runtime::RecompiledFunction f = nullptr;
        return f;
    }

    template <typename T = uint32_t>
    T get(const uint8_t *ram, uint32_t address)
    {
        T v;
        std::memcpy(&v, ram + address, sizeof(v));
        return v;
    }
    inline bool valid(uint32_t a, uint32_t size) { return a >= 0x00100000u && a <= PS2_RAM_SIZE - size; }

    // ---- The game's functions ----------------------------------------------------

    struct Guest
    {
        uint8_t *ram;
        R5900Context *ctx;
        PS2Runtime *runtime;
        uint32_t stack;

        void call(uint32_t function, std::initializer_list<uint64_t> arguments) const
        {
            R5900Context local = *ctx;
            int r = 4;
            for (const uint64_t a : arguments)
                SET_GPR_U64(&local, r++, a);
            sotc_decomp::callGuest(ram, &local, runtime, function, kSpriteReturn, stack);
        }
        void sound(uint32_t which) const { call(kSound, {get(ram, kSounds + which)}); }
    };

    // A font's texture object: +0x20 points to the NTO2 header its name precedes,
    // +0x1C to the start of its module.
    inline uint32_t findTexture(const uint8_t *ram, std::string_view name)
    {
        const std::string_view all(reinterpret_cast<const char *>(ram), PS2_RAM_SIZE);
        for (size_t at = all.find(name); at != std::string_view::npos; at = all.find(name, at + 1))
            for (uint32_t header = static_cast<uint32_t>((at + name.size() + 4u) & ~3u); header < at + 0x40u && valid(header, 0x40u); header += 4u)
            {
                if (std::memcmp(ram + header, "NTO2", 4) != 0)
                    continue;
                for (uint32_t object = 0x00100000u; object < PS2_RAM_SIZE - 0x24u; object += 4u)
                    if (get(ram, object + 0x20u) == header && header - get(ram, object + 0x1Cu) < 0x200u)
                        return object;
            }
        return 0;
    }
    inline bool isTexture(const uint8_t *ram, uint32_t object, std::string_view name)
    {
        if (!valid(object, 0x24u))
            return false;
        const uint32_t header = get(ram, object + 0x20u);
        return valid(header, 0x40u) && std::memcmp(ram + header, "NTO2", 4) == 0 &&
               std::string_view(reinterpret_cast<const char *>(ram + header - 0x30u), 0x30u).find(name) != std::string_view::npos;
    }

    // The Options font of the Brazilian Portuguese disc, by its pixels (FNV-1a).
    inline bool isPortuguese(const uint8_t *ram, uint32_t optionFont)
    {
        constexpr uint32_t kPixels = 256u * 256u / 2u;
        const uint32_t header = get(ram, optionFont + 0x20u), pixels = header + get(ram, header + 0x14u);
        if (!valid(pixels, kPixels))
            return false;
        uint32_t hash = 0x811C9DC5u;
        for (uint32_t i = 0; i < kPixels; ++i)
            hash = (hash ^ ram[pixels + i]) * 0x01000193u;
        return hash == 0x17BC9C72u;
    }

    // ---- Drawing -------------------------------------------------------------------

    // Everything drawn in a frame, by texture: each one is a packet of its own.
    struct Canvas
    {
        struct Piece
        {
            F::Quad quad;
            uint32_t grey;
        };
        std::array<std::vector<Piece>, F::AtlasCount> pieces;
        const F::Font &font;

        void text(std::u32string_view t, float x, float baseline, uint32_t grey, float scale = 1.0f)
        {
            font.layOut(t, x, baseline, scale, [&](const F::Quad &q) { pieces[q.atlas].push_back({q, grey}); });
        }
        // Long text is drawn smaller, then cut, to fit `limit`.
        static constexpr float kSmallest = 0.65f;
        std::u32string cut(std::u32string text, float limit) const
        {
            if (font.width(text) * kSmallest <= limit)
                return text;
            while (!text.empty() && font.width(text + U"...") * kSmallest > limit)
                text.pop_back();
            return text + U"...";
        }
        // Centred on x.
        float centred(std::u32string t, float x, float baseline, uint32_t grey, float limit = 1000.0f)
        {
            t = cut(std::move(t), limit);
            const float width = font.width(t), scale = std::min(1.0f, limit / std::max(width, 1.0f));
            text(t, x - width * scale / 2.0f, baseline, grey, scale);
            return width * scale;
        }
        // A picture of the Options font or of the buttons, at its own size.
        void picture(F::Atlas atlas, float u, float v, float w, float h, float x, float y, uint32_t grey, bool mirror = false)
        {
            F::Quad q{atlas, x, y, x + w, y + h, u, v, u + w, v + h};
            if (mirror)
                std::swap(q.u0, q.u1);
            pieces[atlas].push_back({q, grey});
        }

        void draw(const Guest &g, const std::array<uint32_t, F::AtlasCount> &textures, float opacity) const
        {
            const auto alpha = static_cast<uint64_t>(std::lround(std::clamp(opacity, 0.0f, 1.0f) * 128.0f));
            const auto place = [](float x, float y) {
                const auto fixed = [](float v, float centre) { return static_cast<uint64_t>(std::lround((v - centre + 2048.0f) * 16.0f)) & 0xFFFFu; };
                return fixed(x, 256.0f) | (fixed(y, 224.0f) << 16);
            };
            const auto texel = [](float u, float v) {
                const auto fixed = [](float t) { return static_cast<uint64_t>(std::lround(std::max(t, 0.0f) * 16.0f)) & 0x3FFFu; };
                return fixed(u) | (fixed(v) << 16);
            };
            for (size_t atlas = 0; atlas < pieces.size(); ++atlas)
            {
                // A letter texture is drawn even when it is not needed yet, for
                // a pack to replace it: letters are taken from all of them.
                if (!textures[atlas] || (pieces[atlas].empty() && atlas >= F::LetterAtlases))
                    continue;
                const auto reg = [&](uint64_t number, uint64_t value) { g.call(kReg, {number, value}); };
                g.call(kPushLayer, {kLayer});
                g.call(kRequestTexture, {textures[atlas], 0, 0});
                g.call(kRegBegin, {});
                reg(0x08, 5);                                // CLAMP_1
                reg(0x4A, 0);                                // FBA_1
                reg(0x47, 0x30000);                          // TEST_1: every pixel passes
                reg(0x42, (uint64_t{0x80} << 32) | 0x44);    // ALPHA_1: by the texture's alpha
                reg(0x00, 0x156);                            // PRIM: sprites, textured by UV, blended
                uint32_t grey = ~0u;
                for (const Piece &piece : pieces[atlas])
                {
                    if (piece.grey != grey)
                    {
                        grey = piece.grey;
                        reg(0x01, grey | (grey << 8) | (grey << 16) | (alpha << 24) | (uint64_t{0x3F800000} << 32)); // RGBAQ
                    }
                    const F::Quad &q = piece.quad;
                    reg(0x03, texel(q.u0, q.v0));
                    reg(0x05, place(q.x0, q.y0)); // XYZ2
                    reg(0x03, texel(q.u1, q.v1));
                    reg(0x05, place(q.x1, q.y1));
                }
                if (pieces[atlas].empty())
                {
                    reg(0x01, uint64_t{0x3F800000} << 32);
                    for (int i = 0; i < 2; ++i)
                    {
                        reg(0x03, 0);
                        reg(0x05, place(0.0f, 0.0f));
                    }
                }
                g.call(kRegEnd, {});
                g.call(kPopLayer, {});
            }
        }
    };

    constexpr uint32_t kWhite = 0x80u, kGrey = 0x42u, kDim = 0x26u;
    constexpr float kLabelX = 60.0f, kValueX = 384.0f, kValueWidth = 176.0f, kFirstRow = 74.0f, kRowStep = 24.0f;

    inline std::u32string wide(std::string_view text) { return sotc_title_lettering::decode(text); }

    inline void drawTabs(Canvas &canvas, const State &s, const std::vector<hostmenu::pages::Page> &pages, bool keyboard)
    {
        std::vector<std::u32string> names{s.portuguese ? U"Jogo" : U"Game"};
        for (const auto &page : pages)
            names.push_back(wide(page.title));
        constexpr float kFrom = 72.0f, kTo = 440.0f, kBaseline = 33.0f;
        float total = 0.0f;
        for (const auto &name : names)
            total += canvas.font.width(name);
        const float gap = (kTo - kFrom - total) / static_cast<float>(names.size());
        float x = kFrom + gap / 2.0f;
        for (size_t i = 0; i < names.size(); ++i)
        {
            canvas.text(names[i], x, kBaseline, static_cast<int>(i) == s.tab ? kWhite : kGrey);
            x += canvas.font.width(names[i]) + gap;
        }
        if (keyboard) // the D-pad's keys
        {
            canvas.picture(F::Buttons, 92, 39, 18, 19, 46, 19, kWhite);
            canvas.picture(F::Buttons, 56, 39, 18, 19, 448, 19, kWhite);
        }
        else
        {
            canvas.picture(F::Buttons, 0, 0, 28, 19, 38, 19, kWhite);
            canvas.picture(F::Buttons, 58, 0, 28, 19, 446, 19, kWhite);
        }
    }

    inline void drawValue(Canvas &canvas, const hostmenu::pages::Row &row, float y, bool selected)
    {
        const uint32_t value = !row.enabled ? kDim : kWhite, other = !row.enabled ? kDim : kGrey;
        const std::u32string text = wide(row.value);
        switch (row.kind)
        {
        case Kind::Switch:
            canvas.centred(U"OFF", kValueX - 32.0f, y, row.on ? other : value);
            canvas.centred(U"ON", kValueX + 32.0f, y, row.on ? value : other);
            break;
        case Kind::Slider:
        {
            // The camera speed's bar: eleven steps and the mark under them.
            constexpr float kBar = 108.0f, kLeft = kValueX - 88.0f;
            canvas.picture(F::OptionFont, 2, 167, kBar, 9, kLeft, y - 11.0f, selected ? value : other);
            canvas.picture(F::OptionFont, 205, 153, 10, 7, kLeft - 1.0f + row.place * (kBar - 8.0f), y, value);
            const float width = canvas.font.width(text), scale = std::min(1.0f, 68.0f / std::max(width, 1.0f));
            canvas.text(text, kLeft + kBar + 12.0f, y, value, scale);
            break;
        }
        case Kind::Choice:
        {
            const float half = canvas.centred(text, kValueX, y, value, kValueWidth - 24.0f) / 2.0f;
            if (selected && row.enabled)
            {
                canvas.picture(F::OptionFont, 219, 151, 8, 11, kValueX - half - 13.0f, y - 9.0f, kWhite, true);
                canvas.picture(F::OptionFont, 219, 151, 8, 11, kValueX + half + 5.0f, y - 9.0f, kWhite);
            }
            break;
        }
        case Kind::Action: canvas.centred(text, kValueX, y, value, kValueWidth); break;
        }
    }

    inline void drawPage(Canvas &canvas, const State &s, const hostmenu::pages::Page &page)
    {
        const int first = s.first[s.tab], selected = s.row[s.tab], count = static_cast<int>(page.rows.size());
        const int last = std::min(count, first + kVisibleRows);
        for (int i = first; i < last; ++i)
        {
            const auto &row = page.rows[static_cast<size_t>(i)];
            const float y = kFirstRow + static_cast<float>(i - first) * kRowStep;
            const std::u32string label = wide(row.label);
            const float limit = (row.kind == Kind::Action && row.value.empty() ? 400.0f : 226.0f);
            canvas.text(label, kLabelX, y, !row.enabled ? kDim : i == selected ? kWhite : kGrey, std::min(1.0f, limit / std::max(canvas.font.width(label), 1.0f)));
            if (i == selected)
                canvas.picture(F::OptionFont, 219, 151, 8, 11, kLabelX - 10.0f, y - 9.0f, kWhite);
            drawValue(canvas, row, y, i == selected);
        }
        // More rows above or below.
        const auto more = [&](float y, bool down) {
            F::Quad q{F::OptionFont, 484.0f, y, 494.0f, y + 7.0f, 205, 153, 215, 160};
            if (down)
                std::swap(q.v0, q.v1);
            canvas.pieces[F::OptionFont].push_back({q, kGrey});
        };
        if (first > 0)
            more(kFirstRow - 8.0f, false);
        if (last < count)
            more(kFirstRow + (kVisibleRows - 1) * kRowStep - 4.0f, true);

        constexpr float kHelpScale = 0.8f;
        float y = 352.0f;
        for (const auto &line : canvas.font.wrap(wide(page.rows[static_cast<size_t>(selected)].help), 400.0f / kHelpScale))
        {
            canvas.text(line, kLabelX, y, kGrey, kHelpScale);
            if ((y += 14.0f) > 352.0f + 4 * 14.0f)
                break;
        }
        const auto hint = [&](float u, float x, std::u32string_view text) {
            canvas.picture(F::Buttons, u, 20, 19, 18, x, 405, kWhite);
            canvas.text(text, x + 23.0f, 418.0f, kWhite, 0.9f);
        };
        if (page.rows[static_cast<size_t>(selected)].kind == Kind::Action)
            hint(40, 322, s.portuguese ? U"Confirmar" : U"Confirm");
        else
            hint(40, 330, s.portuguese ? U"Mudar" : U"Change");
        hint(0, 414, s.portuguese ? U"Voltar" : U"Back");
    }

    // ---- The screen ------------------------------------------------------------------

    inline int layerByHash(const uint8_t *ram, uint32_t menu, uint32_t hash)
    {
        const uint32_t layers = get(ram, menu + 0x94u), count = get(ram, menu + 0x98u);
        for (uint32_t i = 0; i < count && i < 32u && valid(layers + i * 0x44u, 0x44u); ++i)
        {
            const uint32_t descriptor = get(ram, layers + i * 0x44u);
            if (valid(descriptor, 8u) && get(ram, descriptor + 4u) == hash)
                return static_cast<int>(i);
        }
        return -1;
    }

    inline bool prepare(State &s, const uint8_t *ram)
    {
        bool moved = false, missing = false;
        for (size_t i = 0; i < s.texture.size(); ++i)
            if (!isTexture(ram, s.texture[i], F::kNames[i]))
            {
                moved = moved || s.texture[i];
                s.texture[i] = 0;
                missing = true;
            }
        // A search reads the whole memory: twice a second at most.
        if (missing && (moved || --s.search < 0))
        {
            s.search = 30;
            for (size_t i = 0; i < s.texture.size(); ++i)
                if (!s.texture[i] && (s.texture[i] = findTexture(ram, F::kNames[i])))
                    moved = true;
        }
        if (!s.texture[F::OptionFont] || !s.texture[F::PauseFont] || !s.texture[F::SaveFont] || !s.texture[F::SavePointFont])
            return false;
        std::array<std::optional<std::vector<F::Letter>>, F::LetterAtlases> replaced;
        const uint32_t version = sotcNativeMenuFonts(moved ? ~0u : s.fontVersion, replaced);
        if (moved || version != s.fontVersion)
        {
            s.fontVersion = version;
            s.restored = true;
            s.portuguese = isPortuguese(ram, s.texture[F::OptionFont]);
            std::array<const std::vector<F::Letter> *, F::LetterAtlases> letters{};
            for (size_t i = 0; i < letters.size(); ++i)
                letters[i] = replaced[i] && !s.portuguese ? &*replaced[i] : nullptr; // find() knows the English words
            s.font = F::Font(s.portuguese, letters);
        }
        return true;
    }

    inline void openTab(State &s, const Guest &g, int tab)
    {
        s.tab = tab;
        s.horizontal = s.vertical = {};
        g.sound(0x14u);
    }

    // The keys of an open page. False when it closes the screen.
    inline bool control(State &s, const Guest &g, const hostmenu::pages::Page &page, uint32_t pressed, uint32_t repeated, int across, int down)
    {
        const int count = static_cast<int>(page.rows.size());
        int &selected = s.row[s.tab], &first = s.first[s.tab];
        if (pressed & (Triangle | Circle))
            return false;
        const int vertical = repeated & Down ? 1 : repeated & Up ? -1 : down;
        if (vertical)
        {
            selected = (selected + vertical + count) % count;
            g.sound(0x14u);
        }
        first = std::clamp(first, std::max(0, selected - kVisibleRows + 1), selected);
        const hostmenu::pages::Row &row = page.rows[static_cast<size_t>(selected)];
        // Only sliders run on while a direction is held.
        const uint32_t sideways = row.kind == Kind::Slider ? repeated : pressed;
        int change = sideways & Right ? 1 : sideways & Left ? -1 : across;
        if (row.kind == Kind::Action)
            change = 0;
        if (pressed & Cross)
            change = 1;
        if (change && row.enabled)
        {
            hostmenu::pages::change(s.tab - 1, selected, change);
            g.sound(row.kind == Kind::Action ? 0u : 0x14u);
        }
        return true;
    }

    inline void frame(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        State &s = state();
        const uint32_t menu = GPR_U32(ctx, 4), block = GPR_U32(ctx, 6), sp = GPR_U32(ctx, 29);
        if (!valid(menu, 0xA4u) || ram[menu + 8u] != 0x21u || !valid(block, 0x20u) || (sp & 15u) || !valid(sp - 0x1000u, 0x1000u))
            return;
        const Guest g{ram, ctx, runtime, sp - 0x40u};
        const uint32_t step = get(ram, block + 0xCu); // 1 opens, 2 runs, 3 closes
        if (step == 1u)
        {
            s.tab = 0;
            s.shown = 0.0f;
            s.horizontal = s.vertical = {};
            s.texture = {}; // looked up again, with the disc's language
            s.search = 0;
        }
        // The last pages stay when the host thread has dropped them.
        if (auto pages = hostmenu::pages::read(s.portuguese))
            s.pages = std::move(pages);
        if (step != 2u && step != 3u)
            return;
        const int top = layerByHash(ram, menu, sotc_option_input::layerHash("OPTION_TOP"));
        // The screen's own sub-pages (position, buttons, progressive scan) have no tabs.
        if (top < 0 || get<int32_t>(ram, menu + 0x9Cu) != top)
        {
            s.shown = 0.0f;
            return;
        }
        const auto showPage = [&](bool shown) { g.call(kShowLayer, {menu, static_cast<uint32_t>(top), shown ? 1u : 0u}); };
        if (!prepare(s, ram) || !s.pages || s.pages->empty())
        {
            if (s.tab && step == 2u)
                showPage(true);
            s.tab = 0;
            s.shown = 0.0f;
            return;
        }
        const auto &pages = s.pages;
        const bool keyboard = desktop_input::prompts().style == desktop_input::PromptStyle::Keyboard;
        s.shown = std::clamp(s.shown + (step == 2u ? 1.0f : -1.0f) / 10.0f, 0.0f, 1.0f);
        if (step == 2u)
        {
            const int before = s.tab;
            uint32_t pressed = get<uint16_t>(ram, kPad + 8u), repeated = get<uint16_t>(ram, kPad + 0x10u) | pressed;
            int tab = (pressed & R1 ? 1 : 0) - (pressed & L1 ? 1 : 0);
            if (keyboard)
            {
                // Q and E are the D-pad's left and right in the game: here they are the tabs' alone.
                tab = (pressed & Right ? 1 : 0) - (pressed & Left ? 1 : 0);
                for (const uint32_t word : {kPad + 8u, kPad + 0x10u})
                {
                    const auto keys = static_cast<uint16_t>(get<uint16_t>(ram, word) & ~(Left | Right));
                    std::memcpy(ram + word, &keys, sizeof(keys));
                }
                pressed &= ~(Left | Right);
                repeated &= ~(Left | Right);
            }
            const auto stick = [&](uint32_t at) {
                const int v = static_cast<int>(ram[kPad + at]) - 128;
                return v <= -64 ? -1 : v >= 64 ? 1 : 0;
            };
            const bool blocked = hostmenu::inputBlocked();
            const int keys = desktop_input::boundCameraHorizontal();
            const int across = s.horizontal.step(blocked || !s.tab ? 0 : keys ? keys : stick(0x54u));
            const int down = s.vertical.step(blocked || !s.tab ? 0 : stick(0x55u));
            if (blocked)
                pressed = repeated = 0u, tab = 0;
            const int count = static_cast<int>(pages->size()) + 1;
            if (tab)
                openTab(s, g, (s.tab + tab + count) % count);
            else if (s.tab && !control(s, g, (*pages)[static_cast<size_t>(s.tab - 1)], pressed, repeated, across, down))
            {
                g.sound(4u);
                g.call(kCallback, {menu, block, 2u, 0u});
            }
            // The game hides its page itself for its own sub-pages: it is only
            // shown again when it was hidden here.
            if (s.tab)
                showPage(false);
            else if (before || s.restored)
                showPage(true);
            s.restored = false;
        }
        if (s.tab) // the original page takes no input while another is open
        {
            std::memcpy(ram + block + 0x14u, ram + kTicks, 4);
            sotc_option_input::cover();
        }
        Canvas canvas{{}, s.font};
        drawTabs(canvas, s, *pages, keyboard);
        if (s.tab)
            drawPage(canvas, s, (*pages)[static_cast<size_t>(s.tab - 1)]);
        canvas.draw(g, s.texture, s.shown);
    }

    inline void hook(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        if (ctx->pc == kState) // not when it is resumed halfway
            frame(ram, ctx, runtime);
        original()(ram, ctx, runtime);
    }

    inline void install(PS2Runtime &runtime)
    {
        const char *on = std::getenv("SOTC_GAME_SETTINGS");
        if ((on && std::strcmp(on, "0") == 0) || !runtime.hasFunction(kState))
            return;
        const auto function = runtime.lookupFunction(kState);
        if (function == hook)
            return;
        original() = function;
        runtime.registerFunction(kState, hook);
    }
}
