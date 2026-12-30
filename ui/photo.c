/* 一张照片，或者故事的封面。平时铺满圆屏，照片上一个点正好是屏幕上一个点，这样最清楚；也能缩成完整的一张，四周是黑的。
 * LVGL 自带的缩放太慢，这里自己画：动的时候每个点只挑照片上的一个点，快；停下来再把附近几个点混成一个，细细画一遍。 */
#include <math.h>
#include <string.h>
#include <src/misc/cache/instance/lv_image_cache.h>
#include "ui_internal.h"

#define WHOLE 256       /* z：0 是铺满，256 是完整的一张 */
#define CORNER 16       /* 完整的一张，圆角多大 */
#define REACH 178       /* 四个圆角伸到离屏幕中心多远 */
#define TAPS 16         /* 最多几个点混成一个。照片最长是宽的 3 倍，用得到 13 个 */

typedef struct {
    lv_image_dsc_t dsc;     /* 画好的一屏。要放在最前面：控件记住的就是它的地址 */
    kids_media_t kind;
    int index, z;
    bool whole;             /* 现在是完整的一张，或者正在变成它 */
    bool cut;               /* 早就裁成圆的，没有别的可看 */
} photo_t;

typedef struct { float x, y, k; int x0, y0, x1, y1; } place_t;      /* 照片左上角在屏幕上哪里，放大几倍；占哪些点 */
typedef struct { int16_t from, n, w[TAPS]; } mix_t;                 /* 照片上从 from 开始的 n 个点，按 w 混成一个。w 加起来是 4096 */

static const uint8_t PATTERN[64] = {
    0, 32, 8, 40, 2, 34, 10, 42, 48, 16, 56, 24, 50, 18, 58, 26, 12, 44, 4, 36, 14, 46, 6, 38, 60, 28, 52, 20, 62, 30, 54, 22,
    3, 35, 11, 43, 1, 33, 9, 41, 51, 19, 59, 27, 49, 17, 57, 25, 15, 47, 7, 39, 13, 45, 5, 37, 63, 31, 55, 23, 61, 29, 53, 21};

void kids_ui_dither(const uint8_t *rgb, uint16_t *out, int w, int rows, int y)
{
    for (const int end = y + rows; y < end; y++) {
        for (int x = 0; x < w; x++, rgb += 3) {
            const uint32_t extra = (PATTERN[y % 8 * 8 + x % 8] * 2u + 1) * 255;
            const uint32_t r = (rgb[0] * 3968u + extra) / 32640, g = (rgb[1] * 8064u + extra) / 32640, b = (rgb[2] * 3968u + extra) / 32640;
            *out++ = (uint16_t)(r << 11 | g << 5 | b);
        }
    }
}

static place_t place(const lv_image_dsc_t *src, int z)
{
    const float w = src->header.w, h = src->header.h, t = (float)z / WHOLE, fill = SCR / LV_MIN(w, h);
    /* 完整的一张最大能放大到几倍：四个圆角的圆心离屏幕中心 r，解 (w·k/2 - CORNER)² + (h·k/2 - CORNER)² = r² */
    const float r = REACH - CORNER, d = w * w + h * h, s = (w + h) * CORNER, fit = 2 * (s + sqrtf(s * s - d * (2 * CORNER * CORNER - r * r))) / d;
    place_t p = {.k = fill + (fit - fill) * t};
    p.x = (SCR - w * p.k) / 2;
    p.y = (SCR - h * p.k) * (0.42f + 0.08f * t);      /* 人脸通常偏上，铺满时上面少切一点 */
    p.x0 = (int)lroundf(p.x);
    p.y0 = (int)lroundf(p.y);
    p.x1 = (int)lroundf(p.x + w * p.k);
    p.y1 = (int)lroundf(p.y + h * p.k);
    return p;
}

/* 第 y 行，圆屏占 MID 左右各多少个点 */
static int disc(int y)
{
    const float d = y + 0.5f - MID;
    return (int)lroundf(sqrtf(MID * MID - d * d));
}

/* 每个点只挑照片上的一个点 */
static void quick(uint16_t *out, const lv_image_dsc_t *src, const place_t *at)
{
    const uint16_t *px = (const uint16_t *)src->data;
    const int w = src->header.w, h = src->header.h;
    uint16_t col[SCR];
    for (int x = 0; x < SCR; x++) col[x] = (uint16_t)LV_CLAMP(0, (int)((x + 0.5f - at->x) / at->k), w - 1);
    for (int y = 0; y < SCR; y++, out += SCR) {
        const int half = disc(y);
        const float up = LV_MAX(at->y0 + CORNER - (y + 0.5f), y + 0.5f - (at->y1 - CORNER));      /* 到了圆角那几行，就两边往里收 */
        const int in = up > 0 ? CORNER - (int)sqrtf(LV_MAX(CORNER * CORNER - up * up, 0)) : 0;
        int a = LV_MAX(at->x0 + in, MID - half), b = LV_MIN(at->x1 - in, MID + half);
        if (y < at->y0 || y >= at->y1 || a >= b) a = b = MID;      /* 这一行没有照片 */
        lv_memzero(out + MID - half, (size_t)(a - MID + half) * 2);
        lv_memzero(out + b, (size_t)(MID + half - b) * 2);
        const uint16_t *row = px + LV_CLAMP(0, (int)((y + 0.5f - at->y) / at->k), h - 1) * w;
        for (int x = a; x < b; x++) out[x] = row[col[x]];
    }
}

/* 屏幕上第 i 个点由照片上哪几个点混成。照片从屏幕上 start 的地方开始，一共 size 个点 */
static void mix(mix_t *m, int i, float start, float k, int size)
{
    const float s = LV_MIN(k, 1), mid = (i + 0.5f - start) / k - 0.5f;
    const int a = LV_MAX(0, (int)ceilf(mid - 2 / s)), b = LV_MIN(size - 1, (int)floorf(mid + 2 / s));
    float v[TAPS], sum = 0;
    m->from = (int16_t)a;
    m->n = (int16_t)LV_MIN(b - a + 1, TAPS);
    for (int j = 0; j < m->n; j++) {
        const float x = fabsf(a + j - mid) * s;      /* Catmull-Rom：近的多，远的少，再远一点是负的，这样边缘不发糊 */
        sum += v[j] = x < 1 ? (1.5f * x - 2.5f) * x * x + 1 : x < 2 ? ((2.5f - 0.5f * x) * x - 4) * x + 2 : 0;
    }
    int left = 4096;
    for (int j = 0; j < m->n; j++) left -= m->w[j] = (int16_t)lroundf(v[j] * 4096 / sum);
    m->w[m->n / 2] = (int16_t)(m->w[m->n / 2] + left);
}

/* 圆角上的点，照片盖住了多少 */
static float covered(const place_t *at, int x, int y)
{
    const float dx = LV_MAX(at->x0 + CORNER - (x + 0.5f), x + 0.5f - (at->x1 - CORNER)), dy = LV_MAX(at->y0 + CORNER - (y + 0.5f), y + 0.5f - (at->y1 - CORNER));
    return dx > 0 && dy > 0 ? LV_CLAMP(0, CORNER + 0.5f - sqrtf(dx * dx + dy * dy), 1) : 1;
}

/* 先竖着混，再横着混，零头分给旁边的点 */
static void fine(uint16_t *out, const lv_image_dsc_t *src, const place_t *at)
{
    const uint16_t *px = (const uint16_t *)src->data;
    const int w = src->header.w;
    mix_t row, *col = lv_malloc(sizeof(*col) * SCR);
    int16_t *line = lv_malloc((size_t)w * 6);
    for (int x = LV_MAX(at->x0, 0); col && x < LV_MIN(at->x1, SCR); x++) mix(&col[x], x, at->x, at->k, w);
    for (int y = LV_MAX(at->y0, 0); col && line && y < LV_MIN(at->y1, SCR); y++) {
        const int half = disc(y), a = LV_MAX(at->x0, MID - half), b = LV_MIN(at->x1, MID + half);
        if (a >= b) continue;
        mix(&row, y, at->y, at->k, src->header.h);
        const uint16_t *s = px + row.from * w;
        for (int i = col[a].from; i < col[b - 1].from + col[b - 1].n; i++) {
            int R = 0, G = 0, B = 0;
            for (int j = 0; j < row.n; j++) {
                const int v = s[j * w + i], m = row.w[j];
                R += (v >> 11) * m;
                G += (v >> 5 & 63) * m;
                B += (v & 31) * m;
            }
            line[i * 3] = (int16_t)(R >> 4);
            line[i * 3 + 1] = (int16_t)(G >> 4);
            line[i * 3 + 2] = (int16_t)(B >> 4);
        }
        for (int x = a; x < b; x++) {
            int R = 0, G = 0, B = 0;
            const int16_t *q = line + col[x].from * 3;
            for (int j = 0; j < col[x].n; j++, q += 3) {
                const int m = col[x].w[j];
                R += q[0] * m;
                G += q[1] * m;
                B += q[2] * m;
            }
            const float c = covered(at, x, y);
            if (c < 1) { R = (int)(R * c); G = (int)(G * c); B = (int)(B * c); }
            const int t = (PATTERN[y % 8 * 8 + x % 8] * 2 + 1) << 13;      /* 一级颜色是 1 << 20 */
            out[y * SCR + x] = (uint16_t)(LV_CLAMP(0, (R + t) >> 20, 31) << 11 | LV_CLAMP(0, (G + t) >> 20, 63) << 5 | LV_CLAMP(0, (B + t) >> 20, 31));
        }
    }
    lv_free(line);
    lv_free(col);
}

static void draw(lv_obj_t *o, bool still)
{
    photo_t *p = lv_obj_get_user_data(o);
    const lv_image_dsc_t *src = media_cover(p->kind, p->index);      /* 每次现取：看别的照片时，它可能已经被换掉了 */
    uint16_t *out = (uint16_t *)(uintptr_t)p->dsc.data;
    if (!out || !src->data) return;
    const place_t at = place(src, p->z);
    quick(out, src, &at);
    if (still && at.k != 1) fine(out, src, &at);
    lv_obj_invalidate(o);
}

static void step(void *o, int32_t z)
{
    ((photo_t *)lv_obj_get_user_data(o))->z = z;
    draw(o, false);
}
static void done(lv_anim_t *a) { draw(a->var, true); }

bool photo_zoom(lv_obj_t *o, bool whole)
{
    photo_t *p = lv_obj_get_user_data(o);
    if (p->cut || p->whole == whole) return false;
    p->whole = whole;
    ui_anim(o, step, p->z, whole ? WHOLE : 0, 340, 0, lv_anim_path_ease_in_out, done);
    return true;
}

/* 以前的网页传的照片，还有没有照片时用的图：圆外面全是黑的。沿着对角线看四个角 */
static bool is_cut(const lv_image_dsc_t *src)
{
    const int n = src->header.w;
    const uint16_t *px = (const uint16_t *)src->data;
    if (n != src->header.h) return false;
    for (int i = 0; px && i < n / 8; i += 4) {
        const uint16_t v[4] = {px[i * n + i], px[i * n + n - 1 - i], px[(n - 1 - i) * n + i], px[(n - 1 - i) * n + n - 1 - i]};
        for (int j = 0; j < 4; j++) if (v[j] >> 11 > 2 || (v[j] >> 5 & 63) > 4 || (v[j] & 31) > 2) return false;
    }
    return true;
}

static void gone(lv_event_t *e)
{
    photo_t *p = lv_event_get_user_data(e);
    lv_image_cache_drop(&p->dsc);
    H->free_big((void *)p->dsc.data);
    lv_free(p);
}

lv_obj_t *photo_create(lv_obj_t *parent, kids_media_t kind, int index)
{
    photo_t *p = lv_calloc(1, sizeof(*p));
    void *px = ui_big(SCR * SCR * 2);      /* 没有内存就先空着，LVGL 会跳过它 */
    if (px) lv_memzero(px, SCR * SCR * 2);
    p->kind = kind;
    p->index = index;
    p->cut = is_cut(media_cover(kind, index));
    p->dsc = (lv_image_dsc_t){.header = {.magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565, .w = SCR, .h = SCR, .stride = SCR * 2},
                              .data = px, .data_size = SCR * SCR * 2};
    lv_obj_t *o = ui_img(parent, &p->dsc, 0, 0);
    lv_obj_set_user_data(o, p);
    lv_obj_add_event_cb(o, gone, LV_EVENT_DELETE, p);
    draw(o, true);
    return o;
}
