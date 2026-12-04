// Boxshelf PS5 - the owner's choices, kept in the app's own folder (/download0/boxshelf/settings.json).
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string>
#include <utility>
#include <vector>

namespace boxshelf::app
{
struct Settings
{
    std::string language; // "en", "pt", "es"; empty: the console's language
    bool backs = true;    // download the backs of the boxes too (Menu → Box art backs)
    std::string sort = "az";    // app.js ui.sort: "az", "recent" (last played), "most" (most played)
    std::string filter = "all"; // app.js ui.filter: "all", "fav", "played", "unplayed"
    // app.js save() / openInto "last": the shelf (system key) and game (id) the app was left on, opened there again
    std::string last_shelf, last_game;
    // Games put on another shelf from the menu: game id -> Boxshelf system key ("sw", "n64"...)
    std::vector<std::pair<std::string, std::string>> moves;
    // Favourites (hold Triangle; app.js ui.favorites) and play history (app.js HIST: last start, how many starts)
    std::vector<std::string> favorites;
    // Games hidden from every shelf (app.js ui.hidden: Details → Hide; Settings → Hidden games brings them back)
    std::vector<std::string> hidden;
    struct Played
    {
        std::string id;
        long long last = 0; // unix seconds
        int count = 0;
        long long ms = 0; // time played (app.js HIST ms)
    };
    std::vector<Played> history;
    // The game started last, until the console says it closed (its time goes into history then). Kept on disk so a
    // restart of the app still finishes it.
    struct Session
    {
        std::string id, app; // the game, and the title id the console runs for it (the game's or its emulator's)
        long long start = 0; // unix seconds
    };
    Session session;
    void add_time(const std::string &game_id, long long ms);

    bool is_favorite(const std::string &game_id) const;
    bool toggle_favorite(const std::string &game_id); // true when it is a favourite now
    void played(const std::string &game_id, long long when);
    const Played *history_of(const std::string &game_id) const;

    const std::string *moved_to(const std::string &game_id) const;
    void set_move(const std::string &game_id, const std::string &system_key); // empty key: back to its own shelf

    std::string to_json() const;
    static Settings from_json(const std::string &json);
};

std::string settings_path();
Settings load_settings();
bool save_settings(const Settings &settings);
} // namespace boxshelf::app
