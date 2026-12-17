#include <cstdio>
#include <cstdint>
#include <cassert>
int main() {
    FILE *source = fopen("build/world/gfx.bin", "rb");
    FILE *lo = fopen("build/world/objects1.bin", "wb");
    FILE *hi = fopen("build/world/objects2.bin", "wb");
    uint8_t tile[128];
    for (unsigned i = 0; i < 16384; ++i) {
        assert(fread(tile, 1, sizeof(tile), source) == sizeof(tile));
        for (int half = 1; half >= 0; half--)
            for (int y = 0; y < 16; y++) {
                auto in = tile + 8 * y + 4 * half;
                unsigned out[4] = {0};
                for (int x = 0; x < 8; x++) {
                    unsigned pen = 0;
                    for (int k = 0; k < 4; k++) pen |= ((in[k] >> (7 - x)) & 1) << k;
                    pen = (pen + 1) & 15;
                    for (int k = 0; k < 4; k++) out[k] |= ((pen >> k) & 1) << x;
                }
                fputc(out[0], lo);
                fputc(out[1], lo);
                fputc(out[2], hi);
                fputc(out[3], hi);
            }
    }
    // Scroll-3 car tiles are 32x32, laid out in whole scanlines.
    for (int chip = 0; chip < 2; chip++) {
        auto car = fopen(chip ? "build/world/car2.bin" : "build/world/car1.bin", "wb");
        for (unsigned i = 0xbb0; i < 0xc00; i++)
            for (int row = 0; row < 2; row++)
                for (int col = 0; col < 2; col++)
                    for (int half = 1; half >= 0; half--)
                        for (int y = 0; y < 16; y++) {
                            fseek(source, i * 512 + (row * 16 + y) * 16 + col * 8 + half * 4,
                                  SEEK_SET);
                            assert(fread(tile, 1, 4, source) == 4);
                            unsigned pair = 0;
                            for (int x = 0; x < 8; x++) {
                                unsigned pen = 0;
                                for (int k = 0; k < 4; k++) pen |= ((tile[k] >> (7 - x)) & 1) << k;
                                pen = ((pen + 1) >> (2 * chip)) & 3;
                                pair |= ((pen & 1) | ((pen & 2) << 7)) << x;
                            }
                            fputc(pair & 255, car);
                            fputc(pair >> 8, car);
                        }
        // Blank cell, then two strips fading out below the score area.
        for (int i = 0; i < 64; i++) fputc(0, car);
        for (int row = 0; row < 2; row++)
            for (int half = 0; half < 2; half++)
                for (int y = 0; y < 16; y++) {
                    int line = row * 16 + y;
                    int pen = line < 22 ? 1 : line < 24 ? 2 : line < 28 ? 3 : 0;
                    int mask = line < 24 ? 255 : line % 2 ? 85 : 170;
                    for (int b = 2 * chip; b < 2 * chip + 2; b++)
                        fputc(pen & (1 << b) ? mask : 0, car);
                }
        fclose(car);
    }
    auto fix = fopen("build/world/fix.bin", "wb");
    const int offsets[4] = {16, 24, 0, 8};
    fseek(source, 0x100000, SEEK_SET);
    for (int i = 0; i < 4096; i++) {
        assert(fread(tile, 1, 64, source) == 64);
        uint8_t packed[32] = {};
        for (int y = 0; y < 8; y++)
            for (int x = 0; x < 8; x++) {
                int pen = 0;
                for (int k = 0; k < 4; k++) pen |= ((tile[8 * y + k] >> (7 - x)) & 1) << k;
                packed[y + offsets[x / 2]] |= ((pen + 1) & 15) << (4 * (x & 1));
            }
        fwrite(packed, 1, 32, fix);
    }
    fclose(fix);
    fclose(lo);
    fclose(hi);
    fclose(source);
}
