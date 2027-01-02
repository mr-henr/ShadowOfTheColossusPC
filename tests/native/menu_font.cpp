// The letters of the settings in the game's Options screen, without the game:
// every character of the menu can be written in both languages, the recipes
// stay inside their textures, and a replaced font's letters are found in a
// synthetic picture that has the known words at other places.
#include "../../game/overrides/sotc_menu_font.h"

#include <cmath>
#include <cstdio>
#include <map>

namespace F = sotc_menu_font;

namespace
{
    int failures = 0;
    void check(bool ok, const char *what)
    {
        if (!ok)
        {
            ++failures;
            std::fprintf(stderr, "FAIL: %s\n", what);
        }
    }
    std::u32string wide(std::string_view text) { return sotc_title_lettering::decode(text); }

    bool inside(const F::Font &font, std::u32string_view text)
    {
        bool ok = true;
        font.layOut(text, 0.0f, 0.0f, 1.0f, [&](const F::Quad &q) {
            const float side = F::kSide[q.atlas];
            for (const float v : {q.u0, q.v0, q.u1, q.v1})
                ok = ok && v >= 0.0f && v <= side;
            ok = ok && q.x1 > q.x0 && q.y1 > q.y0;
        });
        return ok;
    }

    // Each word's letters as solid blocks, in the widths of the original ones.
    struct Picture
    {
        static constexpr int kScale = 2, kSide = 256 * kScale;
        std::vector<uint8_t> rgba = std::vector<uint8_t>(size_t{kSide} * kSide * 4, 0);
        std::map<char, std::vector<float>> places;
        void letter(char c, float x, float width, int top)
        {
            places[c].push_back(x);
            for (int py = (top + 1) * kScale; py < (top + 10) * kScale; ++py)
                for (int px = static_cast<int>(x * kScale); px < static_cast<int>((x + width) * kScale); ++px)
                    for (int i = 0; i < 4; ++i)
                        rgba[(static_cast<size_t>(py) * kSide + static_cast<size_t>(px)) * 4 + static_cast<size_t>(i)] = i == 3 ? 128 : 255;
        }
    };
}

int main()
{
    const std::u32string english = wide("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.,;:/()-'!?");
    // The Portuguese texts have no apostrophe, and neither do its textures.
    std::u32string portuguese = english + wide("áàâãéêíóôõúçÁÉÍÓÚÂÊÔÃÕÇ");
    portuguese.erase(portuguese.find(U'\''), 1);
    for (const bool pt : {false, true})
    {
        const F::Font font(pt);
        const std::u32string &all = pt ? portuguese : english;
        for (const char32_t c : all)
            if (!font.glyph(c))
            {
                std::fprintf(stderr, "no U+%04X in %s\n", static_cast<unsigned>(c), pt ? "Portuguese" : "English");
                check(false, "every character can be written");
            }
        check(inside(font, all), "the pieces stay inside their textures");

        float width = 0.0f;
        for (const char32_t c : all)
            width += font.glyph(c)->width;
        check(std::abs(font.width(all) - width) < 0.01f, "a text is as wide as its letters");

        const auto lines = font.wrap(wide("Sets this whole page at once, texture size included."), 120.0f);
        check(lines.size() > 1, "a long text is broken");
        std::u32string joined;
        for (const auto &line : lines)
        {
            check(font.width(line) <= 120.0f, "no line is wider than the limit");
            joined += (joined.empty() ? U"" : U" ") + line;
        }
        check(joined == wide("Sets this whole page at once, texture size included."), "no word is lost");
        check(font.wrap(U"", 100.0f).size() == 1, "an empty text is one line");
    }

    std::map<char32_t, float> widths;
    for (const F::Letter &l : F::kLetters)
        widths[l.c] = l.x1 - l.x0;
    Picture picture;
    for (const F::Phrase &phrase : F::kPhrases)
    {
        if (phrase.atlas != F::OptionFont)
            continue;
        float x = static_cast<float>(phrase.from) + 5.0f; // not where the original has them
        for (const char c : phrase.text)
        {
            if (c == ' ')
            {
                x += 5.0f;
                continue;
            }
            const auto known = widths.find(static_cast<unsigned char>(c));
            const float width = known == widths.end() ? 4.0f : known->second - 1.0f;
            picture.letter(c, x, width, phrase.top);
            x += width + 1.0f;
        }
        check(x < static_cast<float>(phrase.to), "the synthetic phrase fits");
    }
    const std::vector<F::Letter> found = F::find(F::OptionFont, picture.rgba.data(), Picture::kSide, Picture::kSide);
    check(found.size() > 30, "the replacement's letters are found");
    for (const F::Letter &l : found)
    {
        bool known = false;
        for (const float x : picture.places[static_cast<char>(l.c)])
            known = known || std::abs(x - l.x0) <= 0.5f;
        check(known, "a letter is found where the picture has it");
        check(l.atlas == F::OptionFont, "in its own texture");
    }
    const std::vector<uint8_t> blank(picture.rgba.size(), 0);
    check(F::find(F::OptionFont, blank.data(), Picture::kSide, Picture::kSide).empty(), "a blank picture has no letters");
    check(F::find(F::OptionFont, nullptr, 256, 256).empty(), "no picture, no letters");
    check(F::find(F::OptionFont, blank.data(), 64, 64).empty(), "a picture smaller than the original is left alone");

    // A replaced texture's letters come before the other textures' originals.
    std::array<const std::vector<F::Letter> *, F::LetterAtlases> replaced{};
    replaced[F::OptionFont] = &found;
    const F::Font mixed(false, replaced);
    for (const char32_t c : english)
        check(mixed.glyph(c) != nullptr, "every character can be written with one font replaced");
    const F::Glyph *g = mixed.glyph(U'A');
    check(g && g->quads[0].atlas == F::OptionFont, "the replacement's letter is used");

    const std::vector<F::Letter> none;
    replaced.fill(&none);
    check(F::Font(false, replaced).glyph(U'z') != nullptr, "a letter that was not found keeps the original's place");

    if (failures)
        return 1;
    std::puts("menu font: ok");
    return 0;
}
