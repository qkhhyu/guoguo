/* 角色主题。加一个小伙伴：照 art/cat.mjs（动物）或 art/strawberry.mjs（水果）画图，再在这里加一行。叶子和耳朵都可以不要。 */
#include <string.h>
#include "ui_internal.h"

#define ART_SET(X) .body = ART_##X##_BODY, .cheek = ART_##X##_CHEEK, .button = ART_##X##_BUTTON, .pick = ART_##X##_PICK
#define FRUIT(X) .night = ART_##X##_NIGHT, .mini = ART_##X##_MINI, .leaf = ART_##X##_LEAF, .leaf_up = ART_##X##_LEAF_UP, .leaf_down = ART_##X##_LEAF_DOWN, \
    .cap = ART_NONE, .paw = ART_NONE, .face_y = 186, .eye_w = 40, .eye_h = 52, .cheek_x = 40, .board_y = 262
#define ANIMAL(X) .night = ART_NONE, .mini = ART_##X, .head = ART_##X##_HEAD, .paw = ART_##X##_PAW, .leaf = ART_NONE, .leaf_up = ART_NONE, .leaf_down = ART_NONE, \
    .face_y = 216, .board_y = 284, .animal = true

/* 耳朵：平时、竖起、垂下 */
static const ear_t BAND_EARS[3][2] = {
    {{ART_STRAWBERRY_EAR_L, 60, 108}, {ART_STRAWBERRY_EAR_R, 40, 108}},
    {{ART_STRAWBERRY_EAR_L_UP, 60, 108}, {ART_STRAWBERRY_EAR_R_UP, 40, 108}},
    {{ART_STRAWBERRY_EAR_L_DOWN, 108, 38}, {ART_STRAWBERRY_EAR_R_DOWN, 16, 38}},
};
static const ear_t CAT_EARS[3][2] = {
    {{ART_CAT_EAR_L, 76, 84}, {ART_CAT_EAR_R, 48, 84}},
    {{ART_CAT_EAR_L_UP, 76, 84}, {ART_CAT_EAR_R_UP, 48, 84}},
    {{ART_CAT_EAR_L_DOWN, 76, 84}, {ART_CAT_EAR_R_DOWN, 66, 84}},
};
static const ear_t BUNNY_EARS[3][2] = {
    {{ART_BUNNY_EAR_L, 72, 120}, {ART_BUNNY_EAR_R_UP, 46, 120}},
    {{ART_BUNNY_EAR_L_UP, 54, 120}, {ART_BUNNY_EAR_R_UP, 46, 120}},
    {{ART_BUNNY_EAR_L_DOWN, 98, 36}, {ART_BUNNY_EAR_R_DOWN, 26, 36}},
};

/* 固件按顺序号记住选了谁，所以不要调换前后 */
const theme_t THEMES[THEME_COUNT] = {
    {.id = "strawberry", .name = "小草莓", .hello = "我是小草莓，点点我，跟我说话吧", .main = 0xE8364A, .seed = 0xFFE08A, .mouth = 0x7A1020, .tongue = 0xFF9AA5,
     ART_SET(STRAWBERRY), FRUIT(STRAWBERRY), .ear = BAND_EARS, .ear_x = 50, .ear_y = 116, .visit_y = 196},
    {.id = "cat", .name = "小蓝猫", .hello = "我是小蓝猫，点点我，跟我说话吧", .main = 0x6C83AE, .seed = 0xFF9A50, .mouth = 0x7A2A3E, .tongue = 0xFF9FB0, .iris = {0xF0921F, 0xFFD968},
     ART_SET(CAT), ANIMAL(CAT), .quilt = ART_FISH, .cap = ART_NONE, .ear = CAT_EARS, .ear_x = 90, .ear_y = 152, .eye_w = 56, .eye_h = 58, .cheek_x = 36, .visit_y = 234},
    {.id = "bunny", .name = "小兔子", .hello = "我是小兔子，点点我，跟我说话吧", .main = 0xEE6C88, .seed = 0xFF6F91, .mouth = 0x8A2A3A, .tongue = 0xFF8FA3,
     ART_SET(BUNNY), ANIMAL(BUNNY), .quilt = ART_CARROT, .cap = ART_BUNNY_CAP, .ear = BUNNY_EARS, .ear_x = 47, .ear_y = 124, .eye_w = 48, .eye_h = 56, .cheek_x = 32, .visit_y = 206, .teeth = true},
};
const theme_t *T = &THEMES[0];

int theme_index(void) { return (int)(T - THEMES); }

bool theme_set(int i)
{
    if (i < 0 || i >= THEME_COUNT || T == &THEMES[i]) return false;
    T = &THEMES[i];
    return true;
}

int theme_find(const char *id)
{
    for (int i = 0; i < THEME_COUNT; i++) if (strcmp(THEMES[i].id, id) == 0) return i;
    return -1;
}
