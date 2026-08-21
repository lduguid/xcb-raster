/* Mode 2: split-screen parallax. The raster hook sets a different extra
 * hscroll on the top and bottom halves (and a copper bar at the join).
 * Playfield pixels come from world_at() so a large hscroll does not wrap
 * the 328-wide RAM window. Arrows/WASD pan both halves. */

#include "fb.h"
#include "world.h"

static int off_top, off_bot;
static float acc_top, acc_bot;
static int auto_prev = 1;
static int hooked;

static Pixel sample(int x, int y)
{
    return world_at(fb_cam_x() - fb_fine_x() + x, fb_cam_y() - fb_fine_y() + y);
}

static void irq(int y)
{
    int mid = FB_VIEW_H / 2;

    if (y == mid || y == mid - 1) {
        fb_reg_bar(FB_RGB(220, 210, 90));
        return;
    }
    fb_reg_playfield();
    if (y < mid)
        fb_reg_hscroll(off_top);
    else
        fb_reg_hscroll(off_bot);
}

static void tick(float dt)
{
    int step;

    if (!hooked) {
        fb_set_mode(FB_MODE2);
        fb_scanline(irq);
        fb_sample(sample);
        hooked = 1;
    }

    {
        int dir_x = fb_key_down(KEY_RIGHT) - fb_key_down(KEY_LEFT);
        int auto_dir = dir_x ? dir_x : 1;

        if (auto_dir != auto_prev) {
            acc_top = acc_bot = 0;
            auto_prev = auto_dir;
        }
        acc_top += (float)auto_dir * 40.0f * dt;
        acc_bot += (float)auto_dir * 110.0f * dt;
    }
    step = (int)acc_top;
    acc_top -= (float)step;
    off_top += step;
    step = (int)acc_bot;
    acc_bot -= (float)step;
    off_bot += step;

    world_scroll_keys(dt);
    fb_swap();
}

int main(void)
{
    return fb_main(tick);
}
