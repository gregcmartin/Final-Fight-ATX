// Convert the supplied game's static menu art into native transparent C tiles.
#define SIXTH_ASSET_LIBRARY
#include "../tools/tiles.cpp"
int main() {
    ofstream data("build/world/screens.bin", ios::binary);
    ofstream lo("build/world/menu1.bin", ios::binary), hi("build/world/menu2.bin", ios::binary);
    for (string name : {"title", "select03", "select13", "select23", "select01", "select02",
                        "select10", "select12", "select20", "select21"}) {
        string path = "build/world/menus/" + name + ".png";
        png_image f{};
        f.version = PNG_IMAGE_VERSION;
        if (!png_image_begin_read_from_file(&f, path.c_str()) || f.width != 384 || f.height != 224)
            throw runtime_error(path);
        f.format = PNG_FORMAT_RGB;
        vector<unsigned char> img(PNG_IMAGE_SIZE(f));
        if (!png_image_finish_read(&f, nullptr, img.data(), 0, nullptr)) throw runtime_error(path);
        auto pixel = [&](int x, int y) {
            if (x < 0 || x >= 384 || y < 0 || y >= 224) return RGB{};
            auto c = &img[3 * (384 * y + x)];
            return RGB{c[0], c[1], c[2]};
        };
        District d;
        vector<array<bool, 256>> visible;
        for (int u = 0; u < 320; u += 16)
            for (int v = 0; v < 224; v += 16) {
                Tile t;
                array<bool, 256> mask{};
                for (int i = 0; i < 256; i++) {
                    int x = u + i % 16, y = v + i / 16;
                    if (name == "title") {
                        int sx = 6 + x * 372 / 320;
                        int sy = y - 5;
                        t[i] = pixel(sx, sy);
                        if (sy < 172)
                            for (int r = -2; r <= 2; r++)
                                for (int l = -2; l <= 2; l++)
                                    mask[i] = mask[i] || pixel(sx + l, sy + r).error({}) > 0;
                        if (y >= 177) {
                            t[i] = rgb(y == 177 ? 0xb8794a : 0x100c1a);
                            mask[i] = true;
                        }
                    } else {
                        int sx = x + 24 + (x >= 104 ? 8 : 0) + (x >= 216 ? 8 : 0);
                        t[i] = pixel(sx, y);
                        mask[i] = true;
                    }
                }
                d.tiles.push_back(t);
                visible.push_back(mask);
            }
        d.train();
        for (auto pal : d.palettes) {
            word(data, 0);
            for (auto c : pal) word(data, color(c));
        }
        for (unsigned k = 0; k < d.tiles.size(); k++) {
            auto pal = d.palettes[d.assignment[k]];
            word(data, (214 + d.assignment[k]) << 8);
            for (int half : {8, 0})
                for (int y = 0; y < 16; y++) {
                    unsigned planes[4]{};
                    for (int x = 0; x < 8; x++) {
                        int j = y * 16 + half + x, err;
                        int pen = visible[k][j] ? 1 + closest(d.tiles[k][j], pal, err) : 0;
                        for (int bit = 0; bit < 4; bit++) planes[bit] |= ((pen >> bit) & 1) << x;
                    }
                    lo.put(planes[0]);
                    lo.put(planes[1]);
                    hi.put(planes[2]);
                    hi.put(planes[3]);
                }
        }
    }
    return !(data && lo && hi);
}
