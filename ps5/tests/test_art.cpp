// Boxshelf PS5 - host tests of the box art cuts (art_codec.c) and the spine layout (cover_loader.hpp).
// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/cover_loader.hpp"
#include "art_codec.h"

#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "../third_party/stb/stb_image.h"
#define STBI_WRITE_NO_STDIO
#include "../third_party/stb/stb_image_write.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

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

static void append(void *user, void *data, int size)
{
    static_cast<std::string *>(user)->append(static_cast<const char *>(data), static_cast<std::size_t>(size));
}

struct Decoded
{
    int w = 0, h = 0;
    std::vector<unsigned char> rgb;
    const unsigned char *at(int x, int y) const
    {
        return rgb.data() + (static_cast<std::size_t>(y) * w + x) * 3;
    }
};

static Decoded decode(const std::string &jpeg)
{
    Decoded d;
    int n = 0;
    unsigned char *p = stbi_load_from_memory(reinterpret_cast<const unsigned char *>(jpeg.data()),
                                             static_cast<int>(jpeg.size()), &d.w, &d.h, &n, 3);
    if (p)
    {
        d.rgb.assign(p, p + static_cast<std::size_t>(d.w) * d.h * 3);
        stbi_image_free(p);
    }
    return d;
}

static bool near(const unsigned char *px, int r, int g, int b)
{
    return std::abs(px[0] - r) < 24 && std::abs(px[1] - g) < 24 && std::abs(px[2] - b) < 24;
}

// A made-up full cover scan, back | spine | front (main.js CASE gc: front .711, spine .074 of the height): the back
// green, the spine red with a white stripe across its middle (outside the windows the folds are looked for in: a
// strong line inside them would win, in Boxshelf too), the front blue.
static void test_wrap()
{
    const int H = 1000, F = 711, S = 78, W = 2 * F + S;
    std::vector<unsigned char> rgb(static_cast<std::size_t>(W) * H * 3);
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
        {
            unsigned char *p = &rgb[(static_cast<std::size_t>(y) * W + x) * 3];
            if (x < F)
                p[0] = 30, p[1] = 160, p[2] = 60;
            else if (x < F + S)
                p[0] = 200, p[1] = 20, p[2] = 30;
            else
                p[0] = 20, p[1] = 40, p[2] = 200;
            if (x >= F + S / 2 - 5 && x < F + S / 2 + 5)
                p[0] = p[1] = p[2] = 255;
        }
    std::string png;
    CHECK(stbi_write_png_to_func(append, &png, W, H, 3, rgb.data(), W * 3) != 0);
    const auto *bytes = reinterpret_cast<const unsigned char *>(png.data());
    std::string back, spine;
    const int got = art_wrap_to_jpeg(bytes, png.size(), .711f, .074f, 1200, append, &back, 1024, append, &spine);
    CHECK(got == 3);
    const Decoded b = decode(back), s = decode(spine);
    // the back: about a front wide, full height, green only
    CHECK(b.h == H && b.w > F - 20 && b.w <= F);
    CHECK(b.w > 0 && near(b.at(b.w / 2, H / 2), 30, 160, 60) && near(b.at(b.w - 2, H / 2), 30, 160, 60));
    // the spine: just inside its folds, red at both sides with the stripe in the middle, no green or blue
    CHECK(s.h == H && s.w > S - 10 && s.w <= S);
    CHECK(s.w > 0 && near(s.at(2, H / 2), 200, 20, 30) && near(s.at(s.w - 3, H / 2), 200, 20, 30));
    CHECK(s.w > 0 && near(s.at(s.w / 2, H / 2), 255, 255, 255));
    // only the part asked for
    std::string back2;
    CHECK(art_wrap_to_jpeg(bytes, png.size(), .711f, .074f, 1200, append, &back2, 0, nullptr, nullptr) == 1);
    std::string only_back;
    CHECK(art_back_to_jpeg(bytes, png.size(), .711f, .074f, 1200, append, &only_back) == 1 && !only_back.empty());
    // not a wrap (taller than wide): nothing
    std::string png2, none;
    std::vector<unsigned char> tall(100 * 300 * 3, 128);
    CHECK(stbi_write_png_to_func(append, &png2, 100, 300, 3, tall.data(), 300) != 0);
    CHECK(art_wrap_to_jpeg(reinterpret_cast<const unsigned char *>(png2.data()), png2.size(), .711f, .074f, 1200,
                           append, &none, 1024, append, &none) == 0);
    // a spine scan must stand upright and narrow: the tall 100 x 300 picture is not one, a 30 x 300 strip is
    CHECK(art_spine_to_jpeg(reinterpret_cast<const unsigned char *>(png2.data()), png2.size(), 1024, append, &none) == 0);
    std::string png3, strip;
    std::vector<unsigned char> narrow(30 * 300 * 3, 90);
    CHECK(stbi_write_png_to_func(append, &png3, 30, 300, 3, narrow.data(), 90) != 0);
    CHECK(art_spine_to_jpeg(reinterpret_cast<const unsigned char *>(png3.data()), png3.size(), 1024, append, &strip) == 1);
}

// The spine atlas lays a spine along its row: the picture's top at x = 0, its front (right) edge at y = 0.
static void test_turn_spine()
{
    const int w = 3, h = 5; // a picture 3 wide, 5 tall: pixel value = 10 * row + column
    std::uint32_t in[w * h], out[w * h];
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
            in[y * w + x] = static_cast<std::uint32_t>(10 * y + x);
    boxshelf::app::turn_spine(in, w, h, out); // out: 5 wide, 3 tall
    CHECK(out[0] == 2);                // top-left: the picture's top row, right column
    CHECK(out[4] == 42);               // top-right: the bottom row, right column
    CHECK(out[2 * h + 0] == 0);        // bottom-left: the top row, left column (the back edge)
    CHECK(out[1 * h + 3] == 31);       // row 3, middle column
}

int main()
{
    test_wrap();
    test_turn_spine();
    std::printf("art tests: %d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
