/* 电脑预览程序：把界面接到浏览器（或自动截图脚本），并用假的播放器代替存储卡和小智。 */
#include <stdlib.h>
#include <string.h>
#include "../ui/ui_internal.h"

#define EXPORT(name) __attribute__((export_name(#name)))
#define IMPORT(name) __attribute__((import_module("env"), import_name(#name)))
IMPORT(say) void js_say(const char *s);
IMPORT(sfx) void js_sfx(int id);
IMPORT(talk) void js_talk(void);
IMPORT(hang_up) void js_hang_up(void);
IMPORT(log) void js_log(const char *s);
IMPORT(setting) void js_setting(int id, int value);
IMPORT(rest) void js_rest(int state);
IMPORT(event) void js_event(const char *name, int on);

static uint16_t fb[SCR * SCR];
static uint32_t now, dirty_px, art_bytes, art_peak, art_limit = UINT32_MAX;
static lv_point_t touch;
static bool down, playing;
static int own, story_ms, status_ms;
static kids_status_t status = {.battery = 82, .minute = 9 * 60 + 41, .signal = 3, .ssid = "Home-5G"};

/* ---------- 家长自己放的内容。默认一个也没有，和刚插上空卡的板子一样；ui_own 可以假装放了几个 ---------- */
static int count(kids_media_t k) { return k == KIDS_SHOW ? 0 : own; }
static void announce(kids_media_t k, int i)
{
    char s[40];
    lv_snprintf(s, sizeof(s), "自己放的%s %d", k == KIDS_STORY ? "故事" : "照片", i + 1);
    js_say(s);
}
static lv_image_dsc_t shots[8];      /* 自动检查时放进来的照片 */
static const lv_image_dsc_t *cover(kids_media_t k, int i) { return k == KIDS_PHOTO && i < 8 && shots[i].data ? &shots[i] : kids_ui_blank_cover(); }
static void read_tale(const char *tale, kids_cmd_t cmd)
{
    js_say(cmd == KIDS_PLAY ? tale : "");
    playing = cmd == KIDS_PLAY;
    if (cmd == KIDS_STOP) story_ms = 0;
}
static void media(kids_media_t k, int i, kids_cmd_t cmd) { LV_UNUSED(k); LV_UNUSED(i); read_tale("这里会播放你放进来的故事", cmd); }
static void show_view(lv_obj_t *stage, int i) { LV_UNUSED(stage); LV_UNUSED(i); }

/* ---------- 换 Wi-Fi、传内容：假装过一会儿就准备好了 ---------- */
static lv_timer_t *later;
static int files, permille;
static void soon(lv_timer_cb_t cb, int ms, int times)
{
    if (later) lv_timer_delete(later);
    later = cb ? lv_timer_create(cb, (uint32_t)ms, NULL) : NULL;
    if (later) lv_timer_set_repeat_count(later, times);
}
static void hotspot_ready(lv_timer_t *t) { LV_UNUSED(t); later = NULL; kids_ui_hotspot("Xiaozhi-1234"); }
static void wifi_setup(bool on)
{
    js_event("wifi_setup", on);
    status.signal = on ? 0 : 3;
    soon(on ? hotspot_ready : NULL, 1200, 1);
}
static void receiving(lv_timer_t *t)
{
    LV_UNUSED(t);
    permille += 40;
    if (permille > 1000) { permille = 0; files++; }
    kids_ui_received(files, files < 3 ? permille : -1);
    if (files == 3) soon(NULL, 0, 0);
}
static void transfer_ready(lv_timer_t *t)
{
    LV_UNUSED(t);
    later = NULL;
    kids_ui_transfer("192.168.1.23", "4071");
    soon(receiving, 100, -1);
}
static void transfer_starting(lv_timer_t *t)      /* 和板子一样：收到的个数先清零，地址随后才到 */
{
    LV_UNUSED(t);
    later = NULL;
    kids_ui_received(0, -1);
    soon(transfer_ready, 500, 1);
}
static void transfer(bool on)
{
    js_event("transfer", on);
    files = permille = 0;
    soon(on ? transfer_starting : NULL, 100, 1);
}

static void about_ready(lv_timer_t *t)
{
    LV_UNUSED(t);
    static const kids_about_t info = {.built = "2026-12-29 18:30", .xiaozhi = "2.6.1", .address = "192.168.1.23", .card_mb = 29800};
    static const kids_about_t bare = {.built = "2026-12-29 18:30", .xiaozhi = "2.6.1", .address = "", .card_mb = -1};
    later = NULL;
    kids_ui_about(status.signal ? &info : &bare);
}
static void about(void) { soon(about_ready, 60, 1); }

static void sfx(kids_sfx_t id) { js_sfx((int)id); }
static void setting(kids_setting_t id, int v) { js_setting((int)id, v); }
static void rest(kids_rest_t state) { js_rest((int)state); }

/* 大块内存：记下用了多少，好知道板子上够不够 */
static void *alloc_big(size_t bytes)
{
    size_t *p = art_bytes + bytes > art_limit ? NULL : aligned_alloc(16, (bytes + 31) & ~(size_t)15);
    if (!p) return NULL;
    p[0] = bytes;
    art_bytes += (uint32_t)bytes;
    art_peak = LV_MAX(art_peak, art_bytes);
    return p + 16 / sizeof(*p);
}
static void free_big(void *p)
{
    if (!p) return;      /* 和板子上一样，没要到的也可以还 */
    size_t *q = (size_t *)p - 16 / sizeof(size_t);
    art_bytes -= (uint32_t)q[0];
    free(q);
}

/* ---------- LVGL 接口 ---------- */
static uint32_t tick(void) { return now; }
static void on_log(lv_log_level_t l, const char *s) { LV_UNUSED(l); js_log(s); }
static void flush(lv_display_t *d, const lv_area_t *a, uint8_t *px)
{
    LV_UNUSED(px);
    dirty_px += lv_area_get_size(a);
    lv_display_flush_ready(d);
}
static void read_touch(lv_indev_t *i, lv_indev_data_t *d)
{
    LV_UNUSED(i);
    d->point = touch;
    d->state = down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

/* ---------- 给 JS 用 ---------- */
EXPORT(ui_alloc) void *ui_alloc(int n) { return aligned_alloc(16, (size_t)(n + 15) & ~15u); }
EXPORT(ui_boot) void ui_boot(const void *art_bin, const void *font_bin, uint32_t seed)
{
    static const kids_host_t host = {.say = js_say, .sfx = sfx, .talk = js_talk, .hang_up = js_hang_up, .read = read_tale, .count = count, .announce = announce, .cover = cover,
                                     .media = media, .show_view = show_view, .setting = setting, .wifi_setup = wifi_setup, .transfer = transfer, .about = about, .rest = rest,
                                     .alloc_big = alloc_big, .free_big = free_big};
    lv_init();
    lv_tick_set_cb(tick);
    lv_log_register_print_cb(on_log);
    lv_rand_set_seed(seed);
    lv_display_t *d = lv_display_create(SCR, SCR);
    lv_display_set_color_format(d, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(d, fb, NULL, sizeof(fb), LV_DISPLAY_RENDER_MODE_DIRECT);
    lv_display_set_flush_cb(d, flush);
    lv_indev_t *in = lv_indev_create();
    lv_indev_set_type(in, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(in, read_touch);
    kids_ui_init(&host, art_bin, font_bin);
}
EXPORT(ui_step) uint32_t ui_step(int ms)      /* 前进 ms 毫秒，返回这段时间重绘的像素数 */
{
    dirty_px = 0;
    now += (uint32_t)ms;
    if (playing) {
        story_ms += ms;
        kids_ui_story_progress(story_ms / 24);      /* 预览里 24 秒讲完 */
        if (story_ms > 24000) { playing = false; story_ms = 0; kids_ui_media_ended(); }
    }
    if ((status_ms += ms) >= 1000) { status_ms = 0; kids_ui_status(&status); }
    lv_timer_handler();
    return dirty_px;
}
EXPORT(ui_fb) uint16_t *ui_fb(void) { return fb; }
EXPORT(ui_touch) void ui_touch(int x, int y, int pressed) { touch.x = x; touch.y = y; down = pressed; }
EXPORT(ui_open) int ui_open(int app)
{
    static const char *const N[] = {"home", "story", "game", "album", "show", "garden", "stars"};
    return kids_ui_open(N[app]);
}
EXPORT(ui_current) const char *ui_current(void) { return kids_ui_current(); }
EXPORT(ui_voice) void ui_voice(int s) { kids_ui_voice((kids_voice_t)s); }
EXPORT(ui_level) void ui_level(int v) { kids_ui_voice_level(v); }
EXPORT(ui_heard) void ui_heard(const char *s) { kids_ui_heard(s); }
EXPORT(ui_says) void ui_says(const char *s) { kids_ui_says(s); }
EXPORT(ui_theme) void ui_theme(int i) { kids_ui_theme(THEMES[i].id); }
EXPORT(ui_code) void ui_code(int on) { if (on) kids_ui_activation("580316"); else kids_ui_notice(NULL); }
EXPORT(ui_hotspot) void ui_hotspot(int on) { if (on) kids_ui_hotspot("Xiaozhi-1234"); else kids_ui_notice(NULL); }
EXPORT(ui_own) void ui_own(int n) { own = n; }      /* 假装家长放了 n 个故事和 n 张照片 */
EXPORT(ui_photo) void ui_photo(int i, const void *px, int w, int h)      /* 第 i 张照片，颜色是 RGB565 */
{
    shots[i] = (lv_image_dsc_t){.header = {.magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565, .w = (uint32_t)w, .h = (uint32_t)h, .stride = (uint32_t)w * 2},
                                .data = px, .data_size = (uint32_t)(w * h * 2)};
}
EXPORT(ui_no_card) void ui_no_card(void) { soon(NULL, 0, 0); kids_ui_transfer(NULL, NULL); }
EXPORT(ui_status) void ui_status(int battery, int charging, int minute, int signal)
{
    status.battery = battery;
    status.charging = charging;
    status.minute = minute;
    status.signal = signal;
}
EXPORT(ui_art_used) uint32_t ui_art_used(void) { return art_bytes; }
EXPORT(ui_art_peak) uint32_t ui_art_peak(void) { return art_peak; }
EXPORT(ui_art_limit) void ui_art_limit(uint32_t bytes) { art_limit = bytes; }      /* 假装内存只有这么多 */
EXPORT(ui_offline) void ui_offline(int on) { kids_ui_offline(on); }
EXPORT(ui_in_use) void ui_in_use(void) { kids_ui_in_use(); }
EXPORT(ui_picked_up) void ui_picked_up(void) { kids_ui_picked_up(); }
EXPORT(ui_ignored) int ui_ignored(void) { return kids_ui_ignored(); }
EXPORT(ui_called) int ui_called(void) { return kids_ui_called(); }
EXPORT(ui_bedtime) void ui_bedtime(int on) { kids_ui_bedtime(on); }
EXPORT(ui_time_up) void ui_time_up(int on) { kids_ui_time_up(on); }
/* 屏幕上现在有哪些文字，给自动检查用 */
static char seen[2000];
static lv_obj_tree_walk_res_t gather(lv_obj_t *o, void *unused)
{
    LV_UNUSED(unused);
    if (lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)) return LV_OBJ_TREE_WALK_SKIP_CHILDREN;
    if (lv_obj_check_type(o, &lv_label_class) && strlen(seen) + strlen(lv_label_get_text(o)) + 2 < sizeof(seen)) strcat(strcat(seen, lv_label_get_text(o)), "\n");
    return LV_OBJ_TREE_WALK_NEXT;
}
EXPORT(ui_texts) const char *ui_texts(void)
{
    seen[0] = 0;
    lv_obj_tree_walk(NULL, gather, NULL);
    return seen;
}
EXPORT(ui_mem_used) uint32_t ui_mem_used(void)
{
    lv_mem_monitor_t m;
    lv_mem_monitor(&m);
    return (uint32_t)(m.total_size - m.free_size);
}
EXPORT(ui_mem_peak) uint32_t ui_mem_peak(void)
{
    lv_mem_monitor_t m;
    lv_mem_monitor(&m);
    return (uint32_t)m.max_used;
}
