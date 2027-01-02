#pragma once
// The settings menu's pages for the game's own Options screen
// (game/overrides/sotc_game_settings.h): the same rows, values and saving as
// the F1 menu, as text. The host thread reads and changes the settings; the
// game thread gets a copy and leaves its changes in a queue.
//
// Apart from runtime/host_menu.h because that header is an input of the
// compiled game code, and changing it would make every player recompile.
#include <memory>
#include <string>
#include <vector>

namespace hostmenu::pages
{
    enum class Kind
    {
        Switch,
        Choice,
        Slider,
        Action
    };
    struct Row
    {
        std::string label, value, help;
        Kind kind = Kind::Choice;
        float place = 0.0f; // a slider's, from 0 to 1
        bool on = false;    // a switch's
        bool enabled = true;
    };
    struct Page
    {
        std::string title;
        std::vector<Row> rows;
    };

    // The pages as they are now. Call it on every frame they are shown; null
    // until the host thread has seen the first call.
    std::shared_ptr<const std::vector<Page>> read(bool portuguese);
    // Changes a row by +1 or -1.
    void change(int page, int row, int direction);
}
