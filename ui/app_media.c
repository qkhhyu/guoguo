/* 相册和小剧场 */
#include "ui_internal.h"

/* ---------- 相册：横滑看照片，点一下送爱心。照片铺满整个屏幕，小伙伴待几秒就躲起来，点一下照片又回来。
 * 按住 3 秒，照片缩成完整的一张，再点一下放回来。这是给大人看的：竖着拍的照片铺满时，上下和四个角看不到。
 * 不用两指捏合，因为屏幕只认得一根手指；也不用点一下，孩子翻照片时太容易误触 ---------- */
static lv_obj_t *album, *photos;
static lv_timer_t *reader;
static int ahead;      /* 旁边两张读了几张 */

static void heart_done(lv_anim_t *a) { lv_obj_delete_async(a->var); }

static lv_obj_t *shown(void) { return lv_obj_get_child(pager_page(photos), 0); }

static void photo_tap(int i, lv_point_t p)
{
    LV_UNUSED(i);
    ui_full_screen(true);
    if (photo_zoom(shown(), false)) { H->sfx(KIDS_SFX_SWIPE); return; }
    H->sfx(KIDS_SFX_STAR);
    for (int k = 0; k < 4; k++) {
        const int x = LV_CLAMP(40, p.x, 320) - 24 + (int)lv_rand(0, 90) - 45, y = LV_CLAMP(110, p.y, 300) - 24;
        ui_anim(ui_img(album, art(ART_HEART), x, y), ui_anim_y, y, y - (int)lv_rand(90, 160), (int)lv_rand(700, 1100), k * 70, NULL, heart_done);
    }
}
static void photo_hold(int i, lv_point_t p)
{
    LV_UNUSED(i);
    LV_UNUSED(p);
    if (photo_zoom(shown(), true)) H->sfx(KIDS_SFX_SWIPE);
}
static void photo_build(lv_obj_t *page, int i) { photo_create(page, KIDS_PHOTO, i); }
static void photo_settle(int i) { ahead = 0; media_announce(KIDS_PHOTO, i); }

/* 趁孩子没碰屏幕，先把左右两张读好，滑过去就不用等。先提一下正在看的这张，免得它被挤掉 */
static void read_ahead(lv_timer_t *t)
{
    LV_UNUSED(t);
    if (ahead == 2 || ui_busy() || lv_display_get_inactive_time(NULL) < 500) return;
    const int n = media_count(KIDS_PHOTO), i = pager_index(photos);
    media_cover(KIDS_PHOTO, i);
    media_cover(KIDS_PHOTO, (i + (ahead++ ? 1 : n - 1)) % n);
}

static void album_open(lv_obj_t *root)
{
    album = root;
    H->sfx(KIDS_SFX_SHUTTER);
    const pager_def_t def = {.count = media_count(KIDS_PHOTO), .build = photo_build, .settle = photo_settle, .tap = photo_tap,
                             .hold = photo_hold, .hold_ms = 3000, .tap_ms = 400};      /* 不到半秒就冒爱心，孩子看到了会松手，不会一直按到 3 秒 */
    photos = pager_create(root, &def, 0);
    ahead = 0;
    reader = lv_timer_create(read_ahead, 200, NULL);
    ui_full_screen(true);
}
static void album_close(void) { lv_timer_delete(reader); }
const app_def_t APP_ALBUM = {.name = "album", .color = 0x2B2F3A, .home_button = true, .open = album_open, .close = album_close};

/* ---------- 小剧场：没有菜单。幕布拉开就在演，左右滑换一个，幕布会先合上，正好盖住读文件的时间。
 * 演的时候铺满整个屏幕，小伙伴躲起来；点一下停住，它就回来 ---------- */
static lv_obj_t *stage, *cur_l, *cur_r, *btn;
static int show_i, start_x, swipe;
static bool playing, open_, held;

static void curtain_x(void *o, int32_t v)      /* v：每边拉开的距离 */
{
    LV_UNUSED(o);
    lv_obj_set_x(cur_l, -4 - v);
    lv_obj_set_x(cur_r, 180 + v);
}
static void opened(lv_anim_t *a) { LV_UNUSED(a); open_ = true; }

static void play(bool on)
{
    if (on != playing) ui_full_screen(on);
    playing = on;
    ui_show(btn, !on);
    media_play(KIDS_SHOW, show_i, on ? KIDS_PLAY : KIDS_PAUSE);
}

static void raise_curtain(int delay)
{
    lv_obj_clean(stage);
    media_view(stage, show_i);
    play(true);
    H->sfx(KIDS_SFX_CURTAIN);
    ui_anim(stage, curtain_x, 0, 186, 900, delay, lv_anim_path_ease_in_out, opened);
}

static void dropped(lv_anim_t *a)
{
    LV_UNUSED(a);
    const int n = media_count(KIDS_SHOW);
    media_play(KIDS_SHOW, show_i, KIDS_STOP);
    show_i = (show_i + swipe + n) % n;
    media_announce(KIDS_SHOW, show_i);
    raise_curtain(500);
}

static void drop_curtain(int dir)
{
    swipe = dir;
    open_ = false;
    H->sfx(KIDS_SFX_CURTAIN);
    ui_anim(stage, curtain_x, 186, 0, 600, 0, lv_anim_path_ease_in_out, dropped);
}

static void show_touch(lv_event_t *e)
{
    lv_point_t p;
    lv_indev_get_point(lv_indev_active(), &p);
    if (lv_event_get_code(e) == LV_EVENT_PRESSED) { start_x = p.x; return; }
    if (!open_ || ui_busy()) return;
    const int dx = p.x - start_x;
    if (LV_ABS(dx) > 40) { drop_curtain(dx < 0 ? 1 : -1); return; }
    H->sfx(KIDS_SFX_TAP);
    play(!playing);
}

static void show_open(lv_obj_t *root)
{
    open_ = false;
    lv_obj_add_flag(root, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(root, show_touch, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(root, show_touch, LV_EVENT_RELEASED, NULL);
    stage = ui_layer(root, 0, 0, SCR, SCR);
    btn = ui_img(root, art(ART_BTN_PLAY), MID - 60, MID - 60);
    ui_show(btn, false);
    cur_l = ui_img(root, art(ART_CURTAIN_L), -4, 0);
    cur_r = ui_img(root, art(ART_CURTAIN_R), 180, 0);
    if (show_i >= media_count(KIDS_SHOW)) show_i = 0;
    raise_curtain(450);
}
static void show_pause(void)
{
    if (!playing) return;
    play(false);
    ui_show(btn, false);      /* 停下来是为了聊天，不用请孩子点播放 */
    held = true;
}
static void show_resume(void) { if (held) play(true); held = false; }
static bool show_busy(void) { return playing && lv_display_get_inactive_time(NULL) < 10 * 60 * 1000; }      /* 一个接一个放不完，十分钟没人碰就当没人在看 */
static void show_close(void) { media_play(KIDS_SHOW, show_i, KIDS_STOP); playing = held = false; }

void show_ended(void) { if (open_) drop_curtain(1); }

const app_def_t APP_SHOW = {.name = "show", .color = 0x8C1D29, .home_button = true, .open = show_open, .pause = show_pause, .resume = show_resume, .close = show_close, .busy = show_busy};
