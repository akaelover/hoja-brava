/* Opciones propias del port: proporción de la imagen y contador de FPS.
 * Solo cambian lo que se enseña; el juego no se entera. */
#include "cyc_host_extras.h"
#include "cyc_overlay.h"
#include "cyc_render.h"
#ifdef CYC_WITH_RECOMP_UI
#include "recomp_runtime_ui.h"
#endif
#ifdef CYC_WITH_SDL
#include <SDL.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { ASPECT_PIXEL, ASPECT_NES, ASPECT_4_3, ASPECT_FILL, ASPECT_COUNT };
#define ROWS_MAX 9             /* filas por píxel de la NES: 9 son las 2160 de un 4K */

static int s_aspect = ASPECT_PIXEL;
static int s_show_fps = 1;

/* ---- contador de FPS: fotogramas del juego por segundo real ---- */
static double now_seconds(void)
{
    struct timespec t;
    timespec_get(&t, TIME_UTC);
    return (double)t.tv_sec + (double)t.tv_nsec * 1e-9;
}

static double s_mark;
static int s_frames;
static char s_fps_text[16] = "-- FPS";

static void frame_end(void *ctx)
{
    (void)ctx;
    double t = now_seconds();
    ++s_frames;
    if (s_mark <= 0 || t < s_mark || t - s_mark > 2.0) {   /* inicio, pausa o cambio de reloj */
        s_mark = t;
        s_frames = 0;
    } else if (t - s_mark >= 0.5) {
        snprintf(s_fps_text, sizeof(s_fps_text), "%.0f FPS", s_frames / (t - s_mark));
        s_mark = t;
        s_frames = 0;
    }
}

/* ---- imagen ---- */
static uint32_t *s_buf;
static size_t s_buf_len;

static uint32_t mix(uint32_t a, uint32_t b, unsigned f)     /* f: 0..256 hacia b */
{
    uint32_t rb = (((a & 0xFF00FFu) * (256 - f) + (b & 0xFF00FFu) * f) >> 8) & 0xFF00FFu;
    uint32_t g = (((a & 0x00FF00u) * (256 - f) + (b & 0x00FF00u) * f) >> 8) & 0x00FF00u;
    return 0xFF000000u | rb | g;
}

/* Ancho de la imagen por cada 240 filas. */
static int base_width(int w)
{
    switch (s_aspect) {
    case ASPECT_NES:  return (w * 8 + 3) / 7;               /* píxel 8:7 de la NES americana */
    case ASPECT_4_3:  return 320;
    case ASPECT_FILL: return 426;               /* x9 cabe en 3840 */
    default:          return w;
    }
}

/* Cuántas filas de pantalla tocan a cada píxel: las que quepan enteras en la
 * ventana, para que la imagen salga 1:1 y no haya que reescalarla después. */
static int rows_for_window(int base, int h)
{
#ifdef CYC_WITH_SDL
    static Uint32 id;
    SDL_Window *win = id ? SDL_GetWindowFromID(id) : NULL;
    for (Uint32 i = 1; !win && i < 64; ++i)
        if (SDL_GetWindowFromID(i) && SDL_GetRenderer(SDL_GetWindowFromID(i))) win = SDL_GetWindowFromID(id = i);
    SDL_Renderer *ren = win ? SDL_GetRenderer(win) : NULL;
    int ow = 0, oh = 0;
    if (ren && SDL_GetRendererOutputSize(ren, &ow, &oh) == 0) {
        int n = oh / h < ow / base ? oh / h : ow / base;
        return n < 1 ? 1 : n > ROWS_MAX ? ROWS_MAX : n;
    }
#endif
    (void)base; (void)h;
    return 3;
}

static void draw_fps(uint32_t *dst, int w, int h, int scale)
{
    int x = w - ((int)strlen(s_fps_text) * 4 + 5) * scale, y = 5 * scale;
    static const int d[4][2] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } };
    for (int i = 0; i < 4; ++i)
        cyc_overlay_text(dst, w, h, x + d[i][0] * scale, y + d[i][1] * scale, scale, 0x000000, s_fps_text);
    cyc_overlay_text(dst, w, h, x, y, scale, 0xFFFFFF, s_fps_text);
}

static const uint32_t *present(void *ctx, int *width, int *height)
{
    (void)ctx;
    int w = 0, h = 0;
    const uint32_t *pic = cyc_render_present(&w, &h);
    if (!pic || w <= 0 || h <= 0 || (s_aspect == ASPECT_PIXEL && !s_show_fps)) {
        *width = w;
        *height = h;
        return pic;
    }
    int base = base_width(w);
    int rows = s_aspect == ASPECT_PIXEL ? 1 : rows_for_window(base, h);
    int oh = h * rows, ow = base * rows;
    size_t need = (size_t)ow * (size_t)oh;
    if (need > s_buf_len) {
        uint32_t *grown = (uint32_t *)realloc(s_buf, need * sizeof(*grown));
        if (!grown) { *width = w; *height = h; return pic; }
        s_buf = grown;
        s_buf_len = need;
    }
    if (ow == w) {
        memcpy(s_buf, pic, need * sizeof(*s_buf));
    } else {
        /* Cada columna de salida cubre w/ow píxeles: si cae entre dos, los
         * mezcla en su medida. Así todos los píxeles miden lo mismo. */
        for (int y = 0; y < h; ++y) {
            const uint32_t *src = pic + (size_t)y * (size_t)w;
            uint32_t *row = s_buf + (size_t)y * (size_t)rows * (size_t)ow;
            for (int x = 0; x < ow; ++x) {
                int64_t a = (int64_t)x * w, b = a + w;
                int i = (int)(a / ow);
                int64_t edge = (int64_t)(i + 1) * ow;
                row[x] = edge >= b || i + 1 >= w ? 0xFF000000u | src[i]
                                                 : mix(src[i], src[i + 1], (unsigned)((b - edge) * 256 / w));
            }
            for (int r = 1; r < rows; ++r)
                memcpy(row + (size_t)r * (size_t)ow, row, (size_t)ow * sizeof(*row));
        }
    }
    if (s_show_fps) draw_fps(s_buf, ow, oh, rows);
    *width = ow;
    *height = oh;
    return s_buf;
}

/* ---- ajustes guardados en config.ini [Game] ---- */
static void load_setting(void *ctx, const char *key, const char *value)
{
    (void)ctx;
    int v = atoi(value);
    if (!strcmp(key, "Aspect") && v >= 0 && v < ASPECT_COUNT) s_aspect = v;
    else if (!strcmp(key, "ShowFps")) s_show_fps = v != 0;
}

static void save_settings(void *ctx, FILE *f)
{
    (void)ctx;
    fprintf(f, "Aspect = %d\nShowFps = %d\n", s_aspect, s_show_fps);
}

/* ---- opciones para pruebas ---- */
static const CycHostOption s_options[] = {
    { "--aspect", true, "0 pixel, 1 NES 8:7, 2 4:3, 3 16:9 stretched" },
    { "--fps", true, "0 hide, 1 show the frame counter" },
};

static bool option(void *ctx, const char *name, const char *value)
{
    (void)ctx;
    int v = atoi(value);
    if (!strcmp(name, "--aspect")) {
        if (v < 0 || v >= ASPECT_COUNT) return false;
        s_aspect = v;
    } else {
        s_show_fps = v != 0;
    }
    return true;
}

/* ---- filas del menú ---- */
#ifdef CYC_WITH_RECOMP_UI
static const char *const s_aspect_names[] = {
    "Píxel exacto", "NES americana (8:7)", "Tele 4:3", "16:9 estirada (deforma)",
};
static const RecompRuntimeUiItem s_items[] = {
    { "mario3.aspect", "Hoja Brava", "Proporción",
      "Píxel exacto: cuadrados perfectos. 8:7 y 4:3: como en una tele de la época. 16:9: llena la pantalla, pero deforma.",
      RECOMP_RUNTIME_UI_CHOICE, 0, ASPECT_COUNT - 1, 1, s_aspect_names, ASPECT_COUNT, NULL },
    { "mario3.fps", "Hoja Brava", "Mostrar FPS", "Contador arriba a la derecha.",
      RECOMP_RUNTIME_UI_BOOL, 0, 1, 1, NULL, 0, NULL },
};

static int get_value(void *ctx, const RecompRuntimeUiItem *it, int *out)
{
    (void)ctx;
    *out = !strcmp(it->key, "mario3.aspect") ? s_aspect : s_show_fps;
    return 1;
}

static int set_value(void *ctx, const RecompRuntimeUiItem *it, int value)
{
    (void)ctx;
    if (!strcmp(it->key, "mario3.aspect")) {
        if (value < 0 || value >= ASPECT_COUNT) return 0;
        s_aspect = value;
    } else {
        s_show_fps = value != 0;
    }
    return 1;
}

static const RecompRuntimeUiCallbacks s_callbacks = { .get_value = get_value, .set_value = set_value };
#endif

static const CycHostExtras s_extras = {
    .present = present,
    .load_setting = load_setting,
    .save_settings = save_settings,
    .frame_end = frame_end,
    .options = s_options,
    .option_count = sizeof(s_options) / sizeof(s_options[0]),
    .option = option,
#ifdef CYC_WITH_RECOMP_UI
    .menu_items = s_items,
    .menu_item_count = sizeof(s_items) / sizeof(s_items[0]),
    .menu_callbacks = &s_callbacks,
#endif
};

const CycHostExtras *cyc_host_extras(void) { return &s_extras; }
