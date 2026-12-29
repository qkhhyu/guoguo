/* 聊天时用的字。孩子和小智什么都可能说，所以常用字都有，直接从 Flash 里取，不占内存。
 * 由 tools/fonts.mjs 生成："FNT1"、字数、行高、基线，然后是从小到大排好的字符编码、每个字的尺寸、每个点 2 位的图形。 */
#include <string.h>
#include "ui_internal.h"

typedef struct { uint8_t adv, w, h; int8_t x, y; uint8_t at[3]; } glyph_t;

static const uint8_t *codes, *shapes;
static const glyph_t *glyphs;
static int count;
static lv_font_t font;

static const glyph_t *find(uint32_t c)
{
    for (int a = 0, b = count; a < b;) {
        const int m = (a + b) / 2;
        const uint32_t v = codes[m * 2] | (uint32_t)codes[m * 2 + 1] << 8;
        if (v == c) return &glyphs[m];
        if (v < c) a = m + 1;
        else b = m;
    }
    return NULL;
}

static bool describe(const lv_font_t *f, lv_font_glyph_dsc_t *d, uint32_t c, uint32_t next)
{
    LV_UNUSED(f);
    LV_UNUSED(next);
    const glyph_t *g = find(c);
    if (!g) return false;
    d->adv_w = g->adv;
    d->box_w = g->w;
    d->box_h = g->h;
    d->ofs_x = g->x;
    d->ofs_y = g->y;
    d->stride = 0;
    d->format = LV_FONT_GLYPH_FORMAT_A2;
    d->gid.src = g;
    return true;
}

static const void *draw(lv_font_glyph_dsc_t *d, lv_draw_buf_t *buf)
{
    const glyph_t *g = d->gid.src;
    const uint8_t *in = shapes + (g->at[0] | (uint32_t)g->at[1] << 8 | (uint32_t)g->at[2] << 16);
    if (d->req_raw_bitmap) return in;
    if (!g->w || !g->h) return NULL;
    const uint32_t stride = lv_draw_buf_width_to_stride(g->w, LV_COLOR_FORMAT_A8);
    uint8_t *out = buf->data;
    for (int y = 0, k = 0; y < g->h; y++, out += stride)
        for (int x = 0; x < g->w; x++, k++) out[x] = (uint8_t)((in[k >> 2] >> (6 - k % 4 * 2) & 3) * 85);
    lv_draw_buf_flush_cache(buf, NULL);
    return buf;
}

bool font_bind(const void *pack)
{
    const uint8_t *p = pack;
    if (!p || memcmp(p, "FNT1", 4) != 0) return false;
    count = p[4] | p[5] << 8;
    codes = p + 8;
    glyphs = (const glyph_t *)(codes + count * 2);
    shapes = (const uint8_t *)(glyphs + count);
    font = (lv_font_t){.get_glyph_dsc = describe, .get_glyph_bitmap = draw, .line_height = p[6], .base_line = p[7], .kerning = LV_FONT_KERNING_NONE};
    return true;
}

const lv_font_t *font_all(void) { return count ? &font : NULL; }
