/* Mode 2: copper bars. The scanline hook paints moving raster bars; between
 * them the playfield shows through. Arrows/WASD still pan the world. */

#include "fb.h"
#include "world.h"

static float bar_t;
static int hooked;

static Pixel shade(Pixel c, int s, int max)
{
    int r = (int)((c >> 16) & 255) * s / max;
    int g = (int)((c >> 8) & 255) * s / max;
    int b = (int)(c & 255) * s / max;

    return FB_RGB(r, g, b);
}

static int bounce(int p, int span)
{
    int t = p % (span * 2);

    if (t < 0)
        t += span * 2;
    return t < span ? t : span * 2 - t;
}

static void irq(int y)
{
    static const Pixel cols[] = {
        FB_RGB(50, 90, 255),
        FB_RGB(255, 70, 100),
        FB_RGB(40, 220, 110),
        FB_RGB(255, 210, 50),
    };
    int i, best = 8, bi = 0;

    for (i = 0; i < 4; i++) {
        int by = 16 + bounce((int)(bar_t * (60 + i * 16) + i * 41), FB_VIEW_H - 32);
        int d = y - by;

        if (d < 0)
            d = -d;
        if (d < best) {
            best = d;
            bi = i;
        }
    }
    if (best < 8)
        fb_reg_bar(shade(cols[bi], 8 - best, 8));
    else
        fb_reg_playfield();
}

static void tick(float dt)
{
    if (!hooked) {
        fb_set_mode(FB_MODE2);
        fb_scanline(irq);
        hooked = 1;
    }
    bar_t += dt;
    world_scroll_keys(dt);
    world_fill();
    fb_swap();
}

int main(void)
{
    return fb_main(tick);
}
