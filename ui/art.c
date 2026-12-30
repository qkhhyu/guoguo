/* 图片。图包在 Flash 里是压缩的，用到哪张就把哪张解开，放进外部内存。
 * 总量超过上限，或者内存不够时，丢掉最久没用、屏幕上也没有的，下次用到再解。 */
#include <string.h>
#include <src/misc/cache/instance/lv_image_cache.h>
#include "ui_internal.h"

#define LIMIT (4 * 1024 * 1024)

typedef struct { uint16_t w, h; uint8_t alpha, packed, pad[2]; uint32_t off, size; } entry_t;
typedef struct {
    lv_image_dsc_t dsc;             /* 要放在最前面：控件记住的就是它的地址 */
    const uint8_t *packed;          /* 压缩的数据。小图没有压缩，直接从 Flash 里画，这里是 NULL */
    uint32_t size, used, seen;      /* used：上次用到的时刻；seen：上次在屏幕上找到它是第几次找 */
} item_t;

static item_t *items;
static uint32_t now, search, held;

/* LZ4 块格式。数据坏了就返回 false，不会写出界 */
static bool unpack(const uint8_t *s, const uint8_t *s_end, uint8_t *const out, uint32_t size)
{
    uint8_t *d = out, *const d_end = out + size;
    while (s < s_end) {
        const uint8_t token = *s++;
        uint32_t n = token >> 4, c = 255;
        if (n == 15) while (c == 255 && s < s_end) n += c = *s++;
        if (n > (uint32_t)(s_end - s) || n > (uint32_t)(d_end - d)) return false;
        memcpy(d, s, n);
        d += n;
        s += n;
        if (s_end - s < 2) break;
        const uint32_t off = s[0] | (uint32_t)s[1] << 8;
        s += 2;
        n = (token & 15) + 4;
        c = 255;
        if (n == 19) while (c == 255 && s < s_end) n += c = *s++;
        if (off == 0 || off > (uint32_t)(d - out) || n > (uint32_t)(d_end - d)) return false;
        for (const uint8_t *const from = d - off; n;) {      /* 重复的花纹每抄一次，能抄的长度就翻一倍 */
            const uint32_t k = LV_MIN(n, (uint32_t)(d - from));
            memcpy(d, from, k);
            d += k;
            n -= k;
        }
    }
    return d == d_end;
}

static lv_obj_tree_walk_res_t look(lv_obj_t *o, void *unused)
{
    LV_UNUSED(unused);
    if (lv_obj_check_type(o, &lv_image_class)) {
        const void *src = lv_image_get_src(o);
        if (src >= (const void *)items && src < (const void *)(items + ART_COUNT)) ((item_t *)(uintptr_t)src)->seen = search;
    }
    return LV_OBJ_TREE_WALK_NEXT;
}

static bool drop_one(void)
{
    search++;
    lv_obj_tree_walk(NULL, look, NULL);
    item_t *old = NULL;
    for (item_t *m = items; m < items + ART_COUNT; m++) {
        if (!m->packed || !m->dsc.data || m->seen == search || now - m->used < 8) continue;      /* 刚取出来的可能还没放到屏幕上 */
        if (!old || m->used < old->used) old = m;
    }
    if (!old) return false;
    lv_image_cache_drop(&old->dsc);
    H->free_big((void *)old->dsc.data);
    old->dsc.data = NULL;
    held -= old->dsc.data_size;
    return true;
}

void *ui_big(size_t bytes)
{
    void *p = H->alloc_big(bytes);
    while (!p && drop_one()) p = H->alloc_big(bytes);
    return p;
}

bool kids_ui_spare(void) { return drop_one(); }

static void load(item_t *m)
{
    const uint32_t bytes = m->dsc.data_size;
    while (held + bytes > LIMIT && drop_one()) {}
    uint8_t *px = ui_big(bytes);
    if (!px) return;      /* 没有内存就先空着，LVGL 会跳过它 */
    if (!unpack(m->packed, m->packed + m->size, px, bytes)) { H->free_big(px); return; }
    m->dsc.data = px;
    held += bytes;
}

bool art_bind(const void *pack)
{
    const uint8_t *bin = pack;
    uint32_t n;
    memcpy(&n, bin + 4, 4);
    if (memcmp(bin, "ART2", 4) != 0 || n != ART_COUNT) return false;
    items = lv_calloc(n, sizeof(*items));
    const entry_t *e = (const entry_t *)(bin + 8);
    for (item_t *m = items; m < items + n; m++, e++) {
        const uint32_t px = (uint32_t)e->w * e->h;
        *m = (item_t){.dsc = {.header = {.magic = LV_IMAGE_HEADER_MAGIC, .cf = e->alpha ? LV_COLOR_FORMAT_RGB565A8 : LV_COLOR_FORMAT_RGB565,
                                         .w = e->w, .h = e->h, .stride = e->w * 2},
                              .data = e->packed ? NULL : bin + e->off, .data_size = px * (e->alpha ? 3 : 2)},
                      .packed = e->packed ? bin + e->off : NULL, .size = e->size};
    }
    return true;
}

const lv_image_dsc_t *art(art_id_t id)
{
    item_t *m = &items[id];
    m->used = ++now;
    if (!m->dsc.data) load(m);
    return &m->dsc;
}
