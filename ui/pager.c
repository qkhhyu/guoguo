/* 横滑页面。不用 LVGL 自带滚动，是为了保证内存里最多只有两页。 */
#include "ui_internal.h"

#define GAP 24
#define STEP (SCR + GAP)

typedef struct {
    pager_def_t def;
    int index, side, index_next;    /* side：相邻页在右边是 1，左边是 -1，没有是 0 */
    lv_obj_t *obj, *page, *near;
    lv_point_t start;
    uint32_t t0;
    int offset;
    bool dragging, moving, held;
} pager_t;

static lv_obj_t *make_page(pager_t *p, int index, int x)
{
    lv_obj_t *o = ui_layer(p->obj, x, 0, SCR, SCR);
    p->def.build(o, index);
    return o;
}

static void set_near(pager_t *p, int side, int index)
{
    if (p->side == side && p->near && p->index_next == index) return;
    if (p->near) lv_obj_delete(p->near);
    p->side = side;
    p->index_next = index;
    p->near = make_page(p, index, side * STEP);
}

static void set_offset(void *var, int32_t v)
{
    pager_t *p = lv_obj_get_user_data(var);
    p->offset = v;
    lv_obj_set_x(p->page, v);
    if (p->near) lv_obj_set_x(p->near, v + p->side * STEP);
}

static void slide_done(lv_anim_t *a)
{
    pager_t *p = lv_obj_get_user_data(a->var);
    p->moving = false;
    const bool changed = p->offset != 0;
    if (changed) {
        lv_obj_delete(p->page);
        p->page = p->near;
        p->index = p->index_next;
        lv_obj_set_x(p->page, 0);
    } else if (p->near) {
        lv_obj_delete(p->near);
    }
    p->near = NULL;
    p->side = 0;
    p->offset = 0;
    if (changed && p->def.settle) p->def.settle(p->index);
}

static void slide_to(pager_t *p, int to)
{
    p->moving = true;
    ui_anim(p->obj, set_offset, p->offset, to, to ? 260 : 200, 0, lv_anim_path_ease_out, slide_done);
}

static void on_touch(lv_event_t *e)
{
    pager_t *p = lv_event_get_user_data(e);
    const lv_event_code_t code = lv_event_get_code(e);
    lv_point_t pt;
    lv_indev_get_point(lv_indev_active(), &pt);

    if (code == LV_EVENT_PRESSED) {
        p->start = pt;
        p->t0 = lv_tick_get();
        p->dragging = false;
        p->held = p->moving || ui_busy();     /* 正在滑动时的触摸不处理 */
        return;
    }
    if (p->held) return;
    const int dx = pt.x - p->start.x;

    if (code == LV_EVENT_PRESSING) {
        if (!p->dragging && LV_ABS(dx) > 12) p->dragging = true;
        if (!p->dragging) {
            if (p->def.hold && lv_tick_elaps(p->t0) > 1500) { p->held = true; p->def.hold(p->index, pt); }
            return;
        }
        if (p->def.count > 1 && dx != 0) {
            const int side = dx < 0 ? 1 : -1;
            set_near(p, side, (p->index + side + p->def.count) % p->def.count);
        }
        set_offset(p->obj, p->def.count > 1 ? dx : dx / 4);
    } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        if (!p->dragging) {
            if (code == LV_EVENT_RELEASED && p->def.tap) p->def.tap(p->index, pt);
            return;
        }
        const int speed = LV_ABS(dx) * 1000 / (int)LV_MAX(lv_tick_elaps(p->t0), 1);
        const bool go = p->near && (LV_ABS(dx) > 80 || (LV_ABS(dx) > 24 && speed > 300));   /* 小朋友常常只是轻轻一划 */
        if (go) H->sfx(KIDS_SFX_SWIPE);
        slide_to(p, go ? -p->side * STEP : 0);
    }
}

static void on_delete(lv_event_t *e) { lv_free(lv_event_get_user_data(e)); }

lv_obj_t *pager_create(lv_obj_t *parent, const pager_def_t *def, int index)
{
    pager_t *p = lv_calloc(1, sizeof(*p));
    p->def = *def;
    p->index = index;
    p->obj = ui_layer(parent, 0, 0, SCR, SCR);
    lv_obj_add_flag(p->obj, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_user_data(p->obj, p);
    lv_obj_add_event_cb(p->obj, on_touch, LV_EVENT_PRESSED, p);
    lv_obj_add_event_cb(p->obj, on_touch, LV_EVENT_PRESSING, p);
    lv_obj_add_event_cb(p->obj, on_touch, LV_EVENT_RELEASED, p);
    lv_obj_add_event_cb(p->obj, on_touch, LV_EVENT_PRESS_LOST, p);
    lv_obj_add_event_cb(p->obj, on_delete, LV_EVENT_DELETE, p);
    p->page = make_page(p, index, 0);
    return p->obj;
}

int pager_index(lv_obj_t *pager) { return ((pager_t *)lv_obj_get_user_data(pager))->index; }

void pager_goto(lv_obj_t *pager, int index)
{
    pager_t *p = lv_obj_get_user_data(pager);
    if (p->moving || p->index == index) return;
    p->held = true;
    set_near(p, index < p->index ? -1 : 1, index);
    slide_to(p, -p->side * STEP);
}
