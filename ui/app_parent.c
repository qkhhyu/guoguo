/* 家长设置：先做一道算术题，再用圆形旋钮调。全界面只有这里有文字。 */
#include "ui_internal.h"

typedef struct { const char *title, *unit; int min, max, step; } dial_t;
static const dial_t DIAL[KIDS_SET_COUNT] = {
    [KIDS_SET_VOLUME] = {"最大音量", "%", 20, 80, 5},
    [KIDS_SET_MINUTES] = {"每天玩多久", "分钟", 10, 90, 5},
    [KIDS_SET_BEDTIME] = {"晚安时间", "之后只能听故事", 18 * 60, 22 * 60, 15},
    [KIDS_SET_THEME] = {"选小伙伴", "", 0, THEME_COUNT - 1, 1},
};
#define PAPER 0xFFF6E6
#define INK 0x3A1D10

static lv_obj_t *root_, *value, *title, *unit, *arc, *fruit[THEME_COUNT];
static int page, answer;

static lv_obj_t *text(lv_obj_t *p, const lv_font_t *font, uint32_t color, int y, const char *s)
{
    lv_obj_t *l = lv_label_create(p);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
    lv_label_set_text(l, s);
    lv_obj_align(l, LV_ALIGN_TOP_MID, 0, y);
    return l;
}

static void refresh(void)
{
    const dial_t *d = &DIAL[page];
    const int v = S.set[page];
    if (page == KIDS_SET_BEDTIME) lv_label_set_text_fmt(value, "%d:%02d", v / 60, v % 60);
    else lv_label_set_text_fmt(value, "%d", v);
    const bool pick_friend = page == KIDS_SET_THEME;
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, pick_friend ? 54 : 82);
    ui_show(arc, !pick_friend);
    ui_show(value, !pick_friend);
    ui_show(unit, !pick_friend);
    for (int i = 0; i < THEME_COUNT; i++) {
        ui_show(fruit[i], pick_friend);
        lv_obj_set_style_border_width(fruit[i], i == theme_index() ? 6 : 0, 0);
    }
    lv_label_set_text_static(title, d->title);
    lv_label_set_text_static(unit, d->unit);
}

static void changed(lv_event_t *e)
{
    LV_UNUSED(e);
    const dial_t *d = &DIAL[page];
    const int v = d->min + (lv_arc_get_value(arc) * d->step);
    if (v == S.set[page]) return;
    S.set[page] = v;
    H->setting(page, v);
    refresh();
}

static void load(int i)
{
    page = (i + KIDS_SET_COUNT) % KIDS_SET_COUNT;
    const dial_t *d = &DIAL[page];
    lv_arc_set_range(arc, 0, (d->max - d->min) / d->step);
    lv_arc_set_value(arc, (S.set[page] - d->min) / d->step);
    refresh();
}
static void turn(lv_event_t *e)
{
    H->sfx(KIDS_SFX_TAP);
    load(page + (int)(intptr_t)lv_event_get_user_data(e));
}

static void dials(void);
static void choose(lv_event_t *e)
{
    const int i = (int)(intptr_t)lv_event_get_user_data(e);
    H->sfx(KIDS_SFX_STAR);
    if (!theme_set(i)) return;
    S.set[KIDS_SET_THEME] = i;
    H->setting(KIDS_SET_THEME, i);
    ui_iris(T->main, dials);      /* 重画本页，换成新角色的颜色 */
}

static void chevron(int cx, int dir)
{
    lv_obj_t *b = ui_dot(root_, cx, 262, 60, 60, 0xFFE3BD);
    lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(b, turn, LV_EVENT_CLICKED, (void *)(intptr_t)dir);
    text(b, &font_cn_26, INK, 13, dir > 0 ? ">" : "<");
}

static void dials(void)
{
    lv_obj_clean(root_);
    ui_dot(root_, MID, MID, SCR, SCR, PAPER);
    arc = lv_arc_create(root_);
    lv_obj_remove_style_all(arc);
    ui_center(arc, MID, MID, 324, 324);
    lv_arc_set_bg_angles(arc, 150, 30);
    lv_obj_set_style_arc_width(arc, 26, LV_PART_MAIN);
    lv_obj_set_style_arc_color(arc, lv_color_hex(0xF3DDBB), LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(arc, true, LV_PART_MAIN);
    lv_obj_set_style_arc_width(arc, 26, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(arc, lv_color_hex(T->main), LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(arc, true, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(arc, lv_color_white(), LV_PART_KNOB);
    lv_obj_set_style_bg_opa(arc, LV_OPA_COVER, LV_PART_KNOB);
    lv_obj_set_style_radius(arc, LV_RADIUS_CIRCLE, LV_PART_KNOB);
    lv_obj_set_style_pad_all(arc, 7, LV_PART_KNOB);
    lv_obj_set_style_border_width(arc, 5, LV_PART_KNOB);
    lv_obj_set_style_border_color(arc, lv_color_hex(T->main), LV_PART_KNOB);
    lv_obj_add_flag(arc, LV_OBJ_FLAG_ADV_HITTEST);
    lv_obj_add_event_cb(arc, changed, LV_EVENT_VALUE_CHANGED, NULL);
    title = text(root_, &font_cn_26, INK, 82, "");
    value = text(root_, &font_num_64, T->main, 126, "");
    unit = text(root_, &font_cn_26, 0x8A6A50, 194, "");
    for (int i = 0; i < THEME_COUNT; i++) {
        fruit[i] = ui_dot(root_, 108 + i * 144, 164, 136, 136, 0xFFE3BD);
        lv_obj_set_style_border_color(fruit[i], lv_color_hex(THEMES[i].main), 0);
        lv_obj_add_flag(fruit[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(fruit[i], choose, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        lv_obj_align(ui_img(fruit[i], art(THEMES[i].mini), 0, 0), LV_ALIGN_CENTER, 0, -2);
    }
    chevron(128, -1);
    chevron(232, 1);
    load(page);
    ui_add_home_button(root_);
}

static void pick(lv_event_t *e)
{
    H->sfx(KIDS_SFX_TAP);
    if ((int)(intptr_t)lv_event_get_user_data(e) == answer) ui_iris(T->main, dials);
    else ui_go(&APP_HOME);
}

static void parent_open(lv_obj_t *root)
{
    root_ = root;
    page = 0;
    ui_dot(root, MID, MID, SCR, SCR, PAPER);
    const int a = (int)lv_rand(6, 9), b = (int)lv_rand(5, 9);
    answer = a + b;
    text(root, &font_cn_26, INK, 62, "请大人来回答");
    lv_label_set_text_fmt(text(root, &font_num_64, T->main, 104, ""), "%d+%d", a, b);
    const int slot = (int)lv_rand(0, 2);
    for (int i = 0; i < 3; i++) {
        const int n = answer + i - slot;
        lv_obj_t *o = ui_dot(root, 92 + i * 88, 236, 76, 76, 0xFFE3BD);
        lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(o, pick, LV_EVENT_CLICKED, (void *)(intptr_t)n);
        lv_label_set_text_fmt(text(o, &font_cn_26, INK, 21, ""), "%d", n);
    }
}

/* 激活卡片放在这里，是因为字库只收集本文件里的字 */
void kids_ui_activation(const char *code)
{
    lv_obj_t *o = ui_notice_open();
    text(o, &font_cn_26, INK, 58, "请大人来激活");
    text(o, &font_num_64, T->main, 108, code);
    text(o, &font_cn_26, 0x8A6A50, 192, "打开 xiaozhi.me");
    text(o, &font_cn_26, 0x8A6A50, 228, "添加设备 输入数字");
}

const app_def_t APP_PARENT = {.name = "parent", .home_button = true, .open = parent_open};
