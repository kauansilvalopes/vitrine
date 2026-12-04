// Boxshelf PS5 - shelf model. SPDX-License-Identifier: GPL-3.0-or-later
#include "app/shelf.hpp"

#include "app/css.hpp"
#include "app/i18n.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>

namespace boxshelf::app
{
using data::System;

const char *emulator_name(System system)
{
    switch (system)
    {
    case System::ps2:
        return "PS5SX2";
    case System::psx:
        return "SwanStation";
    case System::gc:
    case System::wii:
        return "Porpoise";
    case System::wiiu:
    case System::n3ds:
    case System::nds:
        return "PS5-ECAM";
    case System::sw:
        return "ProsperoEden";
    default:
        return nullptr;
    }
}

namespace
{
Item tile(ItemKind kind, std::string title, std::string_view seed_text, int hue, System system)
{
    Item it;
    it.kind = kind;
    it.title = std::move(title);
    it.seed = title_hash(seed_text);
    it.hue = hue;
    it.system = system;
    return it;
}
} // namespace

Shelf prepare_shelf(const data::Shelf &shelf, bool emulator_installed)
{
    Shelf out;
    out.system = shelf.system;
    out.game_count = static_cast<int>(shelf.games.size());
    const bool console = !data::emulator_app(shelf.system).empty();
    const std::string key(data::style(shelf.system).key);
    // Owner's decision (2026-11-10), a deviation from app.js prepare(): no "Surprise me" and no "Open <emulator>"
    // tile on the console shelves; the emulators are apps on the Others shelf. An empty console shelf keeps
    // "Add games" so it is not blank.
    (void)emulator_installed;
    if (console && out.game_count == 0)
        out.items.push_back(tile(ItemKind::setup, "Add games", "setup" + key, 210, shelf.system));
    for (const auto &g : shelf.games)
    {
        Item it;
        it.kind = ItemKind::game;
        it.title = g.title;
        it.seed = title_hash(g.title);
        it.hue = static_cast<int>(it.seed % 360);
        it.system = g.system;
        it.game = g;
        out.items.push_back(std::move(it));
    }
    return out;
}

void ShelfModel::set(std::vector<Shelf> shelves, int shelf)
{
    shelves_ = std::move(shelves);
    current_ = shelves_.empty() ? 0 : std::max(0, std::min(shelf, shelf_count() - 1));
}

const Item *ShelfModel::item() const
{
    if (shelves_.empty() || cur().items.empty())
        return nullptr;
    return &cur().items[static_cast<std::size_t>(selected())];
}

bool ShelfModel::go(int index)
{
    if (shelves_.empty())
        return false;
    auto &s = shelves_[static_cast<std::size_t>(current_)];
    const int n = static_cast<int>(s.items.size());
    if (n == 0)
        return false;
    index = std::max(0, std::min(n - 1, index));
    if (index == s.selected)
        return false;
    s.selected = index;
    return true;
}

std::vector<std::string> covers_to_drop(const std::vector<std::string> &held, const Shelf &shelf, int selected,
                                        std::size_t keep)
{
    std::vector<std::string> drop;
    if (held.size() <= keep)
        return drop;
    // twice the distance, +1 for a back or spine: at the same distance those go first (only the selected case shows
    // its back), and a game no longer on this shelf goes before everything
    std::vector<std::pair<long, std::string>> far;
    far.reserve(held.size());
    for (const auto &key : held)
    {
        const auto bar = key.find('|');
        const std::string id = key.substr(0, bar);
        long dist = 1L << 20;
        for (std::size_t i = 0; i < shelf.items.size(); ++i)
            if (shelf.items[i].kind == ItemKind::game && shelf.items[i].game.id == id)
            {
                dist = std::labs(static_cast<long>(i) - selected);
                break;
            }
        far.emplace_back(dist * 2 + (bar != std::string::npos ? 1 : 0), key);
    }
    std::sort(far.begin(), far.end(), [](const auto &a, const auto &b) { return a.first != b.first ? a.first > b.first : a.second < b.second; });
    for (std::size_t k = 0; k < far.size() && held.size() - drop.size() > keep; ++k)
        drop.push_back(far[k].second);
    return drop;
}

std::string section_of(const Item &item)
{
    if (item.kind != ItemKind::game)
        return "\xe2\x80\xa2"; // •
    const unsigned char c = item.title.empty() ? 0 : static_cast<unsigned char>(item.title[0]);
    if (std::isalpha(c))
        return std::string(1, static_cast<char>(std::toupper(c)));
    return "#";
}

std::string group_of(const Item &item, std::string_view sort, long long last, long long ms, int starts, long long now)
{
    if (item.kind != ItemKind::game)
        return "\xe2\x80\xa2"; // •
    const auto &in = item.game.info;
    if (sort == "year")
    {
        const std::string y = in.year.substr(0, 4);
        const bool ok = y.size() == 4 && std::all_of(y.begin(), y.end(), [](char c) { return c >= '0' && c <= '9'; });
        return ok ? y : tr("Undated");
    }
    if (sort == "genre")
    {
        std::string g = in.genres.substr(0, in.genres.find(';'));
        while (!g.empty() && g.front() == ' ')
            g.erase(0, 1);
        while (!g.empty() && g.back() == ' ')
            g.pop_back();
        return g.empty() ? tr("Other") : g;
    }
    if (sort == "recent")
    {
        if (last <= 0)
            return tr("Never");
        const double days = static_cast<double>(now - last) / 86400.0;
        return tr(days < 7 ? "This week" : days < 31 ? "This month" : days < 365 ? "This year" : "Earlier");
    }
    if (sort == "most")
    {
        // started but no time counted (the console never said it closed): still played, the shortest band
        const double hrs = static_cast<double>(ms) / 3.6e6;
        if (hrs <= 0.0)
            return starts > 0 ? "< 1 h" : tr("Never");
        return hrs >= 20 ? "20 h +" : hrs >= 5 ? "5\xe2\x80\x93" "20 h" : hrs >= 1 ? "1\xe2\x80\x93" "5 h" : "< 1 h";
    }
    if (sort == "rating")
    {
        if (in.rating.empty())
            return tr("Unrated");
        const double r = std::atof(in.rating.c_str());
        return r >= 4.5 ? "\xe2\x98\x85 4.5+" : r >= 4 ? "\xe2\x98\x85 4+" : r >= 3 ? "\xe2\x98\x85 3+" : "\xe2\x98\x85 < 3";
    }
    return section_of(item);
}

bool ShelfModel::letter(int dir, std::string *label)
{
    return letter(dir, label, section_of);
}

bool ShelfModel::letter(int dir, std::string *label, const std::function<std::string(const Item &)> &section)
{
    if (shelves_.empty())
        return false;
    const auto &items = cur().items;
    std::vector<std::string> names;
    names.reserve(items.size());
    for (const auto &it : items)
        names.push_back(section(it));
    std::vector<int> starts;
    for (int i = 0; i < static_cast<int>(items.size()); ++i)
        if (i == 0 || names[static_cast<std::size_t>(i)] != names[static_cast<std::size_t>(i - 1)])
            starts.push_back(i);
    if (starts.size() < 2)
        return false;
    const int sel = selected(), n = static_cast<int>(starts.size());
    int k = 0;
    for (int j = 0; j < n; ++j)
        if (starts[j] <= sel)
            k = j;
    const int target = dir > 0 ? starts[(k + 1) % n] : starts[sel > starts[k] ? k : (k - 1 + n) % n];
    const bool moved = go(target);
    if (label)
        *label = names[static_cast<std::size_t>(selected())];
    return moved;
}

bool ShelfModel::switch_shelf(int dir)
{
    const int n = shelf_count();
    if (n < 2)
        return false;
    current_ = ((current_ + dir) % n + n) % n;
    return true;
}

float ShelfModel::position() const
{
    if (shelves_.empty())
        return 0.0f;
    const int n = static_cast<int>(cur().items.size());
    return static_cast<float>(selected()) / static_cast<float>(std::max(1, n - 1));
}

bool ShelfModel::set_cover(const std::string &game_id, const std::string &path)
{
    bool found = false; // every copy: a game on Home is also on its own shelf
    for (auto &s : shelves_)
        for (auto &it : s.items)
            if (it.kind == ItemKind::game && it.game.id == game_id)
            {
                auto &g = it.game;
                if (!g.cover_front.empty() && g.cover_front != path)
                    g.cover_fallback = g.cover_front, g.fallback_square = g.cover_square;
                g.cover_front = path;
                g.cover_square = false;
                found = true;
            }
    return found;
}

bool ShelfModel::move_item(const std::string &game_id, data::System to)
{
    const data::System viewed = shelves_.empty() ? data::System::count : cur().system;
    Item moved;
    bool found = false;
    for (std::size_t si = 0; si < shelves_.size() && !found; ++si)
    {
        if (shelves_[si].system == data::System::home)
            continue; // Home holds copies; the caller builds it again
        auto &items = shelves_[si].items;
        for (std::size_t i = 0; i < items.size(); ++i)
            if (items[i].kind == ItemKind::game && items[i].game.id == game_id)
            {
                if (shelves_[si].system == to)
                    return false;
                moved = std::move(items[i]);
                items.erase(items.begin() + static_cast<std::ptrdiff_t>(i));
                auto &s = shelves_[si];
                --s.game_count;
                s.selected = std::max(0, std::min(s.selected, static_cast<int>(s.items.size()) - 1));
                if (s.items.empty())
                    shelves_.erase(shelves_.begin() + static_cast<std::ptrdiff_t>(si));
                found = true;
                break;
            }
    }
    if (!found)
        return false;
    moved.system = to;
    moved.game.system = to;
    auto target = std::find_if(shelves_.begin(), shelves_.end(), [&](const Shelf &s) { return s.system == to; });
    if (target == shelves_.end())
    {
        Shelf s;
        s.system = to;
        target = std::find_if(shelves_.begin(), shelves_.end(),
                              [&](const Shelf &x) { return static_cast<int>(x.system) > static_cast<int>(to); });
        target = shelves_.insert(target, std::move(s));
    }
    auto &items = target->items;
    auto at = std::find_if(items.begin(), items.end(), [&](const Item &x)
                           { return x.kind == ItemKind::game && data::title_less(moved.title, x.title); });
    items.insert(at, std::move(moved));
    ++target->game_count;
    // an "Add games" tile goes once the shelf has a game
    items.erase(std::remove_if(items.begin(), items.end(), [](const Item &x) { return x.kind == ItemKind::setup; }),
                items.end());
    // keep looking at the shelf we were on; when the move emptied it, follow the game
    current_ = -1;
    for (int i = 0; i < shelf_count(); ++i)
        if (shelves_[static_cast<std::size_t>(i)].system == viewed)
            current_ = i;
    if (current_ < 0)
        for (int i = 0; i < shelf_count(); ++i)
            if (shelves_[static_cast<std::size_t>(i)].system == to)
                current_ = i;
    current_ = std::max(0, current_);
    return true;
}

void ShelfModel::set_home(std::vector<Item> items)
{
    const data::System viewed = shelves_.empty() ? data::System::count : cur().system;
    const int viewed_sel = shelves_.empty() ? 0 : cur().selected;
    const bool had = !shelves_.empty() && shelves_.front().system == data::System::home;
    int keep_sel = had ? shelves_.front().selected : 0;
    if (had)
        shelves_.erase(shelves_.begin());
    if (!items.empty())
    {
        Shelf home;
        home.system = data::System::home;
        home.game_count = static_cast<int>(items.size());
        home.items = std::move(items);
        home.selected = std::max(0, std::min(keep_sel, home.game_count - 1));
        shelves_.insert(shelves_.begin(), std::move(home));
    }
    current_ = 0;
    for (int i = 0; i < shelf_count(); ++i)
        if (shelves_[static_cast<std::size_t>(i)].system == viewed)
            current_ = i;
    if (!shelves_.empty() && cur().system == viewed && viewed != data::System::home)
        shelves_[static_cast<std::size_t>(current_)].selected = viewed_sel;
}

std::vector<const Item *> ShelfModel::all_games() const
{
    std::vector<const Item *> out;
    for (const auto &s : shelves_)
        if (s.system != data::System::home)
            for (const auto &it : s.items)
                if (it.kind == ItemKind::game)
                    out.push_back(&it);
    return out;
}

bool ShelfModel::set_back(const std::string &game_id, const std::string &path)
{
    bool found = false;
    for (auto &s : shelves_)
        for (auto &it : s.items)
            if (it.kind == ItemKind::game && it.game.id == game_id)
                it.game.cover_back = path, found = true;
    return found;
}

bool ShelfModel::set_spine(const std::string &game_id, const std::string &path)
{
    bool found = false;
    for (auto &s : shelves_)
        for (auto &it : s.items)
            if (it.kind == ItemKind::game && it.game.id == game_id)
                it.game.cover_spine = path, found = true;
    return found;
}

const Item *ShelfModel::find(const std::string &game_id) const
{
    for (const auto &s : shelves_)
        for (const auto &it : s.items)
            if (it.kind == ItemKind::game && it.game.id == game_id)
                return &it;
    return nullptr;
}

Pose place(int index, int selected, float bw, float bd)
{
    const int d = index - selected, ad = std::abs(d), sg = (d > 0) - (d < 0);
    // Selected game forward with clear space on each side; the rest recede in a tight angled stack.
    if (d == 0)
        return {0.0f, bw * 1.05f, 22.0f};
    return {static_cast<float>(sg) * (bw * 1.22f + static_cast<float>(ad - 1) * (bw * 0.22f + bd * 0.9f)),
            -bw * 0.7f - static_cast<float>(ad) * 6.0f, -static_cast<float>(sg) * 60.0f};
}
} // namespace boxshelf::app
