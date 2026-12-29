/* 聊天时的文字：一块小白板，写着小伙伴听到了什么、正在说哪一句。
 * 小动物用爪子举着它；没有手的，白板上有个小尖角指着嘴。在别的应用里，它挂在屏幕上面，正在看的照片还看得见。
 * 孩子不识字也一样能聊，这是给大人和刚开始认字的孩子看的。家长可以关掉。 */
#include <string.h>
#include "ui_internal.h"

#define LINE 25           /* 行距 */
#define TOP_EDGE 94       /* 挂在上面时，白板的下沿 */
#define TALL 160          /* 白板多高。有一截在屏幕外面 */
#define OUT 26            /* 爪子和小尖角伸出白板多少 */
#define MANY 48           /* 一次最多看几个字，比两行能放的多就行 */

typedef enum { HINT, HEARD, SAYS } kind_t;
typedef struct { const char *from, *to; int16_t w, stop; } word_t;      /* stop：后面有没有标点，适不适合在这里断开。1 逗号之类，2 一句话完了 */

static char words[600], page[200];        /* 整句话；现在这一页，最多两行 */
static const char *start = words, *rest = words;      /* 这一页从哪里开始，下一页从哪里开始 */
static kind_t kind;
static uint32_t turn_at, tell_until;      /* 这一页看够了的时刻；没在聊天时说的话，显示到什么时候 */
static bool telling, above;               /* above：挂在屏幕上面 */
static int version;                       /* 换了内容就加一 */

/* ---------- 把一句话排成一页一页 ---------- */
static uint32_t letter(const char **p)
{
    const uint8_t *s = (const uint8_t *)*p;
    const int n = *s < 0x80 ? 1 : *s < 0xE0 ? 2 : *s < 0xF0 ? 3 : 4;
    uint32_t c = n == 1 ? *s : *s & (0x7Fu >> n);
    int i = 1;
    for (; i < n && (s[i] & 0xC0) == 0x80; i++) c = c << 6 | (s[i] & 0x3F);
    *p += i;
    return i == n ? c : 0;
}
static uint32_t peek(const char *p) { return letter(&p); }

static bool in(const uint16_t *set, uint32_t c)
{
    while (*set && *set != c) set++;
    return *set != 0;
}
static const uint16_t STOPS[] = u"，。！？；：、…,.!?;:", ENDS[] = u"。！？…!?", CLOSES[] = u"，。！？；：、…,.!?;:”’）》〉】」』—～·％℃)%\"", OPENS[] = u"“‘（《〈【「『(";

/* 不能拆开的最小一块：一个汉字，或者一个英文词，连同它前后的标点 */
static int split(const char *s, word_t *out, int most)
{
    const lv_font_t *f = font_all();
    int n = 0;
    for (; *s && n < most; n++) {
        word_t *w = &out[n];
        *w = (word_t){.from = s};
        while (*s && in(OPENS, peek(s))) w->w += lv_font_get_glyph_width(f, letter(&s), 0);
        for (int k = 0; *s && k < 14; k++) {
            const bool latin = *s > ' ' && *s < 0x7F;
            if (k && !latin) break;
            w->w += lv_font_get_glyph_width(f, letter(&s), 0);
            if (!latin) break;
        }
        while (*s && (*s == ' ' || in(CLOSES, peek(s)))) {
            w->stop = LV_MAX(w->stop, in(ENDS, peek(s)) ? 2 : in(STOPS, peek(s)));
            w->w += lv_font_get_glyph_width(f, letter(&s), 0);
        }
        if (s > w->from && in(STOPS, (uint8_t)s[-1])) w->stop = LV_MAX(w->stop, 1);
        w->to = s;
    }
    return n;
}

static int width(const word_t *w, int n)
{
    int sum = 0;
    while (n--) sum += w[n].w;
    return sum;
}
static int fit(const word_t *w, int n, int room)      /* 从头数，几块放得下 */
{
    int i = 0;
    for (int sum = 0; i < n && (sum += w[i].w) <= room; i++) {}
    return i;
}

/* 屏幕是圆的，越靠边一行越短 */
static int line_y(int lines, int i)
{
    const int first = above ? TOP_EDGE - 9 - 2 * LINE : T->board_y + 8;
    return first + (lines == 1 ? (above ? LINE * 2 / 3 : LINE / 3) : i * LINE);
}
static bool held(void) { return !above && T->paw != ART_NONE; }      /* 用爪子举着 */
static int room(int lines, int i)
{
    const int y = line_y(lines, i), far = LV_MAX(LV_ABS(y - MID), LV_ABS(y + LINE - MID));
    const int w = 2 * (int)lv_sqrt32((uint32_t)(MID * MID - far * far)) - 20;
    return held() && i == 0 ? LV_MIN(w, 182) : w;      /* 第一行在两只爪子中间 */
}

static void turn(void)      /* 翻到下一页 */
{
    word_t w[MANY];
    start = rest;
    int n = split(start, w, MANY), k = 0;
    if (fit(w, n, room(1, 0)) < n) {
        const int first = fit(w, n, room(2, 0)), both = first + fit(w + first, n - first, room(2, 1));
        if (both < n) {      /* 放不下：最好在一句话后面翻页，其次是逗号后面。也别给最后一页只剩一两个字 */
            int cut = n - both < 3 ? both - 3 : both, best = 0;
            for (int i = both; i > both / 3; i--) if (w[i - 1].stop > best) { cut = i; best = w[i - 1].stop; }
            n = LV_MAX(cut, 1);
        }
        if (fit(w, n, room(1, 0)) < n) {      /* 分两行：长短和圆边相配，最好在标点后面换行 */
            int best = INT32_MAX;
            for (int i = 1; i < n; i++) {
                const int a = width(w, i), b = width(w + i, n - i);
                if (a > room(2, 0) || b > room(2, 1)) continue;
                const int cost = LV_ABS(a * 100 / room(2, 0) - b * 100 / room(2, 1)) + (w[i - 1].stop ? 0 : 40);
                if (cost < best) { best = cost; k = i; }
            }
        }
    }
    const char *to = n ? w[n - 1].to : start, *mid = k ? w[k - 1].to : start;
    lv_snprintf(page, sizeof(page), "%.*s%s%.*s", (int)(mid - start), start, k ? "\n" : "", (int)(to - mid), mid);
    rest = to;
    turn_at = lv_tick_get() + (uint32_t)LV_MAX(1200, n * 200);      /* 念得差不多一秒五个字 */
    version++;
}

static void put(kind_t what, const char *prefix, const char *s)
{
    size_t n = lv_strlcpy(words, prefix, sizeof(words));
    while (*s && n < sizeof(words) - 5) {      /* 字库里没有的（比如表情符号）就不要了，换行当空格 */
        const char *from = s;
        const uint32_t c = letter(&s);
        lv_font_glyph_dsc_t g;
        if (c == '\n' || c == '\t' || c == ' ') { if (n && words[n - 1] != ' ') words[n++] = ' '; continue; }
        if (!c || !lv_font_get_glyph_dsc(font_all(), &g, c, 0)) continue;
        while (from < s) words[n++] = *from++;
    }
    words[n] = 0;
    kind = what;
    rest = words;
    turn();
}

/* ---------- 写什么 ---------- */
void talk_start(void)
{
    kind = HINT;
    telling = false;
    words[0] = page[0] = 0;
    start = rest = words;
    version++;
}
void talk_heard(const char *s) { if (font_all() && s[0]) put(HEARD, "你说：", s); }
void talk_says(const char *s) { if (font_all() && s[0] && s[0] != '%') put(SAYS, "", s); }      /* 小智调用工具时，会发来“% 工具名” */
void talk_tell(const char *s)
{
    H->say(s);
    talk_says(s);
    telling = true;
    tell_until = lv_tick_get() + 1500 + (uint32_t)strlen(s) * 70;      /* 一个汉字三个字节 */
}

static void hint(void)
{
    const char *s = S.voice == KIDS_VOICE_LISTENING ? "我在听，你说吧" : S.voice == KIDS_VOICE_THINKING ? "等我一下……" : NULL;
    if (s && strcmp(s, words) != 0) put(HINT, "", s);
}

static bool wanted(void)
{
    if (telling && (int32_t)(lv_tick_get() - tell_until) >= 0) telling = false;
    return S.set[KIDS_SET_TEXT] && font_all() && (S.voice != KIDS_VOICE_IDLE || telling);
}

static void step(void)
{
    const int32_t over = (int32_t)(lv_tick_get() - turn_at);
    if (kind == HINT) hint();
    else if (*rest && over >= 0) turn();
    else if (!*rest && over >= 1500 && S.voice == KIDS_VOICE_LISTENING) { kind = HINT; hint(); }      /* 说完了，又轮到孩子 */
}

/* ---------- 小白板 ---------- */
static void gone(lv_anim_t *a) { lv_obj_delete_async(a->var); }

static void hang(board_t *b, lv_obj_t *parent)
{
    const int y = (above ? TOP_EDGE - TALL : T->board_y) - OUT;
    lv_obj_t *c = b->card = ui_layer(parent, 20, y, SCR - 40, TALL + 2 * OUT);      /* 比白板大一圈，爪子和小尖角跟着一起动 */
    lv_obj_t *o = ui_layer(c, 0, OUT, SCR - 40, TALL);
    lv_obj_set_style_radius(o, 30, 0);
    lv_obj_set_style_bg_color(o, lv_color_hex(0xFFF8EA), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(o, lv_color_white(), 0);
    lv_obj_set_style_border_width(o, 4, 0);
    b->text = lv_label_create(c);
    lv_obj_set_width(b->text, SCR - 40);
    lv_obj_set_style_text_font(b->text, font_all(), 0);
    lv_obj_set_style_text_align(b->text, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_line_space(b->text, LINE - font_all()->line_height, 0);
    b->tail = held() ? NULL : ui_img(c, art(above ? ART_TAIL_DOWN : ART_TAIL_UP), above ? 160 : 190, above ? OUT + TALL - 6 : OUT - 18);
    if (held()) for (int i = 0; i < 2; i++) ui_img(c, art(T->paw), i ? SCR - 40 - 66 : 6, 0);
    ui_anim(c, ui_anim_y, above ? -TALL - 2 * OUT : SCR, y, 260, 0, NULL, NULL);
    b->seen = version - 1;
    if (start != rest) { rest = start; turn(); }      /* 刚换了小伙伴：放得下几个字变了，重新排一遍 */
}

bool board_tick(board_t *b, lv_obj_t *parent, bool top)
{
    above = top;
    const bool on = wanted();
    if (on) step();
    if (!on || !page[0]) {
        if (b->card) ui_anim(b->card, ui_anim_y, lv_obj_get_y(b->card), top ? -TALL - 2 * OUT : SCR, 200, 0, lv_anim_path_ease_in, gone);
        b->card = NULL;
        return false;
    }
    if (!b->card) hang(b, parent);
    if (b->seen == version) return true;
    b->seen = version;
    if (b->tail) ui_show(b->tail, kind != HEARD);      /* 写着孩子说的话时，就不指着小伙伴的嘴 */
    lv_obj_set_style_text_color(b->text, lv_color_hex(kind == SAYS ? 0x3A1D10 : 0xA0663C), 0);
    lv_label_set_text(b->text, page);
    lv_obj_set_y(b->text, line_y(strchr(page, '\n') ? 2 : 1, 0) - (above ? TOP_EDGE - TALL : T->board_y) + OUT + 1);
    return true;
}
