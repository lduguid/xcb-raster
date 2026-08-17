#ifndef FB_H
#define FB_H

#include <stdint.h>

/* Pixel harness plus optional raster IRQs (mode 2).
 *
 * Mode 1: fb_put() into a double-buffered bitmap; fb_scroll is C64-style
 * fine/coarse pan. The window shows VIEW at (fine_x, fine_y).
 *
 * Mode 2: same bitmap, but before each visible scanline is emitted a hook
 * runs (like a VIC raster IRQ or Amiga copper WAIT). The hook pokes
 * display registers that persist until changed:
 *   fb_reg_hscroll(x)  extra X fetch offset for this line and those below
 *   fb_reg_bar(color)  solid copper bar for this line and those below
 *   fb_reg_playfield() back to showing the bitmap
 * Registers reset at the start of each frame.
 *
 * fb_sample(), if set, is the playfield fetch (bitmap x, y; may be outside
 * the RAM window). Otherwise compose reads the bitmap with no wrap.
 *
 * fb_overlay(), if set, runs after each scanline is fetched (or barred) so
 * sprites can sit in view space on top of the playfield and copper. */

typedef uint32_t Pixel; /* 0x00RRGGBB */

enum {
    FB_VIEW_W = 320,
    FB_VIEW_H = 200,
    FB_MARGIN = 8
};

enum {
    FB_MODE1 = 1,
    FB_MODE2 = 2
};

#define FB_RGB(r, g, b) ((Pixel)(((r) << 16) | ((g) << 8) | (b)))

int fb_width(void);
int fb_height(void);
int fb_view_width(void);
int fb_view_height(void);
int fb_margin(void);

int fb_fine_x(void);
int fb_fine_y(void);
int fb_cam_x(void);
int fb_cam_y(void);

void fb_put(int x, int y, Pixel color);
void fb_swap(void);

typedef struct {
    int coarse_x;
    int coarse_y;
} FbCoarse;

FbCoarse fb_scroll(int dx, int dy);

void fb_set_mode(int mode);
void fb_scanline(void (*fn)(int y)); /* NULL to disable; used in mode 2 */
void fb_sample(Pixel (*fn)(int x, int y)); /* NULL = bitmap RAM */
void fb_overlay(void (*fn)(int y, Pixel *row)); /* NULL to disable */
void fb_reg_hscroll(int x);
void fb_reg_bar(Pixel color);
void fb_reg_playfield(void);

enum {
    KEY_LEFT = 1,
    KEY_RIGHT,
    KEY_UP,
    KEY_DOWN,
    KEY_ESC,
    KEY_Q
};

int fb_key_down(int key);
int fb_main(void (*tick)(float dt));

#endif
