// Offline Neo Geo stage compiler. Source sheets are sampled at cartridge scale.
// The curb, carriageway, crossings, skyline gaps and signs are native pixel art.
#include "route.h"
#include "objects.h"
#include <png.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;
constexpr int W = SIXTH_BLOCK, H = SIXTH_ROWS * 16, GAP = 96, BASE = 148;
constexpr int BANK = SIXTH_PALETTES / 4;
struct RGB {
    int r = 0, g = 0, b = 0;
    RGB operator+(RGB v) const { return {r + v.r, g + v.g, b + v.b}; }
    RGB operator/(int d) const { return {r / d, g / d, b / d}; }
    RGB operator*(int n) const { return {r * n, g * n, b * n}; }
    int error(RGB v) const {
        int dr = r - v.r, dg = g - v.g, db = b - v.b;
        return 3 * dr * dr + 4 * dg * dg + 2 * db * db;
    }
};
RGB mix(RGB a, RGB b, int t) {
    t = clamp(t, 0, 256);
    return (a * (256 - t) + b * t) / 256;
}
RGB rgb(int c) { return {c >> 16, (c >> 8) & 255, c & 255}; }
unsigned hash32(unsigned v) {
    v ^= v >> 16;
    v *= 0x7feb352d;
    v ^= v >> 15;
    v *= 0x846ca68b;
    return v ^ (v >> 16);
}
int noise(int x, int y, int seed = 0) { return hash32(x * 7931u + y * 3137u + seed * 137u) & 255; }

struct Sheet {
    png_image file{};
    vector<unsigned char> data;
    explicit Sheet(const string &path) {
        file.version = PNG_IMAGE_VERSION;
        if (!png_image_begin_read_from_file(&file, path.c_str())) throw runtime_error(path);
        file.format = PNG_FORMAT_RGB;
        if (path == "art/avenues.png" ? (file.width != 1024 || file.height != 1536)
                                      : (file.width != 1254 || file.height != 1254))
            throw runtime_error("Check atlas bounds");
        data.resize(PNG_IMAGE_SIZE(file));
        if (!png_image_finish_read(&file, nullptr, data.data(), 0, nullptr))
            throw runtime_error(file.message);
    }
    RGB pixel(int x, int y) const {
        auto p = &data[3 * (y * file.width + x)];
        return {p[0], p[1], p[2]};
    }
};
const char *files[] = {"west", "market", "congress", "east"};
const int cuts[][5] = {{0, 334, 661, 981, 1254},
                       {0, 323, 625, 940, 1254},
                       {0, 314, 631, 940, 1254},
                       {0, 350, 677, 976, 1254}};
const char *names[] = {"LAMAR BLVD",  "BOWIE ST",     "WEST AVE",  "RIO GRANDE",
                       "NUECES ST",   "SAN ANTONIO",  "GUADALUPE", "LAVACA ST",
                       "COLORADO ST", "CONGRESS AVE", "BRAZOS ST", "SAN JACINTO",
                       "TRINITY ST",  "NECHES ST",    "RED RIVER", "SABINE ST"};

// 5 by 7 condensed street sign alphabet, one byte per vertical stem.
const unsigned char letters[][5] = {
    {126, 9, 9, 9, 126},   {127, 73, 73, 73, 54}, {62, 65, 65, 65, 34},   {127, 65, 65, 34, 28},
    {127, 73, 73, 73, 65}, {127, 9, 9, 9, 1},     {62, 65, 73, 73, 122},  {127, 8, 8, 8, 127},
    {0, 65, 127, 65, 0},   {32, 64, 65, 63, 1},   {127, 8, 20, 34, 65},   {127, 64, 64, 64, 64},
    {127, 2, 12, 2, 127},  {127, 4, 8, 16, 127},  {62, 65, 65, 65, 62},   {127, 9, 9, 9, 6},
    {62, 65, 81, 33, 94},  {127, 9, 25, 41, 70},  {38, 73, 73, 73, 50},   {1, 1, 127, 1, 1},
    {63, 64, 64, 64, 63},  {31, 32, 64, 32, 31},  {127, 32, 24, 32, 127}, {99, 20, 8, 20, 99},
    {7, 8, 112, 8, 7},     {97, 81, 73, 69, 67},  {62, 73, 73, 73, 50}};
struct Street {
    RGB p[H][W]{};
    int index;
    void rect(int x, int y, int w, int h, int color) {
        for (int j = max(0, y); j < min(H, y + h); j++)
            for (int i = max(0, x); i < min(W, x + w); i++) p[j][i] = rgb(color);
    }
    void sign(int center, int y, string text) {
        int width = 6 * int(text.size()) + 7, l = center - width / 2;
        rect(l - 1, y - 1, width + 2, 16, 0x121128);
        rect(l, y, width, 13, 0xc2e8da);
        rect(l + 1, y + 1, width - 2, 11, 0x04625c);
        rect(l + 1, y + 9, width - 2, 3, 0x044643);
        label(l + 4, y + 3, text, 0xfff8df);
    }
    void label(int x, int y, const string &text, int ink) {
        for (char c : text) {
            if (c != ' ') {
                auto &letter = letters[c == '6' ? 26 : c - 'A'];
                for (int a = 0; a < 5; a++)
                    for (int b = 0; b < 7; b++)
                        if (letter[a] & (1 << b)) p[y + b][x + a] = rgb(ink);
            }
            x += 6;
        }
    }
    void avenue(const Sheet &grid, const Sheet &sheet) {
        // Congress has a single, extra-wide Capitol vista extending west
        // into the end of the Colorado strip. The others use the narrow grid.
        int cell = index == 8 ? 9 : index;
        for (int y = 0; y < BASE + 18; y++)
            for (int x = 0; x < GAP; x++) {
                int sx = cell % 4 * 256 + 2 + x * 251 / GAP,
                    sy = cell / 4 * 384 + 2 + y * 379 / (BASE + 18);
                RGB q = grid.pixel(sx, sy) + grid.pixel(sx + 1, sy) + grid.pixel(sx, sy + 1) +
                        grid.pixel(sx + 1, sy + 1);
                if (index == 9) {
                    int u = 1100 + x * 153 / GAP, v = 2 + y * 308 / (BASE + 18);
                    q = sheet.pixel(u, v) + sheet.pixel(u + 1, v) + sheet.pixel(u, v + 1) +
                        sheet.pixel(u + 1, v + 1);
                }
                p[y][x] = q / 4;
            }
        // Cantilevered street signs keep the view down the avenue open.
        int arm = sixth_pole_x(index);
        rect(arm - 2, 18, 5, 139, 0x100f20);
        rect(arm - 1, 19, 1, 132, 0xb39883);
        rect(arm, 19, 1, 132, 0x4d4e64);
        rect(arm - 4, 142, 9, 12, 0x141323);
        rect(arm - 3, 142, 2, 11, 0x716177);
        rect(arm - 6, 152, 13, 4, 0x141224);
        rect(arm - 5, 152, 11, 1, 0xae8172);
        rect(8, 24, 80, 3, 0x161429);
        rect(8, 24, 80, 1, 0xa58071);
        rect(min(arm, 48), 46, abs(arm - 48), 3, 0x141328);
        rect(47, 23, 3, 28, 0x141328);
        sign(48, 26, index < 9 ? "W 6TH ST" : "E 6TH ST");
        sign(48, 42, names[index]);
        rect(0, 65, GAP, 1, 0x18122a);
        int x = sixth_signal_x(index);
        rect(x - 5, 64, 11, 28, 0x171323);
        rect(x - 4, 65, 9, 26, 0xce6422);
        rect(x - 3, 66, 7, 24, 0x211626);
        for (int k = 0; k < 3; k++) rect(x - 2, 67 + k * 8, 5, 5, 0x402131);
    }
    void road() {
        for (int y = BASE; y < H; y++)
            for (int x = 0; x < W; x++) {
                int wx = x + index * W, d = y - BASE;
                int fleck = noise(wx, y), grain = noise(wx / 3, y, 1);
                int j = clamp(x + (noise(wx / 8, y, index) - 128) * (d / 8 + 1) / 75, 0, W - 1);
                RGB refl = p[BASE - 1 - min(145, d * 2)][j];
                RGB c;
                if (d < 14) {
                    c = mix(rgb(0x413552), rgb(0xb78a88), grain / 5 + 50 - d * 3);
                    if (d == 2 || d == 8 || (wx + 4 - d / 3) % 48 == 0) c = c / 2;
                    if (d == 3 || (wx + 3 - d / 3) % 48 == 0) c = c + rgb(0x20121a);
                    c = mix(c, refl, 66);
                } else if (d < 20) {
                    c = rgb(d == 14 ? 0xdc9c80 : d < 18 ? 0x443048 : 0x150f20);
                    if (x >= 96 && x < 108) c = mix(c, rgb(0xdeb958), 142);
                    if (x % 64 == 1) c = c / 2;
                } else {
                    // Quiet, dark fighting lane. Thin noisy streaks echo the local
                    // neon rather than a single repeated ground tile.
                    c = mix(rgb(0x17132a), rgb(0x49425c), noise(wx / 9, y / 2) / 4 + fleck / 9);
                    int t = (grain > 208 ? 98 : 27) + (d < 27 ? 30 : 0);
                    if (grain < 50) t /= 3;
                    if (d > 55) t = t / 2;
                    c = mix(c, refl, t);
                    if ((d == 63 || d == 64) && (wx + 56) % 192 < 77 && fleck > 26)
                        c = mix(c, rgb(0xffbc5e), 150);
                    if (x > 6 && x < 90 && d > 22 && d < 74 && (d - 23) % 10 < 4 && fleck > 15)
                        c = mix(c, rgb(0xc1b8b1), 136);
                    if ((x == 5 || x == 90) && fleck > 32) c = mix(c, rgb(0xd7b7a6), 120);
                    if (y >= 169 && y < 176 && x >= 121 && x < 165)
                        c = rgb(y == 169 || x % 4 == 0 ? 0x605165 : 0x130d1d);
                    if (fleck > 249) c = mix(c, rgb(0xe79465), 65);
                }
                bool open = x < GAP || (index == 8 && x >= 625);
                if (!open || d >= 18) p[y][x] = c;
            }
        // Cast iron utility lids, broken highlights around the rim.
        for (int x = 0; x < 59; x++)
            for (int y = 0; y < 15; y++) {
                int xx = x - 29, yy = y - 7, r = xx * xx + yy * yy * 16;
                if (r < 837)
                    p[197 + y][375 + x] =
                        rgb(r > 706   ? (y < 7 ? 0x876377 : 0x0e1022)
                            : r > 581 ? 0x201729
                                      : ((x + 2 * y) % 7 < 2 ? 0x393148 : 0x151326));
            }
    }
    // Compile storefront runs from the atlas. Special cuts keep landmarks
    // on their correct hundred blocks even when a sheet spans a junction.
    void run(const Sheet &sheet, int id, int u0, int u1, int x0, int x1, int h = BASE) {
        int row = id % 4, y0 = cuts[id / 4][row] + 2, y1 = cuts[id / 4][row + 1] - 3;
        for (int y = 0; y < h; y++)
            for (int x = x0; x < x1; x++) {
                int left = u0 + (x - x0) * (u1 - u0) / (x1 - x0), top = y0 + y * (y1 - y0) / h;
                RGB q = sheet.pixel(left, top) + sheet.pixel(left + 1, top) +
                        sheet.pixel(left, top + 1) + sheet.pixel(left + 1, top + 1);
                p[y][x] = q / 4;
            }
    }
    void build(const Sheet &sheet, const Sheet &grid, const Sheet &east, int block) {
        index = block;
        switch (block) {
        case 7:
            run(sheet, 7, 0, 1254, GAP, W);
            rect(186, 52, 67, 35, 0x452936);
            label(205, 60, "CHASE", 0xffdf96);
            label(205, 72, "TOWER", 0xffdf96);
            break;
        case 8:
            run(sheet, 8, 0, 866, GAP, 625);
            run(sheet, 8, 866, 1100, 625, W, BASE + 18);
            break;
        case 10:
            run(sheet, 10, 0, 1254, GAP, W);
            rect(136, 88, 101, 13, 0x143126);
            label(142, 91, "THE DEAD RABBIT", 0xffda83);
            break;
        case 11:
            run(east, 12, 944, 1254, GAP, 234);
            run(sheet, 11, 0, 1254, 234, W);
            break;
        case 12:
            run(sheet, 12, 0, 945, GAP, 544);
            run(sheet, 13, 223, 642, 544, W);
            break;
        case 13:
            run(sheet, 13, 0, 223, GAP, 247);
            run(sheet, 13, 642, 1254, 247, W);
            break;
        default:
            run(sheet, block, 0, 1254, GAP, W);
        }
        avenue(grid, sheet);
        road();
    }
};

using Tile = array<RGB, 256>;
using Palette = array<RGB, 15>;
int closest(RGB p, const Palette &pal, int &err) {
    int best = 0;
    err = p.error(pal[0]);
    for (int i = 1; i < 15; i++) {
        int e = p.error(pal[i]);
        if (e < err) {
            best = i;
            err = e;
        }
    }
    return best;
}
int tile_cost(const Tile &t, const Palette &pal) {
    int score = 0;
    for (int i = 0; i < 256; i += 3) {
        int err;
        closest(t[i], pal, err);
        score += err;
    }
    return score;
}
Palette seed(const Tile &t) {
    Palette a{};
    a[0] = t[0];
    array<int, 256> dist;
    dist.fill(1000000);
    for (int i = 1; i < 15; i++) {
        int far = 0;
        for (int j = 0; j < 256; j++) {
            dist[j] = min(dist[j], t[j].error(a[i - 1]));
            if (dist[j] > dist[far]) far = j;
        }
        a[i] = t[far];
    }
    return a;
}
// Fit a shared palette bank to each district. Minimize colour error in
// whole tiles, since every SCB1 entry can address only one palette.
struct District {
    vector<Tile> tiles;
    vector<int> assignment;
    array<Palette, BANK> palettes;
    void add(const Street &street) {
        for (int x = 0; x < W; x += 16)
            for (int y = 0; y < H; y += 16) {
                Tile tile;
                for (int j = 0; j < 256; j++) tile[j] = street.p[y + j / 16][x + j % 16];
                tiles.push_back(tile);
            }
    }
    void train() {
        vector<int> cost(tiles.size(), 100000000);
        assignment.resize(tiles.size());
        for (auto &pal : palettes) {
            int farthest = max_element(cost.begin(), cost.end()) - cost.begin();
            pal = seed(tiles[farthest]);
            for (size_t i = 0; i < tiles.size(); i++)
                cost[i] = min(cost[i], tile_cost(tiles[i], pal));
        }
        for (int pass = 0; pass < 5; pass++) {
            RGB sum[BANK][15]{};
            int count[BANK][15]{};
            for (size_t i = 0; i < tiles.size(); i++) {
                int best = 0, low = 100000000;
                for (int j = 0; j < BANK; j++) {
                    int score = tile_cost(tiles[i], palettes[j]);
                    if (score < low) {
                        low = score;
                        best = j;
                    }
                }
                assignment[i] = best;
                for (RGB p : tiles[i]) {
                    int e, pen = closest(p, palettes[best], e);
                    sum[best][pen] = sum[best][pen] + p;
                    count[best][pen]++;
                }
            }
            for (int i = 0; i < BANK; i++)
                for (int j = 0; j < 15; j++)
                    if (count[i][j]) palettes[i][j] = sum[i][j] / count[i][j];
        }
    }
};
void word(ostream &out, unsigned n) {
    out.put(n >> 8);
    out.put(n & 255);
}
unsigned color(RGB p) {
    int r = (p.r * 31 + 127) / 255, g = (p.g * 31 + 127) / 255, b = (p.b * 31 + 127) / 255;
    return ((r & 1) << 14) | ((g & 1) << 13) | ((b & 1) << 12) | ((r >> 1) << 8) | ((g >> 1) << 4) |
           (b >> 1);
}
struct Chips {
    ofstream odd{"build/c1.bin", ios::binary}, even{"build/c2.bin", ios::binary};
    ofstream map{"build/map.bin", ios::binary}, pals{"build/palettes.bin", ios::binary};
    int next = 4, animated = 0;
    using Pens = array<unsigned char, 256>;
    void write_pens(int id, const Pens &pixels) {
        if (id >= 16384) throw runtime_error("C-ROM overflow");
        odd.seekp(id * 64);
        even.seekp(id * 64);
        for (int half : {8, 0})
            for (int y = 0; y < 16; y++) {
                unsigned plane[4]{};
                for (int x = 0; x < 8; x++) {
                    int pen = pixels[16 * y + half + x];
                    for (int bit = 0; bit < 4; bit++) plane[bit] |= ((pen >> bit) & 1) << x;
                }
                odd.put(plane[0]);
                odd.put(plane[1]);
                even.put(plane[2]);
                even.put(plane[3]);
            }
    }
    void write_tile(int id, const Tile &t, const Palette &pal) {
        if (id >= SIGNAL_TILE) throw runtime_error("Street overlaps signal tiles");
        Pens pixels{};
        int err;
        for (int i = 0; i < 256; ++i) pixels[i] = 1 + closest(t[i], pal, err);
        write_pens(id, pixels);
    }
    void signals() {
        for (int lamp = 0; lamp < 3; lamp++) {
            Pens pixels{};
            for (int y = -3; y <= 3; y++)
                for (int x = -3; x <= 3; x++) {
                    int r = x * x + y * y;
                    if (r <= 10)
                        pixels[16 * (7 + y) + 7 + x] = 1 + 3 * lamp +
                                                       (r > 5             ? 0
                                                        : r < 3 && y <= 0 ? 2
                                                                          : 1);
                }
            write_pens(SIGNAL_TILE + lamp, pixels);
        }
        // A miniature pedestrian signal with a shaded metal lip and LED face.
        const unsigned walk[] = {24, 24, 0, 28, 58, 89, 24, 20, 36, 34, 99};
        const unsigned hand[] = {8, 42, 122, 127, 127, 63, 95, 127, 62, 28, 28};
        for (int tile = WALK_TILE; tile <= DIGIT_TILE + 9; ++tile) {
            Pens p{};
            for (int y = 0; y < 16; y++)
                for (int x = 1; x < 15; x++)
                    p[y * 16 + x] = y == 0               ? 15
                                    : x == 1 || y == 1   ? 14
                                    : y == 15 || x == 14 ? 13
                                                         : 12;
            if (tile < DIGIT_TILE) {
                for (int y = 0; y < 11; y++)
                    for (int x = 0; x < 7; x++)
                        if ((tile == WALK_TILE ? walk : hand)[y] & (64 >> x))
                            p[(y + 3) * 16 + x + 5] = tile == WALK_TILE ? 10 : 11;
            } else {
                const unsigned digits[][5] = {{62, 65, 65, 65, 62},  {0, 66, 127, 64, 0},
                                              {98, 81, 73, 73, 70},  {34, 65, 73, 73, 54},
                                              {24, 20, 18, 127, 16}, {39, 69, 69, 69, 57},
                                              {60, 74, 73, 73, 48},  {1, 113, 9, 5, 3},
                                              {54, 73, 73, 73, 54},  {6, 73, 73, 41, 30}};
                for (int y = 0; y < 7; y++)
                    for (int x = 0; x < 5; x++)
                        if (digits[tile - DIGIT_TILE][x] & (1 << y)) p[(y + 5) * 16 + x + 6] = 5;
            }
            write_pens(tile, p);
        }
    }
    void encode(const District &d, int bank) {
        for (const Palette &pal : d.palettes) {
            word(pals, 0);
            for (RGB c : pal) word(pals, color(c));
        }
        // Put animated four-tile groups first to enforce hardware alignment.
        int start = next = (next + 3) & ~3;
        vector<int> ids(d.tiles.size());
        for (size_t i = 0; i < d.tiles.size(); i++) {
            int y = i % SIXTH_ROWS, x = (i / SIXTH_ROWS) % (W / 16);
            if ((y == 11 || y == 12) && x >= 6 && (x < 23 || x > 27)) {
                ids[i] = next;
                animated++;
                for (int f = 0; f < 4; f++) {
                    Tile t = d.tiles[i];
                    for (int j = 0; j < 256; j++) {
                        int u = j % 16, v = j / 16;
                        if (y == 11 && v == 0 && x < 11) continue;
                        int delta = (noise(v / 2, x, f) >> 6) - 1;
                        int pos = 16 * v + clamp(u + delta, 0, 15);
                        t[j] = mix(t[j], d.tiles[i][pos], 130);
                    }
                    write_tile(next++, t, d.palettes[d.assignment[i]]);
                }
            }
        }
        int stop = next;
        for (size_t i = 0; i < d.tiles.size(); i++) {
            int k = d.assignment[i];
            if (!ids[i]) {
                write_tile(next, d.tiles[i], d.palettes[k]);
                ids[i] = next++;
            }
            word(map, ids[i]);
            word(map, ((SIXTH_FIRST_PAL + bank * BANK + k) << 8) |
                          (ids[i] >= start && ids[i] < stop ? 4 : 0));
        }
    }
    void finish() {
        if (next < 16384) {
            odd.seekp(1048575);
            odd.put(0);
            even.seekp(1048575);
            even.put(0);
        }
        if (!odd || !even || !map || !pals) throw runtime_error("Failed ROM write");
        printf("%d tiles, %d animated locations, %d palettes, %d pixels\n", next, animated,
               SIXTH_PALETTES, SIXTH_WIDTH);
    }
};
#ifndef SIXTH_ASSET_LIBRARY
int main() {
    Chips chips;
    Sheet grid("art/avenues.png"), east("art/east.png");
    for (int i = 0; i < 4; i++) {
        Sheet sheet(string("art/") + files[i] + ".png");
        District district;
        for (int j = 0; j < 4; j++) {
            Street street;
            street.build(sheet, grid, east, 4 * i + j);
            district.add(street);
        }
        district.train();
        chips.encode(district, i);
    }
    chips.signals();
    chips.finish();
}
#endif
