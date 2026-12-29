/* 听故事：封面横滑，点一下就讲。进度不用进度条，用月亮：故事越讲，月亮越圆。 */
#include "ui_internal.h"

#define MOON 192
#define MOON_Y 150
#define SKY 0x24316E

static lv_obj_t *root_, *view, *shade, *btn;
static int index_;
static bool playing, held;      /* held：因为孩子和小伙伴说话而暂停 */

static void build(lv_obj_t *page, int i) { ui_img(page, H->cover(KIDS_STORY, i), 0, 0); }
static void settle(int i) { index_ = i; H->say(H->title(KIDS_STORY, i)); }

static void set_playing(bool on)
{
    playing = on;
    ui_show(btn, !on);
    H->media(KIDS_STORY, index_, on ? KIDS_PLAY : KIDS_PAUSE);
}

static void view_clicked(lv_event_t *e)
{
    LV_UNUSED(e);
    H->sfx(KIDS_SFX_TAP);
    held = false;
    set_playing(!playing);
}

static void to_view(void)
{
    lv_obj_clean(root_);
    view = ui_layer(root_, 0, 0, SCR, SCR);
    lv_obj_add_flag(view, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(view, view_clicked, LV_EVENT_CLICKED, NULL);
    ui_img(view, art(ART_BG_NIGHT), 0, 0);
    ui_dot(view, MID, MOON_Y, MOON + 6, MOON + 6, 0x33428A);                       /* 还没亮的月亮留一圈淡淡的边 */
    ui_img(view, art(ART_MOON_DISC), MID - MOON / 2, MOON_Y - MOON / 2);
    shade = ui_dot(view, MID, MOON_Y, MOON + 2, MOON + 2, SKY);                    /* 和天空同色的圆慢慢移开，月亮就圆了 */
    btn = ui_img(view, art(ART_BTN_PLAY), MID - 60, MOON_Y - 60);
    set_playing(true);
    ui_add_home_button(root_);
}

static void tap(int i, lv_point_t p)
{
    LV_UNUSED(p);
    H->sfx(KIDS_SFX_TAP);
    index_ = i;
    ui_iris(SKY, to_view);
}

static void covers(void)
{
    if (view) { lv_obj_clean(root_); view = NULL; }
    if (H->count(KIDS_STORY) == 0) { ui_img(root_, art(ART_BG_NIGHT), 0, 0); return; }
    if (index_ >= H->count(KIDS_STORY)) index_ = 0;
    const pager_def_t def = {.count = H->count(KIDS_STORY), .build = build, .settle = settle, .tap = tap};
    pager_create(root_, &def, index_);
}

static void back_to_covers(void)
{
    covers();
    ui_add_home_button(root_);
}

static void story_open(lv_obj_t *root)
{
    root_ = root;
    view = NULL;
    playing = false;
    index_ = 0;
    covers();
    H->say(H->count(KIDS_STORY) ? H->title(KIDS_STORY, index_) : "还没有故事，请爸爸妈妈放一些进来吧");
}

static void story_pause(void)
{
    if (!view || !playing) return;
    set_playing(false);
    held = true;
}
static void story_resume(void)
{
    if (view && held) set_playing(true);
    held = false;
}

static void story_close(void)
{
    if (view) H->media(KIDS_STORY, index_, KIDS_STOP);
    view = NULL;
    held = false;
}

void story_progress(int permille)
{
    if (view) lv_obj_set_x(shade, MID - (MOON + 2) / 2 - (MOON + 4) * LV_CLAMP(0, permille, 1000) / 1000);
}

static void leave(lv_timer_t *t)
{
    LV_UNUSED(t);
    if (view && !playing && !ui_busy()) ui_iris(SKY, back_to_covers);
}

void story_ended(void)
{
    if (!view) return;
    playing = false;
    story_progress(1000);
    static const uint32_t GOLD[] = {0xFFE39A, 0xFFFFFF, 0xF2BF5A};
    ui_burst(view, MID, MOON_Y, GOLD, 3, 16, 160);
    H->sfx(KIDS_SFX_STAR);
    H->say("月亮圆啦，故事讲完啦");
    lv_timer_t *t = lv_timer_create(leave, 3500, NULL);
    lv_timer_set_repeat_count(t, 1);
}

const app_def_t APP_STORY = {.name = "story", .color = SKY, .home_button = true, .open = story_open, .pause = story_pause, .resume = story_resume, .close = story_close};
