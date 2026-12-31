/* 应用切换、转场、对话浮层和通用小工具 */
#include <string.h>
#include "ui_internal.h"

const kids_host_t *H;
ui_state_t S = {.set = {60, 40, 20 * 60 + 30, 0, 75, 1}, .st = {.battery = -1, .minute = -1}};

static const app_def_t *const APPS[] = {&APP_HOME, &APP_STORY, &APP_STARS, &APP_GARDEN, &APP_GAME, &APP_ALBUM, &APP_SHOW, &APP_PARENT};
static const app_def_t *cur, *next;
static lv_obj_t *root, *iris, *visit, *buddy, *notice;      /* visit：被喊来的小伙伴；buddy：点了回桌面的那个 */
static void (*iris_mid)(void);

/* ---------- 小工具 ---------- */
lv_obj_t *ui_layer(lv_obj_t *parent, int x, int y, int w, int h)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    return o;
}

void ui_center(lv_obj_t *o, int cx, int cy, int w, int h)
{
    lv_obj_set_pos(o, cx - w / 2, cy - h / 2);
    lv_obj_set_size(o, w, h);
}

lv_obj_t *ui_dot(lv_obj_t *parent, int cx, int cy, int w, int h, uint32_t color)
{
    lv_obj_t *o = ui_layer(parent, cx - w / 2, cy - h / 2, w, h);
    lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    return o;
}

lv_obj_t *ui_img(lv_obj_t *parent, const lv_image_dsc_t *src, int x, int y)
{
    lv_obj_t *o = lv_image_create(parent);
    lv_image_set_src(o, src);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_pos(o, x, y);
    return o;
}

lv_obj_t *ui_ring(lv_obj_t *parent, int cx, int cy, int d, int width, int a0, int a1, uint32_t color)
{
    lv_obj_t *o = lv_arc_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
    ui_center(o, cx, cy, d, d);
    lv_arc_set_bg_angles(o, a0, a1);
    lv_obj_set_style_arc_width(o, width, 0);
    lv_obj_set_style_arc_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_arc_rounded(o, true, 0);
    lv_obj_set_style_arc_opa(o, LV_OPA_TRANSP, LV_PART_INDICATOR);
    return o;
}

void ui_show(lv_obj_t *o, bool on)
{
    if (lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN) != on) return;   /* 状态没变就不触发重绘 */
    if (on) lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}

void ui_anim_y(void *o, int32_t v) { lv_obj_set_y(o, v); }
void ui_anim_x(void *o, int32_t v) { lv_obj_set_x(o, v); }

void ui_anim(void *var, lv_anim_exec_xcb_t cb, int from, int to, int ms, int delay, lv_anim_path_cb_t path, lv_anim_completed_cb_t done)
{
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, var);
    lv_anim_set_exec_cb(&a, cb);
    lv_anim_set_values(&a, from, to);
    lv_anim_set_duration(&a, ms);
    lv_anim_set_delay(&a, delay);
    lv_anim_set_path_cb(&a, path ? path : lv_anim_path_ease_out);
    lv_anim_set_completed_cb(&a, done);
    lv_anim_start(&a);
}

static void burst_done(lv_anim_t *a) { lv_obj_delete_async(a->var); }

void ui_burst(lv_obj_t *parent, int cx, int cy, const uint32_t *colors, int n_colors, int count, int reach)
{
    for (int i = 0; i < count; i++) {
        const int ang = i * 360 / count + (int)lv_rand(0, 20), dist = reach * (int)lv_rand(70, 110) / 100, d = (int)lv_rand(8, 16);
        lv_obj_t *o = ui_dot(parent, cx, cy, d, d, colors[i % n_colors]);
        const int x = cx - d / 2, y = cy - d / 2;
        ui_anim(o, ui_anim_x, x, x + dist * lv_trigo_cos(ang) / 32768, 420, 0, NULL, NULL);
        ui_anim(o, ui_anim_y, y, y + dist * lv_trigo_sin(ang) / 32768, 420, 0, NULL, burst_done);
    }
}

/* ---------- 光圈转场 ---------- */
static void iris_width(void *o, int32_t v) { lv_obj_set_style_border_width(o, v, 0); }
static void iris_open_done(lv_anim_t *a)
{
    lv_obj_delete_async(a->var);
    iris = NULL;
    if (next) { const app_def_t *n = next; next = NULL; ui_go(n); }   /* 转场中又收到了新的打开请求 */
}
static void visit_place(void);
static void iris_closed(lv_anim_t *a)
{
    iris_mid();
    if (visit) visit_place();      /* 换画面时正好有人喊它：新画面也要先停下来 */
    ui_anim(a->var, iris_width, 186, 0, 260, 60, lv_anim_path_ease_in, iris_open_done);
}

void ui_iris(uint32_t color, void (*mid)(void))
{
    if (iris) return;
    iris_mid = mid;
    iris = ui_layer(lv_layer_top(), -6, -6, SCR + 12, SCR + 12);
    lv_obj_set_style_radius(iris, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_color(iris, lv_color_hex(color), 0);
    lv_obj_set_style_border_width(iris, 0, 0);
    ui_anim(iris, iris_width, 0, 186, 220, 0, lv_anim_path_ease_out, iris_closed);
}

bool ui_busy(void) { return iris != NULL; }

/* ---------- 屏幕下面的小伙伴 ---------- */
#define STAY 4000       /* 画面要铺满时，它待多久才躲起来 */
static const app_def_t *target;      /* 正要换过去的应用 */
static lv_timer_t *hiding;
static int buddy_y;

lv_obj_t *ui_add_friend_button(lv_obj_t *parent, lv_event_cb_t clicked)
{
    const lv_image_dsc_t *im = art(T->button);
    const int h = im->header.h, top = LV_MIN(SCR + 6 - h, SCR - 80);
    lv_obj_t *o = ui_layer(parent, MID - 80, top, 160, SCR + 20 - top);      /* 图和能点的地方装在一起，好一起躲下去 */
    ui_img(o, im, 14, SCR + 6 - h - top);
    lv_obj_t *b = ui_layer(o, 14, SCR - 66 - top, 132, 72);      /* 能点的只有脑袋，免得碰到耳朵就退出 */
    lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_ext_click_area(b, 14);
    lv_obj_add_event_cb(b, clicked, LV_EVENT_CLICKED, NULL);
    return o;
}

static void home_clicked(lv_event_t *e)
{
    LV_UNUSED(e);
    H->sfx(KIDS_SFX_TAP);
    ui_go(&APP_HOME);
}
static void buddy_gone(lv_event_t *e) { if (lv_event_get_target(e) == buddy) buddy = NULL; }

void ui_add_home_button(lv_obj_t *parent)
{
    buddy = ui_add_friend_button(parent, home_clicked);
    buddy_y = LV_MIN(SCR + 6 - (int)art(T->button)->header.h, SCR - 80);
    lv_obj_add_event_cb(buddy, buddy_gone, LV_EVENT_DELETE, NULL);
}

static void buddy_slide(bool up)
{
    if (!buddy) return;
    const int from = lv_obj_get_y(buddy), to = up ? buddy_y : SCR;
    if (from != to) ui_anim(buddy, ui_anim_y, from, to, up ? 280 : 420, 0, up ? lv_anim_path_overshoot : lv_anim_path_ease_in, NULL);
}
static void hide(lv_timer_t *t) { LV_UNUSED(t); hiding = NULL; buddy_slide(false); }

void ui_full_screen(bool on)
{
    if (hiding) lv_timer_delete(hiding);
    hiding = on ? lv_timer_create(hide, STAY, NULL) : NULL;
    if (hiding) lv_timer_set_repeat_count(hiding, 1);
    buddy_slide(true);
}

/* ---------- 在别的应用里喊它 ---------- */
static void visit_remove(void)
{
    if (visit) lv_obj_delete(visit);
    visit = NULL;
}
static void visit_gone(lv_anim_t *a) { LV_UNUSED(a); visit_remove(); }
static void visit_clicked(lv_event_t *e)
{
    LV_UNUSED(e);
    H->sfx(KIDS_SFX_TAP);
    ui_hang_up();
}

/* 应用停下来等它聊完。这时点哪里都算“不聊了”，不会碰到下面的东西 */
static void visit_place(void)
{
    if (S.voice == KIDS_VOICE_IDLE) return;
    if (cur->pause) cur->pause();
    if (buddy) ui_show(buddy, false);
    lv_obj_add_flag(visit, LV_OBJ_FLAG_CLICKABLE);
    if (iris) lv_obj_move_foreground(iris);
}

static void visit_start(void)
{
    if (!visit) {      /* 还在的话，是刚要走又被喊回来 */
        visit = friend_visit(lv_layer_top());
        lv_obj_add_event_cb(visit, visit_clicked, LV_EVENT_CLICKED, NULL);
    }
    visit_place();
    ui_anim(visit, friend_sink, SCR - T->visit_y, 0, 320, 0, lv_anim_path_overshoot, NULL);
}

static void visit_end(void)
{
    if (buddy) ui_show(buddy, true);
    if (cur->resume && !target) cur->resume();      /* 正要换应用，就不用接着放了 */
    if (iris) { visit_remove(); return; }
    lv_obj_remove_flag(visit, LV_OBJ_FLAG_CLICKABLE);
    ui_anim(visit, friend_sink, 0, SCR - T->visit_y, 220, 0, lv_anim_path_ease_in, visit_gone);
}

void ui_hang_up(void)
{
    if (S.voice == KIDS_VOICE_IDLE) return;
    H->hang_up();
    kids_ui_voice(KIDS_VOICE_IDLE);
}

void ui_tell_offline(void) { talk_tell("我现在连不上网，不能聊天。往左滑，听故事、玩游戏都可以"); }
void ui_tell_tired(void) { talk_tell("我困啦，明天再来找我玩吧"); }

/* ---------- 应用切换 ---------- */
void ui_not_for_kids(void)
{
    H->say("这里是大人用的，我们去玩吧");
    ui_go(&APP_HOME);
}

/* ---------- 给大人看的提示卡 ----------
 * 孩子正在玩时不弹出来，回到桌面才显示；点下面的小伙伴就收起来。没联网也不能挡着孩子玩。 */
typedef enum { NOTE_TEXT, NOTE_CODE, NOTE_HOTSPOT } note_kind_t;
static char note[240];
static note_kind_t note_kind;
static bool note_waiting;

bool ui_for_adults(void) { return cur == &APP_PARENT || notice; }

static void notice_close(void)
{
    if (notice) lv_obj_delete(notice);
    notice = NULL;
}

static void notice_clicked(lv_event_t *e)
{
    LV_UNUSED(e);
    H->sfx(KIDS_SFX_TAP);
    if (notice) lv_obj_delete_async(notice);      /* 正在处理它里面按钮的点击，不能当场删 */
    notice = NULL;
    if (note_kind == NOTE_HOTSPOT) H->wifi_setup(false);      /* 不换了，连回原来的 Wi-Fi */
}

static void notice_show(void)
{
    notice_close();
    note_waiting = false;
    notice = ui_dot(lv_layer_top(), MID, MID, SCR, SCR, 0xFFF6E6);
    lv_obj_add_flag(notice, LV_OBJ_FLAG_CLICKABLE);      /* 挡住下面的触摸 */
    ui_add_friend_button(notice, notice_clicked);
    if (iris) lv_obj_move_foreground(iris);
    if (note_kind == NOTE_CODE) { parent_activation_card(notice, note); return; }
    if (note_kind == NOTE_HOTSPOT) { parent_hotspot_card(notice, note); return; }
    lv_obj_t *l = lv_label_create(notice);
    lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_width(l, 262);
    lv_obj_set_style_text_font(l, font_all() ? font_all() : &font_cn_20, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(0x3A1D10), 0);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_line_space(l, 6, 0);
    lv_label_set_text(l, note);
    lv_obj_align(l, LV_ALIGN_CENTER, 0, -16);
}

static void notice_request(note_kind_t kind, const char *text)
{
    lv_strlcpy(note, text, sizeof(note));
    note_kind = kind;
    if ((cur == &APP_HOME || cur == &APP_PARENT) && !iris && !ui_asleep()) notice_show();
    else note_waiting = true;
}

static void app_switch(void)
{
    if (cur && cur->close) cur->close();
    if (root) lv_obj_delete(root);
    visit_remove();
    ui_full_screen(false);
    cur = target;
    target = NULL;
    root = ui_layer(lv_screen_active(), 0, 0, SCR, SCR);
    cur->open(root);
    if (cur->home_button) ui_add_home_button(root);
    if (S.voice != KIDS_VOICE_IDLE && cur != &APP_HOME) visit_start();      /* 刚点开应用就喊它 */
    if (ui_asleep()) {      /* 睡着时收起来，醒了再显示 */
        note_waiting |= notice != NULL;
        notice_close();
    } else if ((cur == &APP_HOME || cur == &APP_PARENT) && note_waiting) notice_show();
}

void ui_go(const app_def_t *app)
{
    if (iris) { next = app == target ? NULL : app; return; }      /* 正要换过去的就是它，不用再换一次 */
    target = app;
    ui_iris(app->color ? app->color : T->main, app_switch);
}

/* ---------- 对外接口 ---------- */
bool kids_ui_init(const kids_host_t *host, const void *art_bin, const void *font_bin)
{
    H = host;
    font_bind(font_bin);
    if (!art_bind(art_bin)) return false;
    lv_obj_set_style_bg_color(lv_screen_active(), lv_color_black(), 0);
    lv_obj_set_style_bg_opa(lv_screen_active(), LV_OPA_COVER, 0);
    lv_obj_remove_flag(lv_screen_active(), LV_OBJ_FLAG_SCROLLABLE);
    target = &APP_HOME;
    app_switch();
    rest_start();
    return true;
}

bool kids_ui_open(const char *app)
{
    for (size_t i = 0; i < sizeof(APPS) / sizeof(APPS[0]); i++) {
        if (APPS[i] == &APP_PARENT || strcmp(APPS[i]->name, app) != 0) continue;   /* 家长设置不能用语音打开 */
        if (S.time_up && APPS[i] != &APP_HOME) return false;
        if (S.bedtime && APPS[i] != &APP_HOME && APPS[i] != &APP_STORY) return false;
        rest_wake();
        ui_go(APPS[i]);
        ui_hang_up();
        return true;
    }
    return false;
}

const char *kids_ui_current(void) { return cur->name; }
bool kids_ui_playing(void) { return cur->busy && cur->busy(); }

void kids_ui_voice(kids_voice_t state)
{
    const bool before = S.voice != KIDS_VOICE_IDLE, now = state != KIDS_VOICE_IDLE;
    S.voice = state;
    if (now && !before) talk_start();
    if (now && rest_wake()) ui_go(&APP_HOME);
    if (state != KIDS_VOICE_SPEAKING && state != KIDS_VOICE_LISTENING) S.level = 0;
    if (cur == &APP_HOME) {
        if (now) home_show_friend();
    } else if (now && !before) visit_start();
    else if (before && !now && visit) visit_end();
}

/* 今天玩够了，和点小伙伴一样只说一句。夜里睡着了就不理：多半是大人在旁边说话 */
bool kids_ui_called(void)
{
    if (S.voice != KIDS_VOICE_IDLE) return true;
    if (S.time_up && cur == &APP_HOME && !ui_asleep()) ui_tell_tired();
    return !S.time_up && !(S.bedtime && ui_asleep());
}

void kids_ui_voice_level(int percent) { S.level = LV_CLAMP(0, percent, 100); }
void kids_ui_heard(const char *text) { if (S.voice != KIDS_VOICE_IDLE) talk_heard(text); }
void kids_ui_says(const char *text) { if (S.voice != KIDS_VOICE_IDLE) talk_says(text); }
void kids_ui_set(kids_setting_t id, int value)
{
    S.set[id] = value;
    if (id == KIDS_SET_THEME && theme_set(value)) ui_go(&APP_HOME);
}
bool kids_ui_theme(const char *id)
{
    const int i = theme_find(id);
    if (i < 0) return false;
    if (i != theme_index()) {
        kids_ui_set(KIDS_SET_THEME, i);
        H->setting(KIDS_SET_THEME, i);
    }
    return true;
}
const lv_image_dsc_t *kids_ui_blank_cover(void) { return art(ART_HOME_MOON); }
const char *kids_ui_theme_name(void) { return T->name; }
void kids_ui_offline(bool on)
{
    if (S.offline == on) return;
    S.offline = on;
    if (cur == &APP_PARENT) parent_status();
    if (on && S.voice == KIDS_VOICE_THINKING) {
        ui_hang_up();
        if (cur == &APP_HOME) ui_tell_offline();
    }
}

void kids_ui_notice(const char *text)
{
    if (text && text[0]) { notice_request(NOTE_TEXT, text); return; }
    note_waiting = false;
    notice_close();
}
void kids_ui_activation(const char *code) { notice_request(NOTE_CODE, code); }
void kids_ui_hotspot(const char *ssid) { notice_request(NOTE_HOTSPOT, ssid); }
void kids_ui_transfer(const char *address, const char *code) { if (cur == &APP_PARENT) parent_transfer(address, code); }
void kids_ui_about(const kids_about_t *info) { if (cur == &APP_PARENT) parent_about(info); }
void kids_ui_received(int files, int permille) { if (cur == &APP_PARENT) parent_received(files, permille); }

void kids_ui_status(const kids_status_t *st)
{
    static int warned = 100;      /* 上次提醒时是哪一档。每掉一档说一次，不反复催 */
    const int step = st->battery > 5 ? LOW_BATTERY : 5;
    if (st->battery < 0 || st->battery > LOW_BATTERY || st->charging) warned = 100;
    else if (S.voice == KIDS_VOICE_IDLE && !ui_asleep() && step < warned) {
        warned = step;
        H->say("我肚子饿啦，请大人给我充电吧");
    }
    const kids_status_t *o = &S.st;
    if (o->battery == st->battery && o->charging == st->charging && o->minute == st->minute && o->signal == st->signal && strcmp(o->ssid, st->ssid) == 0) return;
    S.st = *st;
    if (cur == &APP_HOME) home_status();
    else if (cur == &APP_PARENT) parent_status();
}
void kids_ui_story_progress(int permille) { if (cur == &APP_STORY) story_progress(permille); }
void kids_ui_media_ended(void)
{
    if (cur == &APP_STORY) story_ended();
    else if (cur == &APP_SHOW) show_ended();
}

void kids_ui_bedtime(bool on)
{
    if (S.bedtime == on) return;
    S.bedtime = on;
    if (cur != &APP_PARENT) ui_go(&APP_HOME);      /* 大人正在调设置，等他自己回桌面 */
}

void kids_ui_time_up(bool on)
{
    if (S.time_up == on) return;
    S.time_up = on;
    if (cur == &APP_PARENT) return;
    if (on) H->say("今天玩得真开心，让眼睛休息一下吧，明天见！");
    ui_go(&APP_HOME);
}
