// Boxshelf PS5 - host unit tests for the shelf model (src/app/shelf, src/app/css). SPDX-License-Identifier: GPL-3.0-or-later
#include "app/clock.hpp"
#include "app/css.hpp"
#include "app/i18n.hpp"
#include "app/settings.hpp"
#include "app/shelf.hpp"
#include "core/input.hpp"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace boxshelf;
using namespace boxshelf::app;
using data::System;

static int failures = 0, checks = 0;
#define CHECK(cond)                                                                                                    \
    do                                                                                                                 \
    {                                                                                                                  \
        ++checks;                                                                                                      \
        if (!(cond))                                                                                                   \
        {                                                                                                              \
            ++failures;                                                                                                \
            std::fprintf(stderr, "%s:%d: CHECK(%s) failed\n", __FILE__, __LINE__, #cond);                              \
        }                                                                                                              \
    } while (0)
#define NEAR(a, b) CHECK(std::fabs((a) - (b)) < 1e-3f)

static data::Shelf shelf_of(System s, std::initializer_list<const char *> titles)
{
    data::Shelf out{s, {}};
    for (const char *t : titles)
    {
        data::Game g;
        g.system = s;
        g.title = t;
        g.path = std::string("/r/") + t;
        out.games.push_back(g);
    }
    return out;
}

static void test_place()
{
    // app.js place(): selected x 0, z bw*1.05, ry 22; others x = sg*(bw*1.22+(ad-1)*(bw*.22+bd*.9)), z = -bw*.7-ad*6, ry -sg*60
    const float bw = 300, bd = 30;
    const Pose s = place(5, 5, bw, bd);
    NEAR(s.x, 0.0f);
    NEAR(s.z, 315.0f);
    NEAR(s.ry_deg, 22.0f);
    const Pose r1 = place(6, 5, bw, bd), r3 = place(8, 5, bw, bd), l2 = place(3, 5, bw, bd);
    NEAR(r1.x, 366.0f);
    NEAR(r1.z, -216.0f);
    NEAR(r1.ry_deg, -60.0f);
    NEAR(r3.x, 366.0f + 2 * (66.0f + 27.0f));
    NEAR(r3.z, -228.0f);
    NEAR(l2.x, -(366.0f + 93.0f));
    NEAR(l2.ry_deg, 60.0f);
}

static void test_prepare()
{
    // owner's decision: only the games on a console shelf (no Surprise me, no Open <emulator>)
    const Shelf gc = prepare_shelf(shelf_of(System::gc, {"Alpha", "Beta"}), true);
    CHECK(gc.items.size() == 2);
    CHECK(gc.items[0].kind == ItemKind::game && gc.items[0].title == "Alpha");
    CHECK(gc.game_count == 2);
    const Shelf one = prepare_shelf(shelf_of(System::ps2, {"Solo"}), false);
    CHECK(one.items.size() == 1 && one.items[0].kind == ItemKind::game);
    // empty console shelf: [Add games]
    const Shelf none = prepare_shelf(shelf_of(System::nds, {}), true);
    CHECK(none.items.size() == 1 && none.items[0].kind == ItemKind::setup && none.items[0].hue == 210);
    // a game's hue is covers.js hash(title) % 360
    CHECK(gc.items[0].hue == static_cast<int>(title_hash("Alpha") % 360));
    // the PS5 shelf (no emulator) gets no tiles
    const Shelf ps5 = prepare_shelf(shelf_of(System::ps5, {"A", "B", "C"}), true);
    CHECK(ps5.items.size() == 3);
}

static void test_model()
{
    std::vector<Shelf> shelves;
    shelves.push_back(prepare_shelf(shelf_of(System::gc, {"Apple", "Avocado", "Banana", "Cherry", "2 Fast"}), true));
    shelves.push_back(prepare_shelf(shelf_of(System::wii, {"Wii One", "Wii Two"}), false));
    ShelfModel m;
    m.set(shelves);
    CHECK(m.current() == 0 && m.selected() == 0);
    CHECK(!m.go(0));
    CHECK(m.step(1) && m.selected() == 1);
    CHECK(!m.go(-5) || m.selected() == 0);
    CHECK(m.go(100) && m.selected() == 4); // clamped to the last item
    // sections: [A A] [B] [C] [#]  (digits "#")
    m.go(0);
    std::string label;
    CHECK(m.letter(1, &label) && m.selected() == 2 && label == "B");
    CHECK(m.letter(1, &label) && m.selected() == 3 && label == "C");
    m.go(3);                                                  // in "C"
    CHECK(m.letter(-1, &label) && m.selected() == 2);         // previous section's start
    m.go(1);                                                  // second "A"
    CHECK(m.letter(-1, &label) && m.selected() == 0);         // back to the start of its own section
    m.go(4);
    CHECK(m.letter(1, &label) && m.selected() == 0 && label == "A"); // wraps to the start
    // each shelf keeps its own place; switching wraps
    m.go(3);
    CHECK(m.switch_shelf(1) && m.current() == 1 && m.selected() == 0);
    CHECK(m.switch_shelf(1) && m.current() == 0 && m.selected() == 3);
    CHECK(m.switch_shelf(-1) && m.current() == 1);
    NEAR(m.position(), 0.0f);
    m.go(1); // [Wii One, Wii Two]
    NEAR(m.position(), 1.0f);
}

static void test_css()
{
    // hsl(220, 55%, 22%) = rgb(25, 41, 87) (rounded)
    const auto c = hsl(220, 55, 22);
    CHECK(std::lround(c.r * 255) == 25 && std::lround(c.g * 255) == 46 && std::lround(c.b * 255) == 87);
    CHECK(std::fabs(hsl(-140, 55, 22).r - c.r) < 1e-5f); // hue wraps like CSS
    // FNV-1a over UTF-16: ASCII equals the byte hash; a non-BMP character counts as two units
    CHECK(title_hash("") == 2166136261u);
    CHECK(title_hash("a") == ((2166136261u ^ 'a') * 16777619u));
    CHECK(title_hash("\xc3\xa9") == ((2166136261u ^ 0xe9u) * 16777619u)); // é = U+00E9, one unit
    std::uint32_t h = 2166136261u;
    h = (h ^ 0xd83cu) * 16777619u;
    h = (h ^ 0xdfaeu) * 16777619u;
    CHECK(title_hash("\xf0\x9f\x8e\xae") == h); // U+1F3AE
    // cubic-bezier(.22,.9,.25,1): ends fixed, monotonic, fast start
    NEAR(kSlide(0.0f), 0.0f);
    NEAR(kSlide(1.0f), 1.0f);
    CHECK(kSlide(0.25f) > 0.6f && kSlide(0.5f) > kSlide(0.25f));
    // Glide: a new target starts from where the value is
    Glide g;
    g.set(0.0f, 0.0, true);
    g.set(100.0f, 1.0);
    NEAR(g.at(1.0), 0.0f);
    NEAR(g.at(1.55), 100.0f);
    const float mid = g.at(1.2);
    g.set(-50.0f, 1.2);
    NEAR(g.at(1.2), mid);
    CHECK(g.moving(1.3) && !g.moving(2.0));
    // natural, case-insensitive order (Boxshelf's scanner collator)
    CHECK(data::title_less("Game 2", "Game 10"));
    CHECK(!data::title_less("Game 10", "Game 2"));
    CHECK(data::title_less("alpha", "Beta"));
    CHECK(data::title_less("Zelda", "zelda 2"));
    CHECK(!data::title_less("abc", "ABC") && !data::title_less("ABC", "abc"));
}

static void test_clock()
{
    // 2026-11-10 13:15 (a Tuesday) = 1794316500 s; 1970-01-01 00:00 was a Thursday; 2024-02-29 a leap Thursday
    set_language(Lang::en);
    CHECK(format_clock(1794316500LL).date == "Tue, Nov 10");
    set_language(Lang::es);
    CHECK(format_clock(1794316500LL).date == "mar, 10 nov");
    set_language(Lang::pt);
    const Clock a = format_clock(1794316500LL);
    CHECK(a.date == "ter., 10 de nov." && a.time == "13:15");
    const Clock b = format_clock(0);
    CHECK(b.date == "qui., 1 de jan." && b.time == "00:00");
    const Clock c = format_clock(1709208000LL); // 2024-02-29 12:00
    CHECK(c.date == "qui., 29 de fev." && c.time == "12:00");
    const Clock d = format_clock(-60); // 1969-12-31 23:59, a Wednesday
    CHECK(d.date == "qua., 31 de dez." && d.time == "23:59");
    set_language(Lang::en);
}

static void test_move()
{
    // the owner's "Move to shelf": a recomp from Others to a new N64 shelf, then to Switch
    auto with_ids = [](data::Shelf s)
    {
        for (auto &g : s.games)
            g.id = std::string(data::style(s.system).key) + ":" + g.title;
        return s;
    };
    std::vector<Shelf> shelves;
    shelves.push_back(prepare_shelf(with_ids(shelf_of(System::sw, {"Mario", "Zelda TotK"})), true));
    shelves.push_back(prepare_shelf(with_ids(shelf_of(System::custom, {"Breath of the Wild", "Ocarina 4k"})), false));
    ShelfModel m;
    m.set(shelves, 1);
    CHECK(m.move_item("custom:Ocarina 4k", System::n64));
    CHECK(m.shelf_count() == 3 && m.shelf(1).system == System::n64 && m.shelf(2).system == System::custom); // N64 before Others
    CHECK(m.cur().system == System::custom && m.cur().game_count == 1);
    CHECK(m.shelf(1).items.size() == 1 && m.shelf(1).items[0].system == System::n64);
    CHECK(!m.move_item("custom:Ocarina 4k", System::n64)); // already there
    CHECK(m.move_item("custom:Breath of the Wild", System::sw));
    // Others emptied and went; the view follows the game
    CHECK(m.shelf_count() == 2 && m.cur().system == System::sw);
    CHECK(m.shelf(0).items.size() == 3 && m.shelf(0).items[0].title == "Breath of the Wild" && m.shelf(0).game_count == 3);
}

static void test_home()
{
    // app.js buildHome(): Home goes in front when it has games, and the view stays on its shelf
    std::vector<Shelf> shelves;
    shelves.push_back(prepare_shelf(shelf_of(System::gc, {"A", "B", "C"}), true));
    shelves.push_back(prepare_shelf(shelf_of(System::ps2, {"X", "Y"}), true));
    ShelfModel m;
    m.set(shelves, 1);
    m.go(1);
    std::vector<Item> home{m.shelf(0).items[2], m.shelf(1).items[0]};
    m.set_home(home);
    CHECK(m.shelf_count() == 3 && m.shelf(0).system == System::home && m.shelf(0).game_count == 2);
    CHECK(m.cur().system == System::ps2 && m.selected() == 1);
    CHECK(m.all_games().size() == 5); // Home's copies are not counted
    m.set_home({});
    CHECK(m.shelf_count() == 2 && m.cur().system == System::ps2 && m.selected() == 1);
}

// settings.cpp keeps its file under the art fetcher's folder; the round trip below never touches the disk
namespace boxshelf::app
{
std::string storage_root()
{
    return "build/tests";
}
bool store_read(const std::string &, std::string &, std::size_t)
{
    return false;
}
bool store_write(const std::string &, const std::string &)
{
    return false;
}
void store_mkdirs(const std::string &)
{
}
} // namespace boxshelf::app

static void test_settings()
{
    Settings s;
    s.hidden = {"gc:a", "ps2:b"};
    s.played("gc:a", 1000);
    s.played("gc:a", 2000);
    s.add_time("gc:a", 90000);
    s.add_time("gc:a", 30000);
    s.add_time("nobody", 5); // never started: nothing to add to
    s.session = {"ps2:b", "PPSA99841", 3000};
    const Settings r = Settings::from_json(s.to_json());
    CHECK(r.hidden.size() == 2 && r.hidden[1] == "ps2:b");
    const auto *h = r.history_of("gc:a");
    CHECK(h && h->count == 2 && h->last == 2000 && h->ms == 120000);
    CHECK(!r.history_of("nobody"));
    CHECK(r.session.id == "ps2:b" && r.session.app == "PPSA99841" && r.session.start == 3000);
    CHECK(r.last_shelf.empty() && r.last_game.empty()); // nowhere yet: nothing written
    s.last_shelf = "psx", s.last_game = "psx:1a2b";
    const Settings at = Settings::from_json(s.to_json());
    CHECK(at.last_shelf == "psx" && at.last_game == "psx:1a2b");
    // an old settings.json (no ms, no session) still reads
    const Settings old = Settings::from_json(R"({"history":{"x":{"last":5,"count":1}}})");
    CHECK(old.history_of("x") && old.history_of("x")->ms == 0 && old.session.id.empty() && old.hidden.empty());
}

// The cover cache keeps the pictures nearest the selection; a back counts at its game's distance (it used to match
// no game and was dropped the frame it arrived, so a flipped case on a big shelf never showed its real back).
static void test_covers_to_drop()
{
    Shelf s{System::ps2, {}, 0, 0};
    for (int i = 0; i < 40; ++i)
    {
        Item it;
        it.game.id = "ps2_" + std::to_string(i);
        s.items.push_back(it);
    }
    std::vector<std::string> held;
    for (int i = 0; i < 33; ++i)
        held.push_back("ps2_" + std::to_string(i));
    held.push_back("ps2_20|back"); // the selected game's back
    auto drop = covers_to_drop(held, s, 20, 32);
    CHECK(drop.size() == 2);
    CHECK(std::find(drop.begin(), drop.end(), "ps2_20|back") == drop.end());
    CHECK(std::find(drop.begin(), drop.end(), "ps2_0") != drop.end()); // the furthest front goes
    // the old selection's back: the furthest front still goes first ...
    held.back() = "ps2_19|back";
    drop = covers_to_drop(held, s, 20, 33);
    CHECK(drop.size() == 1 && drop[0] == "ps2_0");
    // ... and it goes before a front at its own distance; a game off this shelf goes before everything
    drop = covers_to_drop({"ps2_21", "ps2_19|back", "gone_1"}, s, 20, 1);
    CHECK(drop.size() == 2 && drop[0] == "gone_1" && drop[1] == "ps2_19|back"); // off this shelf first, then the back
    CHECK(covers_to_drop(held, s, 20, 100).empty());
}

// app.js groupOf(): the sections L1 / R1 jump between follow the sort.
static void test_group_of()
{
    Item g;
    g.kind = ItemKind::game;
    g.title = "zelda";
    const long long now = 2000000000;
    CHECK(group_of(g, "az", 0, 0, 0, now) == "Z");
    CHECK(group_of(g, "year", 0, 0, 0, now) == "Undated");
    g.game.info.year = "1998-11-21";
    CHECK(group_of(g, "year", 0, 0, 0, now) == "1998");
    CHECK(group_of(g, "genre", 0, 0, 0, now) == "Other");
    g.game.info.genres = "Action; Adventure";
    CHECK(group_of(g, "genre", 0, 0, 0, now) == "Action");
    CHECK(group_of(g, "recent", 0, 0, 0, now) == "Never");
    CHECK(group_of(g, "recent", now - 3 * 86400, 0, 1, now) == "This week");
    CHECK(group_of(g, "recent", now - 20 * 86400, 0, 1, now) == "This month");
    CHECK(group_of(g, "recent", now - 200 * 86400, 0, 1, now) == "This year");
    CHECK(group_of(g, "recent", now - 900 * 86400, 0, 1, now) == "Earlier");
    CHECK(group_of(g, "most", 0, 0, 0, now) == "Never");
    CHECK(group_of(g, "most", now, 0, 2, now) == "< 1 h"); // started, no time counted
    CHECK(group_of(g, "most", now, 6LL * 3600000, 2, now) == "5\xe2\x80\x93" "20 h");
    CHECK(group_of(g, "most", now, 30LL * 3600000, 2, now) == "20 h +");
    CHECK(group_of(g, "rating", 0, 0, 0, now) == "Unrated");
    g.game.info.rating = "4.2";
    CHECK(group_of(g, "rating", 0, 0, 0, now) == "\xe2\x98\x85 4+");
    Item tile;
    tile.kind = ItemKind::setup;
    CHECK(group_of(tile, "year", 0, 0, 0, now) == "\xe2\x80\xa2");
    // the jump follows those sections: [1998 1998] [2001] [Undated]
    Shelf s;
    s.system = System::ps2;
    for (const char *y : {"1998", "1998", "2001", ""})
    {
        Item it = g;
        it.game.info.year = y;
        s.items.push_back(it);
    }
    ShelfModel m;
    m.set({s});
    auto by_year = [&](const Item &it) { return group_of(it, "year", 0, 0, 0, now); };
    std::string label;
    CHECK(m.letter(1, &label, by_year) && m.selected() == 2 && label == "2001");
    CHECK(m.letter(1, &label, by_year) && m.selected() == 3 && label == "Undated");
    CHECK(m.letter(1, &label, by_year) && m.selected() == 0 && label == "1998");
}

// app.js 3716: held left / right on the shelf steps at once, again after 320 ms, then every 110 ms, 75 ms after
// 700 ms, 45 ms after 1400 ms; menus (fast_horizontal off) and up / down keep the plain 350 / 110 ms.
static std::vector<double> held_steps(bool fast, std::uint8_t x, std::uint8_t y)
{
    hui::InputTracker t;
    t.set_fast_horizontal(fast);
    std::vector<double> at;
    for (int f = 0; f <= 150; ++f) // 2.5 s at 60 frames a second
    {
        hui::PadSample p;
        p.connected = true, p.left_x = x, p.left_y = y;
        const std::uint64_t now = static_cast<std::uint64_t>(f) * 16667;
        p.timestamp_us = now;
        if (t.update(std::span<const hui::PadSample>(&p, 1), now).nav != hui::Direction::none)
            at.push_back(static_cast<double>(now) / 1000.0);
    }
    return at;
}

static void test_held_repeat()
{
    const auto fast = held_steps(true, 0, 128); // left
    CHECK(fast.size() > 20 && fast[0] == 0.0);
    CHECK(fast.size() > 2 && fast[1] >= 320.0 && fast[1] < 340.0);
    CHECK(fast.size() > 3 && fast[2] - fast[1] >= 110.0 && fast[2] - fast[1] < 120.0);
    double last_gap = 0.0, mid_gap = 0.0;
    for (std::size_t i = 1; i < fast.size(); ++i)
    {
        if (fast[i] > 1000.0 && fast[i] < 1300.0)
            mid_gap = fast[i] - fast[i - 1];
        last_gap = fast[i] - fast[i - 1];
    }
    CHECK(mid_gap >= 75.0 && mid_gap < 85.0);
    CHECK(last_gap >= 45.0 && last_gap < 51.0);
    const auto menu = held_steps(false, 0, 128);
    CHECK(menu.size() > 3 && menu[1] >= 350.0 && menu.back() - menu[menu.size() - 2] >= 110.0);
    const auto down = held_steps(true, 128, 255); // up / down switch shelves: not sped up
    CHECK(down.size() > 3 && down[1] >= 350.0 && down.back() - down[down.size() - 2] >= 110.0);
    CHECK(fast.size() > menu.size() + 10);
}

int main()
{
    test_held_repeat();
    test_group_of();
    test_covers_to_drop();
    test_settings();
    test_home();
    test_move();
    test_clock();
    test_place();
    test_prepare();
    test_model();
    test_css();
    std::printf("shelf tests: %d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
