/* 相册和小剧场 */
#include "ui_internal.h"

/* ---------- 相册：横滑看照片，点一下送爱心 ---------- */
static lv_obj_t *album;

static void heart_done(lv_anim_t *a) { lv_obj_delete_async(a->var); }

static void photo_tap(int i, lv_point_t p)
{
    LV_UNUSED(i);
    H->sfx(KIDS_SFX_STAR);
    for (int k = 0; k < 4; k++) {
        const int x = LV_CLAMP(40, p.x, 320) - 24 + (int)lv_rand(0, 90) - 45, y = LV_CLAMP(110, p.y, 300) - 24;
        ui_anim(ui_img(album, art(ART_HEART), x, y), ui_anim_y, y, y - (int)lv_rand(90, 160), (int)lv_rand(700, 1100), k * 70, NULL, heart_done);
    }
}
static void photo_build(lv_obj_t *page, int i) { ui_img(page, H->cover(KIDS_PHOTO, i), 0, 0); }
static void photo_settle(int i) { H->say(H->title(KIDS_PHOTO, i)); }

static void album_open(lv_obj_t *root)
{
    album = root;
    H->sfx(KIDS_SFX_SHUTTER);
    if (H->count(KIDS_PHOTO) == 0) {
        ui_img(root, art(ART_BG_BEACH), 0, 0);
        H->say("还没有照片，请爸爸妈妈放一些进来吧");
        return;
    }
    const pager_def_t def = {.count = H->count(KIDS_PHOTO), .build = photo_build, .settle = photo_settle, .tap = photo_tap};
    pager_create(root, &def, 0);
}
const app_def_t APP_ALBUM = {.name = "album", .color = 0x2B2F3A, .home_button = true, .open = album_open};

/* ---------- 小剧场：没有菜单。幕布拉开就在演，左右滑换一个，幕布会先合上，正好盖住读文件的时间 ---------- */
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
    playing = on;
    ui_show(btn, !on);
    H->media(KIDS_SHOW, show_i, on ? KIDS_PLAY : KIDS_PAUSE);
}

static void raise_curtain(int delay)
{
    lv_obj_clean(stage);
    H->show_view(stage, show_i);
    play(true);
    H->sfx(KIDS_SFX_CURTAIN);
    ui_anim(stage, curtain_x, 0, 186, 900, delay, lv_anim_path_ease_in_out, opened);
}

static void dropped(lv_anim_t *a)
{
    LV_UNUSED(a);
    const int n = H->count(KIDS_SHOW);
    H->media(KIDS_SHOW, show_i, KIDS_STOP);
    show_i = (show_i + swipe + n) % n;
    H->say(H->title(KIDS_SHOW, show_i));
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
    if (H->count(KIDS_SHOW) == 0) { H->say("还没有动画，请爸爸妈妈放一些进来吧"); return; }
    if (show_i >= H->count(KIDS_SHOW)) show_i = 0;
    raise_curtain(450);
}
static void show_pause(void) { held = playing; if (playing) play(false); }
static void show_resume(void) { if (held) play(true); held = false; }
static void show_close(void) { H->media(KIDS_SHOW, show_i, KIDS_STOP); playing = held = false; }

void show_ended(void) { if (open_) drop_curtain(1); }

const app_def_t APP_SHOW = {.name = "show", .color = 0x8C1D29, .home_button = true, .open = show_open, .pause = show_pause, .resume = show_resume, .close = show_close};
