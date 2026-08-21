# xcb-raster

Same pixel machine as `xcb-pixel` (`fb_put`, 320×200, 8-pixel fine/coarse scroll), plus a **raster IRQ / copper** path.

This is not a VIC-II or Amiga emulator. Per-scanline bars and extra hscroll are a small subset of those tricks so demos share one API.

You still own every pixel. Mode 2 lets you change the display **per scanline**, like a VIC raster interrupt or an Amiga copper WAIT: extra horizontal fetch, a solid bar, or back to the playfield. Sprites can sit in **view space** on top of that.

Include `fb.h`. Linux and Windows.

## Build

```bash
make
./xcb-raster-bars
./xcb-raster-sine
```

Windows: `make -f Makefile.win32 TAG=-mingw` (or `TOOLSET=msvc TAG=-msvc`).

## Mode 1 — just pixels

Same contract as xcb-pixel: `fb_put`, `fb_scroll`, `fb_swap`. `demo.c` is that.

## Mode 2 — a hook on every visible line

```c
static void irq(int y)
{
    if (y == 40)
        fb_reg_bar(FB_RGB(40, 80, 200));
    if (y == 80)
        fb_reg_playfield();
}

static void tick(float dt)
{
    if (!hooked) {
        fb_set_mode(FB_MODE2);
        fb_scanline(irq);
        hooked = 1;
    }
    world_scroll_keys(dt);
    world_fill();
    fb_swap();
}
```

Registers **stick until you change them**, and they reset at the start of each frame. In the hook:

| Call | Effect for this line and those below |
|------|----------------------------------------|
| `fb_reg_hscroll(x)` | Extra X fetch offset |
| `fb_reg_bar(color)` | Solid copper bar |
| `fb_reg_playfield()` | Show the bitmap again |

Optional:

- `fb_sample(fn)` — playfield fetch `(x, y)` instead of RAM (wrap, procedural sky, …).
- `fb_overlay(fn)` — after each scanline is fetched or barred, plot into that view-space row (bobs, a sine scroller that must not pan with the camera).

## What to steal

| Demo | Ideas |
|------|--------|
| `demo.c` | Mode 1 scroll |
| `demo_bobs.c` / `demo_both.c` | Circles; both with scroll |
| `demo_bars.c` | Moving copper bars, playfield in the gaps |
| `demo_split.c` / `demo_combo.c` | Split hscroll; bars + bobs + camera |
| `demo_sine.c` | Overlay font on a sine, independent of playfield pan |

`world.h` / `bobs.h` are the same helpers as xcb-pixel. The interesting code is the `irq` / `overlay` in each `demo_*.c`.
