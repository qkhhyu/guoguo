/* 二维码。直接编译 LVGL 自带的生成器，不必去改电脑预览和小智两边的 LVGL 配置。 */
#include "ui_internal.h"
#undef LV_USE_QRCODE
#define LV_USE_QRCODE 1
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpragmas"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#include "src/libs/qrcode/qrcodegen.c"
#pragma GCC diagnostic pop

#define VERSION_MAX 6      /* 41×41 格，够放下 106 个字符 */

static void freed(lv_event_t *e)
{
    lv_image_dsc_t *d = lv_event_get_user_data(e);
    H->free_big((void *)d->data);
    lv_free(d);
}

lv_obj_t *ui_qr(lv_obj_t *parent, int cx, int cy, int size, const char *text)
{
    static uint8_t tmp[qrcodegen_BUFFER_LEN_FOR_VERSION(VERSION_MAX)], code[qrcodegen_BUFFER_LEN_FOR_VERSION(VERSION_MAX)];
    if (!qrcodegen_encodeText(text, tmp, code, qrcodegen_Ecc_MEDIUM, 1, VERSION_MAX, qrcodegen_Mask_AUTO, true)) return NULL;
    const int n = qrcodegen_getSize(code), k = size / n, w = n * k;
    uint16_t *px = H->alloc_big((size_t)(w * w) * 2);
    if (!px) return NULL;
    lv_image_dsc_t *d = lv_calloc(1, sizeof(*d));
    for (int y = 0; y < w; y++) for (int x = 0; x < w; x++) px[y * w + x] = qrcodegen_getModule(code, x / k, y / k) ? 0x0000 : 0xFFFF;
    *d = (lv_image_dsc_t){.header = {.magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565, .w = w, .h = w, .stride = w * 2},
                          .data = (const uint8_t *)px, .data_size = (uint32_t)(w * w * 2)};
    lv_obj_t *paper = ui_dot(parent, cx, cy, w + 4 * k, w + 4 * k, 0xFFFFFF);      /* 四周留白，不然手机认不出来 */
    lv_obj_set_style_radius(paper, 12, 0);
    lv_obj_t *o = ui_img(paper, d, 2 * k, 2 * k);
    lv_obj_add_event_cb(o, freed, LV_EVENT_DELETE, d);
    return paper;
}
