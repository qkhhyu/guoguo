/* 家长设置。先答一道乘法题，进去是一圈圆按钮，中间是电量和时间。全界面只有这里有文字。
 * 小伙伴还是返回键：在小页里点它回到这一圈，在这一圈点它回桌面。 */
#include <string.h>
#include "ui_internal.h"

#define PAPER 0xFFF6E6
#define PEACH 0xFFE3BD
#define TRACK 0xF3DDBB
#define INK 0x3A1D10
#define SOFT 0x8A6A50

enum { P_VOLUME, P_BRIGHT, P_MINUTES, P_BEDTIME, DIALS, P_FRIEND = DIALS, P_NET, P_MEDIA, P_ABOUT, P_RING, P_GATE };

typedef struct { kids_setting_t id; const char *title, *unit; int min, max, step; } dial_t;
static const dial_t DIAL[DIALS] = {
    [P_VOLUME] = {KIDS_SET_VOLUME, "最大音量", "%", 0, 100, 5},      /* 0 是静音 */
    [P_BRIGHT] = {KIDS_SET_BRIGHT, "屏幕亮度", "%", 10, 100, 5},
    [P_MINUTES] = {KIDS_SET_MINUTES, "每天玩多久", "分钟", 10, 90, 5},
    [P_BEDTIME] = {KIDS_SET_BEDTIME, "晚安时间", "之后只能听故事", 18 * 60, 22 * 60, 15},
};
/* 角度从右边起顺时针，下面留给小伙伴 */
static const struct { const char *name; art_id_t icon; int page; int16_t angle; } RING[] = {
    {"声音", ART_ICON_SOUND, P_VOLUME, 150}, {"亮度", ART_ICON_SUN, P_BRIGHT, 190}, {"时间", ART_ICON_CLOCK, P_MINUTES, 230}, {"伙伴", ART_ICON_FRIEND, P_FRIEND, 270},
    {"网络", ART_ICON_WIFI, P_NET, 310}, {"内容", ART_ICON_MEDIA, P_MEDIA, 350}, {"关于", ART_ICON_ABOUT, P_ABOUT, 30},
};

static lv_obj_t *root_, *title, *value, *unit, *arc, *bars[4], *pal[THEME_COUNT], *info_[4];
static int page, shown;      /* 要去哪一页；画面上现在是哪一页，正在换就是 -1 */

/* ---------- 小工具 ---------- */
static lv_obj_t *text(lv_obj_t *p, const lv_font_t *font, uint32_t color, int cx, int y, const char *s)
{
    lv_obj_t *l = lv_label_create(p);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(l, s);
    lv_obj_align(l, LV_ALIGN_TOP_MID, cx - MID, y);
    return l;
}

static lv_obj_t *button(int cx, int cy, int w, int h, uint32_t color, lv_event_cb_t cb, int arg)
{
    lv_obj_t *b = ui_dot(root_, cx, cy, w, h, color);
    lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_opa(b, LV_OPA_70, LV_STATE_PRESSED);
    lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, (void *)(intptr_t)arg);
    return b;
}
static void label_in(lv_obj_t *b, const lv_font_t *font, uint32_t color, int dy, const char *s)
{
    lv_obj_align(text(b, font, color, MID, 0, s), LV_ALIGN_CENTER, 0, dy);
}

/* 大圆环：转盘、电量、接收进度都用它。knob 表示能拖 */
static lv_obj_t *dial(int cx, int cy, int d, int width, int a0, int a1, uint32_t color, bool knob)
{
    lv_obj_t *o = lv_arc_create(root_);
    lv_obj_remove_style_all(o);
    ui_center(o, cx, cy, d, d);
    lv_arc_set_bg_angles(o, a0, a1);
    lv_obj_set_style_arc_width(o, width, LV_PART_MAIN);
    lv_obj_set_style_arc_color(o, lv_color_hex(TRACK), LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(o, true, LV_PART_MAIN);
    lv_obj_set_style_arc_width(o, width, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(o, lv_color_hex(color), LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(o, true, LV_PART_INDICATOR);
    if (!knob) { lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE); return o; }
    lv_obj_set_style_bg_color(o, lv_color_white(), LV_PART_KNOB);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, LV_PART_KNOB);
    lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, LV_PART_KNOB);
    lv_obj_set_style_pad_all(o, 7, LV_PART_KNOB);
    lv_obj_set_style_border_width(o, 5, LV_PART_KNOB);
    lv_obj_set_style_border_color(o, lv_color_hex(color), LV_PART_KNOB);
    lv_obj_add_flag(o, LV_OBJ_FLAG_ADV_HITTEST);
    return o;
}

/* 换页：等这次点击处理完再重建，不能在按钮自己的事件里删掉它 */
static void build(void *unused);
static void go(int p)
{
    if (page == P_MEDIA && p != P_MEDIA) H->transfer(false);
    page = p;
    shown = -1;
    lv_async_call(build, NULL);
}
static void open_page(lv_event_t *e)
{
    H->sfx(KIDS_SFX_TAP);
    go((int)(intptr_t)lv_event_get_user_data(e));
}
static void back(lv_event_t *e)
{
    LV_UNUSED(e);
    H->sfx(KIDS_SFX_TAP);
    go(P_RING);
}

/* ---------- 一圈按钮，中间是电量和时间 ---------- */
static void ring_refresh(void)
{
    const kids_status_t *st = &S.st;
    if (arc) {
        lv_arc_set_value(arc, st->battery);
        lv_obj_set_style_arc_color(arc, lv_color_hex(st->battery > 30 ? 0x58B368 : st->battery > LOW_BATTERY ? 0xF7A928 : 0xE8364A), LV_PART_INDICATOR);
        lv_label_set_text_fmt(value, "%d", st->battery);
        lv_label_set_text_static(title, st->charging ? "充电中" : "电量");
    }
    if (st->minute >= 0) lv_label_set_text_fmt(unit, "%d:%02d", st->minute / 60, st->minute % 60);
    else lv_label_set_text_static(unit, "");
}

static void ring_page(void)
{
    for (size_t i = 0; i < sizeof(RING) / sizeof(RING[0]); i++) {
        lv_obj_t *b = button(MID + 127 * lv_trigo_cos(RING[i].angle) / 32768, MID + 127 * lv_trigo_sin(RING[i].angle) / 32768, 82, 82, PEACH, open_page, RING[i].page);
        ui_img(b, art(RING[i].icon), 19, 6);
        label_in(b, &font_cn_20, INK, 22, RING[i].name);
    }
    arc = NULL;
    if (S.st.battery >= 0) {
        arc = dial(MID, MID, 146, 10, 0, 360, 0x58B368, false);
        lv_arc_set_rotation(arc, 270);
        title = text(root_, &font_cn_20, SOFT, MID, 126, "");
        value = text(root_, &font_num_64, INK, MID, 148, "");
    } else {
        ui_img(root_, art(T->pick), MID - art(T->pick)->header.w / 2, 116);      /* 读不到电量，就请小伙伴坐在中间 */
    }
    unit = text(root_, &font_cn_20, SOFT, MID, arc ? 209 : 222, "");
    ring_refresh();
}

/* ---------- 转盘：音量、亮度、时长、晚安 ---------- */
static void dial_refresh(void)
{
    const dial_t *d = &DIAL[page];
    const int v = S.set[d->id];
    if (page == P_BEDTIME) lv_label_set_text_fmt(value, "%d:%02d", v / 60, v % 60);
    else lv_label_set_text_fmt(value, "%d", v);
    lv_label_set_text_static(unit, page == P_VOLUME && !v ? "静音" : d->unit);
}
static void turned(lv_event_t *e)
{
    LV_UNUSED(e);
    const dial_t *d = &DIAL[page];
    const int v = d->min + lv_arc_get_value(arc) * d->step;
    if (v == S.set[d->id]) return;
    S.set[d->id] = v;
    H->setting(d->id, v);
    dial_refresh();
}
static void heard(lv_event_t *e)      /* 调完音量松手，用新的音量说一声 */
{
    LV_UNUSED(e);
    if (S.set[KIDS_SET_VOLUME]) H->say("嘿哟！");
}
static void dial_page(void)
{
    const dial_t *d = &DIAL[page];
    arc = dial(MID, MID, 324, 26, 150, 30, T->main, true);
    lv_arc_set_range(arc, 0, (d->max - d->min) / d->step);
    lv_arc_set_value(arc, (S.set[d->id] - d->min) / d->step);
    lv_obj_add_event_cb(arc, turned, LV_EVENT_VALUE_CHANGED, NULL);
    if (page == P_VOLUME) lv_obj_add_event_cb(arc, heard, LV_EVENT_RELEASED, NULL);
    text(root_, &font_cn_26, INK, MID, 82, d->title);
    value = text(root_, &font_num_64, T->main, MID, 126, "");
    unit = text(root_, &font_cn_26, SOFT, MID, 194, "");
    label_in(button(106, 262, 60, 60, PEACH, open_page, (page + DIALS - 1) % DIALS), &font_cn_26, INK, 0, "<");
    label_in(button(254, 262, 60, 60, PEACH, open_page, (page + 1) % DIALS), &font_cn_26, INK, 0, ">");
    dial_refresh();
}

/* ---------- 选小伙伴 ---------- */
static void rebuild(void) { build(NULL); }
static void choose(lv_event_t *e)
{
    const int i = (int)(intptr_t)lv_event_get_user_data(e);
    H->sfx(KIDS_SFX_STAR);
    if (!theme_set(i)) return;
    S.set[KIDS_SET_THEME] = i;
    H->setting(KIDS_SET_THEME, i);
    ui_iris(T->main, rebuild);      /* 重画本页，换成新角色的颜色 */
}
static void text_refresh(void)
{
    const bool on = S.set[KIDS_SET_TEXT];
    lv_obj_set_style_bg_color(value, lv_color_hex(on ? T->main : 0xCDB79A), 0);
    ui_center(unit, on ? 42 : 18, 18, 26, 26);
}
static void text_switch(lv_event_t *e)
{
    LV_UNUSED(e);
    H->sfx(KIDS_SFX_TAP);
    S.set[KIDS_SET_TEXT] = !S.set[KIDS_SET_TEXT];
    H->setting(KIDS_SET_TEXT, S.set[KIDS_SET_TEXT]);
    text_refresh();
}
static void friend_page(void)
{
    text(root_, &font_cn_26, INK, MID, 40, "选小伙伴");
    lv_obj_t *b = button(MID, 230, 236, 52, PEACH, text_switch, 0);
    lv_obj_align(text(b, &font_cn_20, INK, MID, 0, "聊天时显示文字"), LV_ALIGN_LEFT_MID, 18, 0);
    value = ui_dot(b, 196, 26, 60, 36, TRACK);      /* 开关 */
    unit = ui_dot(value, 18, 18, 26, 26, 0xFFFFFF);
    text_refresh();
    for (int i = 0; i < THEME_COUNT; i++) {
        pal[i] = button(MID + (i - 1) * 113, 142, 106, 106, PEACH, choose, i);
        lv_obj_set_style_border_color(pal[i], lv_color_hex(THEMES[i].main), 0);
        lv_obj_set_style_border_width(pal[i], i == theme_index() ? 6 : 0, 0);
        lv_obj_align(ui_img(pal[i], art(THEMES[i].pick), 0, 0), LV_ALIGN_CENTER, 0, 0);
    }
}

/* ---------- 网络 ---------- */
static bool switching;      /* 按了换 Wi-Fi，正在等热点打开 */

static void net_refresh(void)
{
    static const char *const SIGNAL[] = {"没连上网", "已连上 信号弱", "已连上 信号一般", "已连上 信号好"};
    const int n = S.st.signal;
    if (n) switching = false;
    for (int i = 0; i < 4; i++) lv_obj_set_style_arc_color(bars[i], lv_color_hex(i <= n && n ? 0x3A9FD8 : TRACK), 0);
    lv_label_set_text(title, n ? S.st.ssid : "Wi-Fi");
    lv_label_set_text_static(unit, switching ? "正在打开玩具的热点" : n && S.offline ? "已连上 正在等网络回应" : SIGNAL[LV_CLAMP(0, n, 3)]);
}
static void switch_wifi(lv_event_t *e)
{
    LV_UNUSED(e);
    H->sfx(KIDS_SFX_TAP);
    if (switching) return;
    switching = true;
    H->wifi_setup(true);
    net_refresh();
}
static void net_page(void)
{
    static lv_font_t name;      /* 别人家的 Wi-Fi 名字什么字都可能有，字库里没有的字向宿主借 */
    name = font_cn_26;
    name.fallback = font_all();
    bars[0] = ui_ring(root_, MID, 100, 12, 6, 0, 360, TRACK);
    for (int i = 1; i < 4; i++) bars[i] = ui_ring(root_, MID, 100, i * 36, 9, 226, 314, TRACK);
    title = text(root_, &name, INK, MID, 118, "");
    lv_obj_set_width(title, 270);
    lv_label_set_long_mode(title, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_height(title, 34);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 118);
    unit = text(root_, &font_cn_20, SOFT, MID, 154, "");
    switching = false;
    net_refresh();
    label_in(button(MID, 216, 196, 60, T->main, switch_wifi, 0), &font_cn_26, 0xFFFFFF, 0, "换一个 Wi-Fi");
}

/* ---------- 内容：手机或电脑扫码，传故事和照片 ---------- */
static void message(const char *a, const char *b)
{
    text(root_, &font_cn_26, INK, MID, 116, a);
    text(root_, &font_cn_20, SOFT, MID, 160, b);
}
static void media_page(void)
{
    arc = NULL;      /* 二维码出来以后才有进度圈 */
    if (!S.st.signal) { message("还没连上网", "先到“网络”里连上 Wi-Fi"); return; }
    message("正在准备……", "马上就好");
    H->transfer(true);
}
void parent_transfer(const char *address, const char *code)
{
    if (shown != P_MEDIA) return;
    lv_obj_clean(root_);
    ui_dot(root_, MID, MID, SCR, SCR, PAPER);
    ui_add_friend_button(root_, back);
    if (!address) { message(code ? "暂时打不开" : "没有存储卡", code ? "关机再开试一次" : "关机插好存储卡再试"); return; }
    char url[96];
    lv_snprintf(url, sizeof(url), "http://%s/?k=%s", address, code);
    arc = dial(MID, MID, 350, 8, 112, 68, T->main, false);
    lv_arc_set_range(arc, 0, 1000);
    ui_show(arc, false);
    text(root_, &font_cn_20, INK, MID, 24, "手机扫一扫");
    ui_qr(root_, MID, 131, 150, url);
    text(root_, &font_cn_20, SOFT, 54, 104, "收到");
    value = text(root_, &font_cn_26, INK, 54, 130, "0");
    text(root_, &font_cn_20, SOFT, 306, 104, "口令");
    text(root_, &font_cn_26, INK, 306, 130, code);
    text(root_, &font_cn_20, INK, MID, 214, "手机要和玩具连同一个 Wi-Fi");
    lv_snprintf(url, sizeof(url), "电脑上打开 %s", address);
    text(root_, &font_cn_20, SOFT, MID, 238, url);
}
void parent_received(int files, int permille)
{
    if (shown != P_MEDIA || !arc) return;
    ui_show(arc, permille >= 0);
    if (permille >= 0) lv_arc_set_value(arc, permille);
    lv_label_set_text_fmt(value, "%d", files);
}

/* ---------- 关于：版本号、存储卡、网络地址 ---------- */
static void about_page(void)
{
    static const char *const NAME[] = {"小智版本", "存储卡", "放进来的", "网络地址"};
    text(root_, &font_cn_26, INK, MID, 42, "果果 " GUOGUO_VERSION);
    unit = text(root_, &font_cn_20, SOFT, MID, 77, "");
    lv_obj_t *card = ui_dot(root_, MID, 180, 292, 136, PEACH);
    lv_obj_set_style_radius(card, 26, 0);
    for (int i = 0; i < 4; i++) {
        lv_obj_align(text(card, &font_cn_20, SOFT, MID, 0, NAME[i]), LV_ALIGN_TOP_LEFT, 20, 12 + i * 29);
        info_[i] = text(card, &font_cn_20, INK, MID, 0, "");
        lv_obj_align(info_[i], LV_ALIGN_TOP_RIGHT, -20, 12 + i * 29);
    }
    H->about();
}
void parent_about(const kids_about_t *a)
{
    if (shown != P_ABOUT) return;
    lv_label_set_text_fmt(unit, "%s%s", a->built, a->quiet ? " 静音版" : "");
    lv_label_set_text(info_[0], a->xiaozhi);
    if (a->card_mb >= 1000) lv_label_set_text_fmt(info_[1], "还能放 %d.%d GB", a->card_mb / 1024, a->card_mb % 1024 * 10 / 1024);
    else if (a->card_mb >= 0) lv_label_set_text_fmt(info_[1], "还能放 %d MB", a->card_mb);
    else lv_label_set_text_static(info_[1], "没有插");
    lv_label_set_text_fmt(info_[2], "故事 %d 照片 %d", H->count(KIDS_STORY), H->count(KIDS_PHOTO));
    lv_label_set_text(info_[3], a->address[0] ? a->address : "没连上网");
}

/* ---------- 门口的乘法题 ---------- */
static int answer, typed, misses;

static void ask(void)
{
    /* 不出 7×8：从 1 按到 9 的孩子会碰巧按出 5、6 */
    static const uint8_t PAIR[][2] = {{6, 6}, {6, 7}, {6, 8}, {6, 9}, {7, 7}, {7, 9}, {8, 8}, {8, 9}, {9, 9}};
    const uint8_t *q = PAIR[lv_rand(0, sizeof(PAIR) / sizeof(PAIR[0]) - 1)];
    answer = q[0] * q[1];
    typed = -1;
    lv_label_set_text_fmt(value, "%d×%d", q[0], q[1]);
    lv_label_set_text_static(unit, "依次点两个数字");
}
static void digit(lv_event_t *e)
{
    const int d = (int)(intptr_t)lv_event_get_user_data(e);
    H->sfx(KIDS_SFX_TAP);
    if (typed < 0) {
        typed = d;
        lv_label_set_text_fmt(unit, "= %d", d);
    } else if (typed * 10 + d == answer) {
        page = P_RING;
        ui_iris(T->main, rebuild);
    } else if (++misses >= 3) {
        ui_not_for_kids();
    } else {
        ask();
    }
}
static void gate_page(void)
{
    text(root_, &font_cn_26, INK, MID, 107, "请大人来回答");
    value = text(root_, &font_num_64, T->main, MID, 141, "");
    unit = text(root_, &font_cn_20, SOFT, MID, 210, "");
    for (int i = 0; i < 10; i++) {
        const int a = 135 + i * 30, n = (i + 1) % 10;
        char s[2] = {(char)('0' + n), 0};
        label_in(button(MID + 143 * lv_trigo_cos(a) / 32768, MID + 143 * lv_trigo_sin(a) / 32768, 62, 62, PEACH, digit, n), &font_cn_26, INK, 0, s);
    }
    misses = 0;
    ask();
}

/* ---------- 框架 ---------- */
static void build(void *unused)
{
    LV_UNUSED(unused);
    if (!root_) return;      /* 等待换页时已经退出了 */
    lv_obj_clean(root_);
    ui_dot(root_, MID, MID, SCR, SCR, PAPER);
    if (page < DIALS) dial_page();
    else if (page == P_FRIEND) friend_page();
    else if (page == P_NET) net_page();
    else if (page == P_MEDIA) media_page();
    else if (page == P_ABOUT) about_page();
    else if (page == P_RING) ring_page();
    else gate_page();
    if (page < P_RING) ui_add_friend_button(root_, back);
    else ui_add_home_button(root_);
    shown = page;
}

void parent_status(void)
{
    if (shown == P_RING && (arc != NULL) != (S.st.battery >= 0)) go(P_RING);      /* 电量刚读到，或者读不到了 */
    else if (shown == P_RING) ring_refresh();
    else if (shown == P_NET) net_refresh();
}

static void parent_open(lv_obj_t *root)
{
    root_ = root;
    page = P_GATE;
    build(NULL);
}
static void parent_close(void)
{
    if (page == P_MEDIA) H->transfer(false);
    root_ = NULL;
    shown = -1;
}

/* ---------- 给大人看的提示卡 ---------- 放在这里，是因为字库只收集本文件里的字 */
void parent_activation_card(lv_obj_t *o, const char *code)
{
    text(o, &font_cn_26, INK, MID, 58, "请大人来激活");
    text(o, &font_num_64, T->main, MID, 108, code);
    text(o, &font_cn_26, SOFT, MID, 192, "打开 xiaozhi.me");
    text(o, &font_cn_26, SOFT, MID, 228, "添加设备 输入数字");
}

void parent_hotspot_card(lv_obj_t *o, const char *ssid)
{
    char code[80];
    switching = false;
    if (shown == P_NET) net_refresh();
    lv_snprintf(code, sizeof(code), "WIFI:T:nopass;S:%s;;", ssid);
    text(o, &font_cn_26, INK, MID, 20, "手机扫一扫");
    ui_qr(o, MID, 131, 150, code);
    text(o, &font_cn_20, INK, MID, 214, "在弹出的网页里选家里的 Wi-Fi");
    text(o, &font_cn_20, SOFT, MID, 238, "没弹出就打开 192.168.4.1");
}

const app_def_t APP_PARENT = {.name = "parent", .open = parent_open, .close = parent_close};
