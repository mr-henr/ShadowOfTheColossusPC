#pragma once
// Text in the letters of the game's own menus, for words the game does not
// have (sotc_game_settings.h). Only recipes live here: which letter sits
// where in which font texture, never a pixel of the game.
//
// The menus' words are prerendered in option_font2_e, pause_font3_e,
// save_font2_us and save_point_font3_us, which are resident on the title and
// in the pause alike. A row of text is drawn letter by letter from those
// textures, so a replaced texture replaces the letters too. The Brazilian
// Portuguese disc the launcher can make keeps the names but has other words
// in them, and its own recipes.
//
// A texture pack keeps the words' places, which the game draws from, but not
// the places of their letters. The letters of a replacement are found in its
// own picture (find()), from the words known to be there.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "sotc_title_lettering.h" // decode(), unaccented()

namespace sotc_menu_font
{
    enum Atlas : uint8_t
    {
        OptionFont,
        PauseFont,
        SaveFont,
        SavePointFont,
        LetterAtlases,
        Numbers = LetterAtlases, // number_set_10x14: larger digits than the letters
        Buttons,                 // button_icon_set
        AtlasCount
    };
    inline constexpr std::array<std::string_view, AtlasCount> kNames{
        "option_font2_e", "pause_font3_e", "save_font2_us", "save_point_font3_us", "number_set_10x14", "button_icon_set"};
    inline constexpr std::array<float, AtlasCount> kSide{256, 256, 256, 256, 64, 128};

    // Texels x0..x1 (exclusive) on the row whose letters stand on `base`:
    // ten texels above it and four below belong to the row.
    struct Letter
    {
        char32_t c;
        uint8_t atlas;
        float x0, x1;
        float base;
    };
    // Found by splitting the textures' phrases at their known text (widths by
    // letter, the cut where the ink is least), then keeping, of every
    // letter's places, the one most like the others.
    inline constexpr Letter kLetters[] = {
        {U'!', 2, 242, 245, 85}, {U'\'', 1, 181, 183, 40}, {U'(', 0, 1, 5, 130}, {U')', 0, 237, 242, 115}, {U',', 2, 170, 173, 40},
        {U'.', 2, 226, 229, 70}, {U'?', 1, 91, 97, 40}, {U'A', 0, 96, 106, 100}, {U'B', 0, 50, 59, 10}, {U'C', 0, 0, 9, 70},
        {U'D', 0, 32, 41, 145}, {U'E', 1, 1, 8, 85}, {U'F', 1, 129, 136, 145}, {U'G', 1, 65, 75, 10}, {U'H', 0, 1, 10, 100},
        {U'I', 0, 106, 108, 40}, {U'J', 0, 142, 149, 85}, {U'K', 2, 32, 41, 55}, {U'L', 0, 1, 8, 145}, {U'M', 0, 1, 12, 40},
        {U'N', 1, 191, 200, 10}, {U'O', 1, 107, 118, 10}, {U'P', 0, 39, 48, 25}, {U'Q', 1, 33, 44, 10}, {U'R', 0, 46, 55, 130},
        {U'S', 0, 55, 63, 70}, {U'T', 1, 209, 218, 85}, {U'U', 0, 194, 204, 145}, {U'V', 0, 179, 188, 100}, {U'W', 1, 0, 13, 55},
        {U'Y', 1, 163, 172, 10}, {U'a', 1, 76, 83, 10}, {U'b', 0, 167, 175, 100}, {U'c', 0, 8, 16, 10}, {U'd', 0, 173, 181, 25},
        {U'e', 0, 231, 238, 40}, {U'f', 1, 35, 41, 85}, {U'g', 0, 169, 176, 145}, {U'h', 1, 154, 163, 145}, {U'i', 1, 219, 221, 85},
        {U'k', 0, 132, 138, 100}, {U'l', 0, 98, 100, 55}, {U'm', 0, 229, 240, 130}, {U'n', 0, 109, 116, 55}, {U'o', 1, 201, 209, 10},
        {U'p', 0, 205, 213, 145}, {U'q', 1, 0, 8, 40}, {U'r', 0, 100, 105, 70}, {U's', 1, 152, 159, 10}, {U't', 0, 187, 192, 10},
        {U'u', 1, 45, 52, 10}, {U'v', 0, 117, 125, 55}, {U'w', 0, 199, 211, 100}, {U'y', 1, 27, 34, 25}, {U'z', 0, 205, 211, 130},
    };
    inline constexpr Letter kLettersPt[] = {
        {U'!', 2, 180, 183, 245}, {U'(', 0, 170, 173, 115}, {U')', 0, 247, 250, 115}, {U',', 2, 100, 103, 146}, {U'.', 2, 136, 139, 55},
        {U'?', 1, 92, 98, 40}, {U'A', 0, 126, 136, 115}, {U'B', 0, 0, 8, 10}, {U'C', 0, 206, 214, 145}, {U'D', 0, 133, 142, 145},
        {U'E', 1, 194, 200, 145}, {U'F', 1, 1, 7, 55}, {U'G', 3, 1, 10, 39}, {U'H', 0, 187, 195, 55}, {U'I', 0, 91, 93, 40},
        {U'J', 1, 88, 92, 10}, {U'K', 2, 238, 246, 245}, {U'L', 1, 63, 69, 115}, {U'M', 0, 155, 167, 25}, {U'N', 0, 64, 73, 55},
        {U'O', 1, 124, 134, 10}, {U'P', 0, 1, 8, 25}, {U'Q', 3, 175, 185, 112}, {U'R', 1, 71, 79, 160}, {U'S', 1, 180, 187, 10},
        {U'T', 1, 207, 215, 85}, {U'U', 2, 11, 20, 197}, {U'V', 0, 0, 9, 55}, {U'X', 1, 207, 214, 40}, {U'Y', 2, 54, 63, 10},
        {U'Z', 0, 197, 204, 130}, {U'a', 0, 48, 55, 70}, {U'b', 0, 14, 21, 55}, {U'c', 1, 20, 26, 55}, {U'd', 0, 61, 68, 40},
        {U'e', 0, 49, 56, 40}, {U'f', 2, 31, 36, 146}, {U'g', 0, 62, 69, 25}, {U'h', 1, 27, 34, 55}, {U'i', 0, 239, 241, 70},
        {U'j', 1, 47, 50, 40}, {U'l', 0, 18, 20, 25}, {U'm', 0, 219, 230, 40}, {U'n', 0, 143, 149, 25}, {U'o', 0, 49, 57, 55},
        {U'p', 1, 23, 30, 100}, {U'q', 0, 15, 22, 145}, {U'r', 0, 30, 34, 25}, {U's', 0, 141, 147, 190}, {U't', 0, 26, 31, 40},
        {U'u', 0, 190, 197, 70}, {U'v', 0, 99, 106, 25}, {U'w', 2, 41, 52, 180}, {U'x', 1, 201, 208, 145}, {U'y', 2, 185, 193, 40},
        {U'z', 0, 171, 177, 190}, {U'Á', 0, 204, 214, 205}, {U'á', 1, 141, 148, 40}, {U'â', 0, 105, 111, 70}, {U'ã', 1, 236, 243, 40},
        {U'ç', 0, 207, 213, 115}, {U'é', 0, 217, 224, 25}, {U'ê', 2, 24, 32, 25}, {U'í', 3, 30, 32, 54}, {U'ó', 2, 164, 172, 100},
        {U'õ', 0, 146, 155, 85},
    };
    // number_set_10x14, the same on both discs; 13 texels tall.
    inline constexpr Letter kNumbers[] = {
        {U'0', Numbers, 0, 10, 13}, {U'1', Numbers, 11, 17, 13}, {U'2', Numbers, 20, 30, 13}, {U'3', Numbers, 30, 40, 13},
        {U'4', Numbers, 40, 50, 13}, {U'5', Numbers, 50, 60, 13}, {U'6', Numbers, 0, 10, 27}, {U'7', Numbers, 11, 19, 27},
        {U'8', Numbers, 20, 30, 27}, {U'9', Numbers, 30, 39, 27}, {U'-', Numbers, 41, 48, 27}, {U':', Numbers, 51, 55, 27},
        {U'/', Numbers, 57, 63, 27},
    };
    inline constexpr float kNumberScale = 10.0f / 13.0f;

    // ---- A replacement's letters ------------------------------------------------

    // The English textures' words by the row of texels they start on; `from`
    // and `to` bound a column. Words the Sad Origami pack wrote with another capital
    // ("reset", "Directional", "Button") are left out: '~' stands for them.
    struct Phrase
    {
        uint8_t atlas, top;
        uint16_t from, to;
        std::string_view text;
    };
    inline constexpr Phrase kPhrases[] = {
        {OptionFont, 0, 0, 256, "Screen Brightness Placement Aspect"},
        {OptionFont, 15, 0, 256, "Ratio Progressive Scan Audio Stereo"},
        {OptionFont, 30, 0, 256, "Mono Vibration Invert Vertical Camera"},
        {OptionFont, 45, 0, 256, "Control Normal Inverted Horizontal ON"},
        {OptionFont, 75, 0, 256, "Button Configuration Jump Action OFF"},
        {OptionFont, 105, 0, 256, "Colossus Change weapons (Forward)"},
        {OptionFont, 120, 0, 256, "(Back) ~ to Default Return zoom"},
        {OptionFont, 135, 0, 256, "Left ~ ~ Right Up Down"},
        {PauseFont, 0, 0, 256, "Item Quit Game Options Yes No"},
        {PauseFont, 30, 0, 256, "quit the game? Shaman's Mask"},
        {PauseFont, 45, 0, 256, "Whistling Arrow Mask of Strength"},
        {PauseFont, 60, 0, 256, "Harpoon of Thunder Mask of Power"},
        {PauseFont, 75, 0, 256, "Eye of the Colossus Mask of the Titans"},
        {PauseFont, 90, 0, 256, "Fruit Tree Map Shaman's Cloak"},
        {PauseFont, 120, 0, 256, "Sword of the Sun Cloth of Desperation"},
        {PauseFont, 135, 0, 256, "Cloak of Deception Flash Arrow"},
        {PauseFont, 150, 0, 256, "Queen's Sword"},
        {SaveFont, 15, 0, 256, "No memory card (PS2) inserted in"},
        {SaveFont, 30, 0, 256, "Checking Do not remove , controller,"},
        {SaveFont, 45, 0, 256, "or # KB reset/switch off the console."},
        {SaveFont, 60, 0, 256, "save Insufficient free space on in ."},
        {SaveFont, 75, 0, 256, "data. Shadow of the Colossus failed!"},
        {SaveFont, 90, 0, 256, "requires of free space to Memory"},
        {SaveFont, 105, 0, 256, "error! Please check and try again."},
        {SaveFont, 120, 0, 256, "is unformatted. ? complete."},
        {SaveFont, 135, 0, 256, "Formatting or Format Would you like"},
        {SaveFont, 150, 0, 256, "to overwrite 's Saving Save failed!"},
        {SaveFont, 165, 0, 256, "Check please complete. Continue"},
        {SavePointFont, 0, 0, 127, "Shrine of Worship"},
        {SavePointFont, 0, 127, 256, "New file"},
        {SavePointFont, 15, 0, 127, "Dried Marsh"},
        {SavePointFont, 15, 127, 256, "Desert Fortress"},
        {SavePointFont, 30, 0, 127, "Stone Arch Gorge"},
        {SavePointFont, 30, 127, 256, "Northern Span"},
        {SavePointFont, 44, 0, 127, "Western Plain"},
        {SavePointFont, 44, 127, 256, "Stone Bridge Cliff"},
        {SavePointFont, 59, 0, 127, "Half-moon Canyon"},
        {SavePointFont, 59, 127, 256, "Western Cape"},
        {SavePointFont, 73, 0, 127, "Arch Bridge Plain"},
        {SavePointFont, 73, 127, 256, "Blasted Lands"},
        {SavePointFont, 88, 0, 127, "Autumn Forest"},
        {SavePointFont, 88, 127, 256, "Valley Plain"},
        {SavePointFont, 102, 0, 127, "Green Cape"},
        {SavePointFont, 102, 127, 256, "The Broken Seal"},
        {SavePointFont, 117, 0, 127, "Umbral Glade"},
        {SavePointFont, 117, 127, 256, "Eastern Bluff"},
        {SavePointFont, 132, 0, 127, "Southwestern Cape"},
        {SavePointFont, 132, 127, 256, "Southern Plain"},
        {SavePointFont, 146, 0, 127, "Ravine Entrance"},
        {SavePointFont, 146, 127, 256, "Lair to the West"},
        {SavePointFont, 160, 0, 127, "Cliff Path"},
        {SavePointFont, 160, 127, 256, "Round Stone Hill"},
        {SavePointFont, 175, 127, 256, "Lair on the Mesa"},
        {SavePointFont, 190, 0, 127, "Misty Falls"},
    };

    // The letters of a picture (RGBA, any size) that replaces `atlas`. Empty
    // when its words are not where the original has them.
    inline std::vector<Letter> find(Atlas atlas, const uint8_t *rgba, uint32_t width, uint32_t height)
    {
        std::vector<Letter> found;
        if (!rgba || width < 256 || height < 256)
            return found;
        const float scale = static_cast<float>(width) / 256.0f, down = static_cast<float>(height) / 256.0f;
        unsigned most = 1;
        for (size_t i = 0; i < size_t{width} * height; ++i)
            most = std::max<unsigned>(most, rgba[i * 4 + 3]);
        const auto original = [](char32_t c) -> float {
            for (const Letter &l : kLetters)
                if (l.c == c)
                    return l.x1 - l.x0;
            return 0.0f;
        };
        struct Run // of columns with ink, in texels of the original
        {
            float from, to, bottom;
        };
        // Touching letters part at the stricter measure of ink.
        for (const unsigned percent : {48u, 70u})
            for (const Phrase &phrase : kPhrases)
            {
                if (phrase.atlas != atlas)
                    continue;
                const uint32_t top = static_cast<uint32_t>(phrase.top * down), bottom = std::min(height, static_cast<uint32_t>((phrase.top + 15) * down));
                const uint32_t from = static_cast<uint32_t>(phrase.from * scale), end = static_cast<uint32_t>(phrase.to * scale);
                std::vector<Run> runs;
                bool inside = false;
                for (uint32_t x = from; x < end; ++x)
                {
                    uint32_t last = 0; // the lowest row with ink, from 1
                    for (uint32_t y = top; y < bottom; ++y)
                    {
                        const uint8_t *p = rgba + (size_t{y} * width + x) * 4;
                        if (std::max({p[0], p[1], p[2]}) * p[3] * 2u > 255u * most * percent / 100u)
                            last = y + 1;
                    }
                    if (last && !inside)
                        runs.push_back({static_cast<float>(x) / scale, 0.0f, 0.0f});
                    if (last)
                    {
                        runs.back().to = static_cast<float>(x + 1) / scale;
                        runs.back().bottom = std::max(runs.back().bottom, static_cast<float>(last) / down);
                    }
                    inside = last != 0;
                }
                // The widest gaps part the words.
                std::vector<std::string_view> words;
                for (size_t at = 0; at < phrase.text.size();)
                {
                    const size_t space = std::min(phrase.text.find(' ', at), phrase.text.size());
                    words.push_back(phrase.text.substr(at, space - at));
                    at = space + 1;
                }
                if (runs.size() < words.size())
                    continue;
                std::vector<size_t> cuts(runs.size() - 1);
                for (size_t i = 0; i < cuts.size(); ++i)
                    cuts[i] = i + 1;
                std::stable_sort(cuts.begin(), cuts.end(), [&](size_t a, size_t b) {
                    return runs[a].from - runs[a - 1].to > runs[b].from - runs[b - 1].to;
                });
                cuts.resize(words.size() - 1);
                std::sort(cuts.begin(), cuts.end());
                cuts.push_back(runs.size());
                size_t first = 0;
                for (size_t w = 0; w < words.size(); first = cuts[w], ++w)
                {
                    const std::string_view word = words[w];
                    const size_t count = cuts[w] - first;
                    // Letters that touch make one run: then only the ends are known.
                    std::vector<std::pair<size_t, size_t>> pairs; // letter, run
                    if (count == word.size())
                        for (size_t i = 0; i < count; ++i)
                            pairs.push_back({i, first + i});
                    else if (count > 1)
                        pairs = {{0, first}, {word.size() - 1, first + count - 1}};
                    // The row the word stands on: the lowest ink of the letters that do.
                    std::vector<float> bases;
                    const auto stands = [](char c) { return std::string_view("gjpqyQ,;()'-").find(c) == std::string_view::npos; };
                    for (const auto &[i, run] : pairs)
                        if (stands(word[i]))
                            bases.push_back(runs[run].bottom - 1.0f);
                    std::sort(bases.begin(), bases.end());
                    const float nominal = phrase.top + 10.0f;
                    float base = bases.empty() ? nominal : bases[(bases.size() - 1) / 2];
                    if (std::abs(base - nominal) > 3.0f)
                        base = nominal;
                    for (const auto &[i, run] : pairs)
                    {
                        const char32_t c = static_cast<unsigned char>(word[i]);
                        const float expected = original(c), is = runs[run].to - runs[run].from;
                        if (expected > 0.0f && is < expected * 1.35f + 1.0f && is > expected * 0.5f - 1.0f)
                            found.push_back({c, atlas, runs[run].from, runs[run].to, base});
                    }
                }
            }
        // Of a letter's places, the one of middle width.
        std::stable_sort(found.begin(), found.end(), [](const Letter &a, const Letter &b) {
            return a.c != b.c ? a.c < b.c : a.x1 - a.x0 < b.x1 - b.x0;
        });
        std::vector<Letter> kept;
        for (size_t i = 0, n; i < found.size(); i += n)
        {
            for (n = 1; i + n < found.size() && found[i + n].c == found[i].c;)
                ++n;
            kept.push_back(found[i + n / 2]);
        }
        return kept;
    }

    // ---- A font -----------------------------------------------------------------

    // A piece of a texture, placed from the pen on the baseline (y down).
    struct Quad
    {
        uint8_t atlas;
        float x0, y0, x1, y1, u0, v0, u1, v1;
    };
    struct Glyph
    {
        char32_t c;
        std::vector<Quad> quads;
        float width; // with the gap to the next letter
    };
    inline constexpr float kSpace = 5.0f, kGap = 1.0f;
    inline constexpr float kAbove = 10.0f, kBelow = 4.0f;

    class Font
    {
    public:
        // `replaced`: for each letter texture, its replacement's letters, or null while the original is shown.
        explicit Font(bool portuguese = false, const std::array<const std::vector<Letter> *, LetterAtlases> &replaced = {})
        {
            const auto add = [&](const Letter &l) {
                if (!find(l.c))
                    glyphs_.push_back({l.c, {quad(l)}, l.x1 - l.x0 + kGap});
            };
            const auto originals = [&](const auto &letters) {
                for (const Letter &l : letters)
                    if (!replaced[l.atlas])
                        add(l);
                // What a replacement's words did not give: it may sit where the original has it.
                for (const Letter &l : letters)
                    if (!glyph(l.c))
                        add(l);
            };
            for (const auto *letters : replaced)
                if (letters)
                    for (const Letter &l : *letters)
                        add(l);
            if (portuguese)
                originals(kLettersPt);
            else
                originals(kLetters);
            for (const Letter &l : kNumbers)
                glyphs_.push_back({l.c, {number(l)}, (l.x1 - l.x0) * kNumberScale + kGap});
            cross(U'x', U'v', 7.0f);
            cross(U'X', U'V', 10.0f);
            if (const Glyph *comma = find(U','), *stop = find(U'.'); comma && stop && !find(U';'))
            {
                Quad over = stop->quads[0];
                over.y0 -= 5.0f;
                over.y1 -= 5.0f;
                const Glyph semicolon{U';', {comma->quads[0], over}, comma->width};
                glyphs_.push_back(semicolon);
            }
            accent(U'à', U'a', U'á', true);
            accent(U'ú', U'u', U'ó', false);
            accent(U'ô', U'o', U'ê', false);
        }

        // The glyph drawn for a character: itself, then without its accent,
        // then in the other case. Null for what the game's letters cannot write.
        const Glyph *glyph(char32_t c) const
        {
            if (const Glyph *g = find(c))
                return g;
            const char32_t plain = sotc_title_lettering::unaccented(c);
            if (const Glyph *g = plain != c ? find(plain) : nullptr)
                return g;
            if ((plain >= U'a' && plain <= U'z') || (plain >= U'A' && plain <= U'Z'))
                return find(plain ^ 0x20);
            return nullptr;
        }

        float width(std::u32string_view text) const
        {
            float w = 0.0f;
            for (const char32_t c : text)
                if (const Glyph *g = glyph(c))
                    w += g->width;
                else if (c == U' ' || c == U'_')
                    w += kSpace;
            return w;
        }

        // Lines no wider than `limit`, broken at spaces.
        std::vector<std::u32string> wrap(std::u32string_view text, float limit) const
        {
            std::vector<std::u32string> lines(1);
            for (size_t at = 0; at < text.size();)
            {
                const size_t space = std::min(text.find(U' ', at), text.size());
                const std::u32string word(text.substr(at, space - at));
                if (!lines.back().empty() && width(lines.back()) + kSpace + width(word) > limit)
                    lines.emplace_back();
                if (!lines.back().empty())
                    lines.back() += U' ';
                lines.back() += word;
                at = space + 1;
            }
            return lines;
        }

        // Calls emit(quad) for each piece of the text, in screen units.
        template <class Emit>
        void layOut(std::u32string_view text, float x, float baseline, float scale, Emit &&emit) const
        {
            for (const char32_t c : text)
            {
                const Glyph *g = glyph(c);
                if (!g)
                {
                    x += c == U' ' || c == U'_' ? kSpace * scale : 0.0f;
                    continue;
                }
                for (Quad q : g->quads)
                {
                    q.x0 = x + q.x0 * scale;
                    q.x1 = x + q.x1 * scale;
                    q.y0 = baseline + q.y0 * scale;
                    q.y1 = baseline + q.y1 * scale;
                    emit(q);
                }
                x += g->width * scale;
            }
        }

    private:
        static Quad quad(const Letter &l)
        {
            return {l.atlas, 0.0f, -kAbove, l.x1 - l.x0, kBelow, l.x0, l.base - kAbove, l.x1, l.base + kBelow};
        }
        static Quad number(const Letter &l)
        {
            return {l.atlas, 0.0f, 1.0f - 13.0f * kNumberScale, (l.x1 - l.x0) * kNumberScale, 1.0f, l.x0, l.base - 12.0f, l.x1, l.base + 1.0f};
        }
        const Glyph *find(char32_t c) const
        {
            for (const Glyph &g : glyphs_)
                if (g.c == c)
                    return &g;
            return nullptr;
        }
        // The English textures have no x: a small v over a small v upside down.
        void cross(char32_t c, char32_t from, float height)
        {
            const Glyph *v = find(from);
            if (find(c) || !v)
                return;
            Quad over = v->quads[0], under = over;
            const float base = over.v0 + kAbove + 1.0f; // `base` is the last row with ink
            over.v0 = under.v1 = base - height;
            over.v1 = under.v0 = base;
            std::swap(under.u0, under.u1);
            over.y0 = 1.0f - height;
            over.y1 = 1.5f - height / 2.0f;
            under.y0 = 0.5f - height / 2.0f;
            under.y1 = 1.0f;
            glyphs_.push_back({c, {over, under}, v->width});
        }
        // A letter under the accent of another, mirrored for a grave.
        void accent(char32_t c, char32_t plain, char32_t donor, bool mirror)
        {
            const Glyph *letter = find(plain), *mark = find(donor);
            if (find(c) || !letter || !mark)
                return;
            constexpr float kTop = 7.5f; // above the small letters
            Quad body = letter->quads[0], over = mark->quads[0];
            body.v0 += kAbove - kTop;
            body.y0 = -kTop;
            over.v1 = over.v0 + kAbove - kTop;
            over.y1 = -kTop;
            if (mirror)
                std::swap(over.u0, over.u1);
            const float shift = ((body.x1 - body.x0) - (over.x1 - over.x0)) / 2.0f;
            over.x0 += shift;
            over.x1 += shift;
            glyphs_.push_back({c, {body, over}, letter->width});
        }

        std::vector<Glyph> glyphs_;
    };
}
