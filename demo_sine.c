/* Mode 2: custom 8x8 alphanumeric font, message scrolling right-to-left
 * on a sine wave. Letters sit in view space (overlay) so they do not pan
 * with the playfield. Arrows/WASD still move the background. */

#include "fb.h"
#include "world.h"

#include <string.h>

enum { FONT_W = 8, FONT_H = 8, SCALE = 2, GAP = 2 };
enum { CHAR_W = FONT_W * SCALE, SPACING = CHAR_W + GAP };

static const char msg[] =
    "  ***  HELLO FROM XCB-RASTER  ***  "
    "SINE SCROLLER  ABCDEFGHIJKLMNOPQRSTUVWXYZ  0123456789  "
    "RASTER BARS  SPLIT  BOBS  AND A CUSTOM FONT  ***  ";

/* 8x8, bit 7 is the left pixel. ASCII 32..90 (space through Z). */
static const uint8_t font[59][8] = {
    [' ' - 32] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    ['!' - 32] = {0x18, 0x18, 0x18, 0x18, 0x18, 0x00, 0x18, 0x00},
    ['*' - 32] = {0x00, 0x24, 0x18, 0x7E, 0x18, 0x24, 0x00, 0x00},
    ['-' - 32] = {0x00, 0x00, 0x00, 0x7E, 0x00, 0x00, 0x00, 0x00},
    ['.' - 32] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x18, 0x00},
    ['0' - 32] = {0x3C, 0x66, 0x6E, 0x76, 0x66, 0x66, 0x3C, 0x00},
    ['1' - 32] = {0x18, 0x38, 0x18, 0x18, 0x18, 0x18, 0x7E, 0x00},
    ['2' - 32] = {0x3C, 0x66, 0x06, 0x0C, 0x18, 0x30, 0x7E, 0x00},
    ['3' - 32] = {0x3C, 0x66, 0x06, 0x1C, 0x06, 0x66, 0x3C, 0x00},
    ['4' - 32] = {0x0C, 0x1C, 0x3C, 0x6C, 0x7E, 0x0C, 0x0C, 0x00},
    ['5' - 32] = {0x7E, 0x60, 0x7C, 0x06, 0x06, 0x66, 0x3C, 0x00},
    ['6' - 32] = {0x1C, 0x30, 0x60, 0x7C, 0x66, 0x66, 0x3C, 0x00},
    ['7' - 32] = {0x7E, 0x06, 0x0C, 0x18, 0x18, 0x18, 0x18, 0x00},
    ['8' - 32] = {0x3C, 0x66, 0x66, 0x3C, 0x66, 0x66, 0x3C, 0x00},
    ['9' - 32] = {0x3C, 0x66, 0x66, 0x3E, 0x06, 0x0C, 0x38, 0x00},
    ['A' - 32] = {0x18, 0x3C, 0x66, 0x66, 0x7E, 0x66, 0x66, 0x00},
    ['B' - 32] = {0x7C, 0x66, 0x66, 0x7C, 0x66, 0x66, 0x7C, 0x00},
    ['C' - 32] = {0x3C, 0x66, 0x60, 0x60, 0x60, 0x66, 0x3C, 0x00},
    ['D' - 32] = {0x78, 0x6C, 0x66, 0x66, 0x66, 0x6C, 0x78, 0x00},
    ['E' - 32] = {0x7E, 0x60, 0x60, 0x7C, 0x60, 0x60, 0x7E, 0x00},
    ['F' - 32] = {0x7E, 0x60, 0x60, 0x7C, 0x60, 0x60, 0x60, 0x00},
    ['G' - 32] = {0x3C, 0x66, 0x60, 0x6E, 0x66, 0x66, 0x3C, 0x00},
    ['H' - 32] = {0x66, 0x66, 0x66, 0x7E, 0x66, 0x66, 0x66, 0x00},
    ['I' - 32] = {0x7E, 0x18, 0x18, 0x18, 0x18, 0x18, 0x7E, 0x00},
    ['J' - 32] = {0x1E, 0x0C, 0x0C, 0x0C, 0x0C, 0x6C, 0x38, 0x00},
    ['K' - 32] = {0x66, 0x6C, 0x78, 0x70, 0x78, 0x6C, 0x66, 0x00},
    ['L' - 32] = {0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x7E, 0x00},
    ['M' - 32] = {0x63, 0x77, 0x7F, 0x6B, 0x63, 0x63, 0x63, 0x00},
    ['N' - 32] = {0x66, 0x76, 0x7E, 0x7E, 0x6E, 0x66, 0x66, 0x00},
    ['O' - 32] = {0x3C, 0x66, 0x66, 0x66, 0x66, 0x66, 0x3C, 0x00},
    ['P' - 32] = {0x7C, 0x66, 0x66, 0x7C, 0x60, 0x60, 0x60, 0x00},
    ['Q' - 32] = {0x3C, 0x66, 0x66, 0x66, 0x6A, 0x6C, 0x36, 0x00},
    ['R' - 32] = {0x7C, 0x66, 0x66, 0x7C, 0x78, 0x6C, 0x66, 0x00},
    ['S' - 32] = {0x3C, 0x66, 0x60, 0x3C, 0x06, 0x66, 0x3C, 0x00},
    ['T' - 32] = {0x7E, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x00},
    ['U' - 32] = {0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x3C, 0x00},
    ['V' - 32] = {0x66, 0x66, 0x66, 0x66, 0x66, 0x3C, 0x18, 0x00},
    ['W' - 32] = {0x63, 0x63, 0x63, 0x6B, 0x7F, 0x77, 0x63, 0x00},
    ['X' - 32] = {0x66, 0x66, 0x3C, 0x18, 0x3C, 0x66, 0x66, 0x00},
    ['Y' - 32] = {0x66, 0x66, 0x66, 0x3C, 0x18, 0x18, 0x18, 0x00},
    ['Z' - 32] = {0x7E, 0x06, 0x0C, 0x18, 0x30, 0x60, 0x7E, 0x00},
};

static const int8_t wave[256] = {
    0,  1,  1,  2,  3,  3,  4,  4,  5,  6,  6,  7,  8,  8,  9,  9,
    10, 11, 11, 12, 12, 13, 13, 14, 14, 15, 15, 16, 16, 17, 17, 18,
    18, 19, 19, 20, 20, 20, 21, 21, 22, 22, 22, 23, 23, 23, 24, 24,
    24, 24, 24, 25, 25, 25, 25, 25, 26, 26, 26, 26, 26, 26, 26, 26,
    26, 26, 26, 26, 26, 26, 26, 26, 26, 25, 25, 25, 25, 25, 24, 24,
    24, 24, 24, 23, 23, 23, 22, 22, 22, 21, 21, 20, 20, 20, 19, 19,
    18, 18, 17, 17, 16, 16, 15, 15, 14, 14, 13, 13, 12, 12, 11, 11,
    10,  9,  9,  8,  8,  7,  6,  6,  5,  4,  4,  3,  3,  2,  1,  1,
    0, -1, -1, -2, -3, -3, -4, -4, -5, -6, -6, -7, -8, -8, -9, -9,
    -10,-11,-11,-12,-12,-13,-13,-14,-14,-15,-15,-16,-16,-17,-17,-18,
    -18,-19,-19,-20,-20,-20,-21,-21,-22,-22,-22,-23,-23,-23,-24,-24,
    -24,-24,-24,-25,-25,-25,-25,-25,-26,-26,-26,-26,-26,-26,-26,-26,
    -26,-26,-26,-26,-26,-26,-26,-26,-26,-25,-25,-25,-25,-25,-24,-24,
    -24,-24,-24,-23,-23,-23,-22,-22,-22,-21,-21,-20,-20,-20,-19,-19,
    -18,-18,-17,-17,-16,-16,-15,-15,-14,-14,-13,-13,-12,-12,-11,-11,
    -10, -9, -9, -8, -8, -7, -6, -6, -5, -4, -4, -3, -3, -2, -1, -1
};

static int scroll_px;
static float scroll_acc;
static int wave_off;
static float wave_acc;
static int hooked;
static int msg_len;

static Pixel sample(int x, int y)
{
    Pixel c = world_at(fb_cam_x() - fb_fine_x() + x, fb_cam_y() - fb_fine_y() + y);

    return (c >> 1) & 0x007f7f7f;
}

static const uint8_t *glyph(int c)
{
    if (c >= 'a' && c <= 'z')
        c -= 32;
    if (c < 32 || c > 90)
        c = ' ';
    return font[c - 32];
}

static Pixel ink(int px)
{
    int h = (px * 3 + wave_off) & 255;

    if (h < 85)
        return FB_RGB(255, 40 + h * 2, 60);
    if (h < 170)
        return FB_RGB(255 - (h - 85) * 2, 220, 70);
    return FB_RGB(80, 160 + (h - 170), 255);
}

static void overlay(int y, Pixel *row)
{
    int i, fx, fy, sx, s, px, py, x, shift, period, base;
    const uint8_t *g;

    period = msg_len * SPACING;
    if (period < 1)
        return;
    shift = scroll_px % period;
    base = FB_VIEW_H / 2 - (FONT_H * SCALE) / 2;

    for (i = 0; i < msg_len; i++) {
        g = glyph(msg[i]);
        x = i * SPACING - shift;
        if (x + CHAR_W < 0)
            x += period;
        if (x >= FB_VIEW_W || x + CHAR_W < 0)
            continue;
        for (fx = 0; fx < FONT_W; fx++) {
            for (sx = 0; sx < SCALE; sx++) {
                px = x + fx * SCALE + sx;
                if ((unsigned)px >= (unsigned)FB_VIEW_W)
                    continue;
                py = base + wave[(px + wave_off) & 255];
                for (fy = 0; fy < FONT_H; fy++) {
                    if (!(g[fy] & (uint8_t)(0x80 >> fx)))
                        continue;
                    for (s = 0; s < SCALE; s++) {
                        int ly = py + fy * SCALE + s;

                        if (ly + 1 == y)
                            row[px] = FB_RGB(8, 8, 16);
                        if (ly == y)
                            row[px] = ink(px);
                    }
                }
            }
        }
    }
}

static void tick(float dt)
{
    int step;

    if (!hooked) {
        msg_len = (int)strlen(msg);
        fb_set_mode(FB_MODE2);
        fb_sample(sample);
        fb_overlay(overlay);
        hooked = 1;
    }

    scroll_acc += 72.0f * dt;
    step = (int)scroll_acc;
    scroll_acc -= (float)step;
    scroll_px += step;

    wave_acc += 48.0f * dt;
    step = (int)wave_acc;
    wave_acc -= (float)step;
    wave_off += step;

    world_scroll_keys(dt);
    fb_swap();
}

int main(void)
{
    return fb_main(tick);
}
