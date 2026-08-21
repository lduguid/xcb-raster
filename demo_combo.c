/* Mode 2 combo: split parallax, copper bars, and three bob layers.
 * Top bobs bounce only in the upper half; bottom bobs only in the lower.
 * A few flyers use different shapes and travel the full view, crossing
 * the split and sitting on top of the copper. Arrows/WASD pan both halves. */

#include "bobs.h"
#include "fb.h"
#include "world.h"

enum { TOP_N = 5, BOT_N = 5, FLY_N = 3 };

enum { FLY_RING = 0, FLY_DIAMOND = 1, FLY_PLUS = 2 };

typedef struct {
    float x, y, vx, vy;
    int r;
    int kind;
    Pixel color;
} Flyer;

static Bob top[TOP_N];
static Bob bot[BOT_N];
static Flyer fly[FLY_N];
static int off_top, off_bot;
static float acc_top, acc_bot;
static int auto_prev = 1;
static float bar_t;
static int hooked;

static Pixel sample(int x, int y)
{
    return world_at(fb_cam_x() - fb_fine_x() + x, fb_cam_y() - fb_fine_y() + y);
}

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
    };
    int i, best = 6, bi = 0;
    int mid = FB_VIEW_H / 2;

    for (i = 0; i < 3; i++) {
        int by = 16 + bounce((int)(bar_t * (52 + i * 14) + i * 53), FB_VIEW_H - 32);
        int d = y - by;

        if (d < 0)
            d = -d;
        if (d < best) {
            best = d;
            bi = i;
        }
    }
    if (best < 6) {
        fb_reg_bar(shade(cols[bi], 6 - best, 6));
        return;
    }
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

static void plot(Pixel *row, int x, Pixel c)
{
    if ((unsigned)x < (unsigned)FB_VIEW_W)
        row[x] = c;
}

static void draw_bob_line(const Bob *b, int y, Pixel *row, int y0, int y1)
{
    int cx, cy, r, dy, dx, r2;

    if (y < y0 || y >= y1)
        return;
    cy = (int)(b->y + 0.5f);
    cx = (int)(b->x + 0.5f);
    r = b->r;
    dy = y - cy;
    if (dy < -r || dy > r)
        return;
    r2 = r * r;
    for (dx = -r; dx <= r; dx++) {
        if (dx * dx + dy * dy > r2)
            continue;
        plot(row, cx + dx, b->color);
        if (dx == -r / 2 && dy == -r / 2)
            plot(row, cx + dx, FB_RGB(255, 255, 255));
    }
}

static void draw_fly_line(const Flyer *f, int y, Pixel *row)
{
    int cx = (int)(f->x + 0.5f);
    int cy = (int)(f->y + 0.5f);
    int r = f->r;
    int dy = y - cy;
    int dx, adx, ady, d2, inner, man;

    if (dy < -r || dy > r)
        return;
    ady = dy < 0 ? -dy : dy;
    inner = r - 2;
    if (inner < 1)
        inner = 1;

    for (dx = -r; dx <= r; dx++) {
        adx = dx < 0 ? -dx : dx;
        d2 = dx * dx + dy * dy;
        man = adx + ady;
        switch (f->kind) {
        case FLY_RING:
            if (d2 <= r * r && d2 >= inner * inner)
                plot(row, cx + dx, f->color);
            break;
        case FLY_DIAMOND:
            if (man <= r && man >= inner)
                plot(row, cx + dx, f->color);
            else if (man < inner && adx <= 1 && ady <= 1)
                plot(row, cx + dx, FB_RGB(255, 255, 220));
            break;
        default:
            if (adx <= r && ady <= r && (adx <= 2 || ady <= 2))
                plot(row, cx + dx, f->color);
            if (adx <= 1 && ady <= 1)
                plot(row, cx + dx, FB_RGB(255, 255, 255));
            break;
        }
    }
}

static void overlay(int y, Pixel *row)
{
    int i;
    int mid = FB_VIEW_H / 2;

    for (i = 0; i < TOP_N; i++)
        draw_bob_line(&top[i], y, row, 0, mid);
    for (i = 0; i < BOT_N; i++)
        draw_bob_line(&bot[i], y, row, mid, FB_VIEW_H);
    for (i = 0; i < FLY_N; i++)
        draw_fly_line(&fly[i], y, row);
}

static void fly_init(void)
{
    static const Pixel cols[] = {
        FB_RGB(255, 230, 80),
        FB_RGB(255, 80, 220),
        FB_RGB(80, 255, 255),
    };
    int i;

    for (i = 0; i < FLY_N; i++) {
        fly[i].r = 9 + i;
        fly[i].kind = i;
        fly[i].color = cols[i];
        fly[i].x = (float)(40 + i * 90);
        fly[i].y = (float)(30 + i * 50);
        fly[i].vx = (i == 1) ? -70.0f : 55.0f + i * 12.0f;
        fly[i].vy = (i == 2) ? 48.0f : -62.0f + i * 18.0f;
    }
}

static void fly_update(float dt, float x1, float y1)
{
    int i;

    for (i = 0; i < FLY_N; i++) {
        float r = (float)fly[i].r;

        fly[i].x += fly[i].vx * dt;
        fly[i].y += fly[i].vy * dt;
        if (fly[i].x < r) {
            fly[i].x = r;
            fly[i].vx = -fly[i].vx;
        } else if (fly[i].x > x1 - r) {
            fly[i].x = x1 - r;
            fly[i].vx = -fly[i].vx;
        }
        if (fly[i].y < r) {
            fly[i].y = r;
            fly[i].vy = -fly[i].vy;
        } else if (fly[i].y > y1 - r) {
            fly[i].y = y1 - r;
            fly[i].vy = -fly[i].vy;
        }
    }
}

static void tick(float dt)
{
    float vw = (float)FB_VIEW_W;
    float vh = (float)FB_VIEW_H;
    float mid = (float)(FB_VIEW_H / 2);
    int step, i;

    if (!hooked) {
        fb_set_mode(FB_MODE2);
        fb_scanline(irq);
        fb_sample(sample);
        fb_overlay(overlay);
        bobs_init(top, TOP_N, 0, 0, vw, mid);
        bobs_init(bot, BOT_N, 0, mid, vw, vh);
        for (i = 0; i < TOP_N; i++)
            top[i].color = FB_RGB(255, 90 + i * 20, 70);
        for (i = 0; i < BOT_N; i++)
            bot[i].color = FB_RGB(70, 140 + i * 18, 255 - i * 20);
        fly_init();
        hooked = 1;
    }

    {
        int dir_x = fb_key_down(KEY_RIGHT) - fb_key_down(KEY_LEFT);
        int auto_dir = dir_x ? dir_x : 1;

        /* Extra hscroll follows the camera so left is not fighting a
         * right-only auto-scroll (bottom was +110 idle, so left felt like
         * 30 px/s and right 250). */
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
    bobs_update(top, TOP_N, dt, 0, 0, vw, mid);
    bobs_update(bot, BOT_N, dt, 0, mid, vw, vh);
    fly_update(dt, vw, vh);
    bar_t += dt;
    fb_swap();
}

int main(void)
{
    return fb_main(tick);
}
