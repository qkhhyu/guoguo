/* 电脑预览程序：把界面接到浏览器（或自动截图脚本），并用假的播放器代替 SD 卡和小智。 */
#include <string.h>
#include "../ui/ui_internal.h"

#define EXPORT(name) __attribute__((export_name(#name)))
#define IMPORT(name) __attribute__((import_module("env"), import_name(#name)))
IMPORT(say) void js_say(const char *s);
IMPORT(sfx) void js_sfx(int id);
IMPORT(talk) void js_talk(void);
IMPORT(log) void js_log(const char *s);
IMPORT(setting) void js_setting(int id, int value);

static uint16_t fb[SCR * SCR];
static uint32_t now, dirty_px;
static lv_point_t touch;
static bool down, playing, empty;
static int story_ms;

/* ---------- 示例内容 ---------- */
static const char *const TITLES[3][3] = {
    {"小兔子的月亮灯", "小猪盖房子", "小青蛙学唱歌"},
    {"窗边的橘猫", "生日快乐", "海边堆城堡"},
    {"小鱼游啊游", "小火车出发啦"},
};
static const char *const TALES[] = {
    "从前，有一只小兔子，它怕黑，就提着灯笼去找月亮。月亮说，别怕，我陪你一起走。",
    "小猪想盖一座房子。它搬来一块砖，又搬来一块砖。风来啦，呼，房子一动也不动。",
    "小青蛙想学唱歌。它对着星星唱，呱。星星眨眨眼睛说，真好听，再唱一首吧。",
};
static int count(kids_media_t k) { return empty ? 0 : k == KIDS_SHOW ? 2 : 3; }
static const char *title(kids_media_t k, int i) { return TITLES[k][i]; }
static const lv_image_dsc_t *cover(kids_media_t k, int i) { return art((k == KIDS_STORY ? ART_STORY_0 : ART_PHOTO_0) + i); }

static void media(kids_media_t k, int i, kids_cmd_t cmd)
{
    if (k != KIDS_STORY) return;
    js_say(cmd == KIDS_PLAY ? TALES[i] : "");
    playing = cmd == KIDS_PLAY;
    if (cmd == KIDS_STOP) story_ms = 0;
}

static void swim(void *o, int32_t v) { lv_obj_set_pos(o, 380 - v, 150 + 34 * lv_trigo_sin((int16_t)(v % 360)) / 32768); }
static void ride(void *o, int32_t v) { lv_obj_set_pos(o, v - 240, 190 + (v / 6) % 2); }
static void show_view(lv_obj_t *stage, int i)
{
    ui_img(stage, art(ART_SHOW_0 + i), 0, 0);
    lv_obj_t *o = ui_img(stage, art(ART_SHOW_FISH + i), 0, 0);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, o);
    lv_anim_set_exec_cb(&a, i ? ride : swim);
    lv_anim_set_values(&a, i ? 90 : 60, i ? 620 : 540);
    lv_anim_set_duration(&a, 6000);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&a);
}
static void sfx(kids_sfx_t id) { js_sfx((int)id); }
static void setting(kids_setting_t id, int v) { js_setting((int)id, v); }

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
EXPORT(ui_boot) void ui_boot(const void *art_bin, uint32_t seed)
{
    static const kids_host_t host = {js_say, sfx, js_talk, count, title, cover, media, show_view, setting};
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
    kids_ui_init(&host, art_bin);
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
    lv_timer_handler();
    return dirty_px;
}
EXPORT(ui_fb) uint16_t *ui_fb(void) { return fb; }
EXPORT(ui_touch) void ui_touch(int x, int y, int pressed) { touch.x = x; touch.y = y; down = pressed; }
EXPORT(ui_open) int ui_open(int app)
{
    static const char *const N[] = {"home", "story", "game", "album", "show"};
    return kids_ui_open(N[app]);
}
EXPORT(ui_current) const char *ui_current(void) { return kids_ui_current(); }
EXPORT(ui_voice) void ui_voice(int s) { kids_ui_voice((kids_voice_t)s); }
EXPORT(ui_level) void ui_level(int v) { kids_ui_voice_level(v); }
EXPORT(ui_theme) void ui_theme(int i) { kids_ui_theme(i ? "persimmon" : "strawberry"); }
EXPORT(ui_code) void ui_code(int on) { if (on) kids_ui_activation("580316"); else kids_ui_notice(NULL, NULL); }
EXPORT(ui_empty) void ui_empty(int on) { empty = on; }      /* 模拟没插 SD 卡 */
EXPORT(ui_offline) void ui_offline(int on) { kids_ui_offline(on); }
EXPORT(ui_bedtime) void ui_bedtime(int on) { kids_ui_bedtime(on); }
EXPORT(ui_time_up) void ui_time_up(int on) { kids_ui_time_up(on); }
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
