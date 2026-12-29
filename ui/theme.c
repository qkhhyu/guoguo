/* 角色主题。加一个小伙伴：照 art/persimmon.mjs 画图，再在这里加一行。叶子和耳朵都可以不要。 */
#include <string.h>
#include "ui_internal.h"

#define ART_SET(X) .body = ART_##X##_BODY, .peek = ART_##X##_PEEK, .cheek = ART_##X##_CHEEK, .button = ART_##X##_BUTTON, .pick = ART_##X##_PICK
#define FRUIT(X) .night = ART_##X##_NIGHT, .mini = ART_##X##_MINI, .leaf = ART_##X##_LEAF, .leaf_up = ART_##X##_LEAF_UP, .leaf_down = ART_##X##_LEAF_DOWN, .face_y = 186

static const art_id_t EARS[3][2] = {
    {ART_STRAWBERRY_EAR_L, ART_STRAWBERRY_EAR_R}, {ART_STRAWBERRY_EAR_L_UP, ART_STRAWBERRY_EAR_R_UP}, {ART_STRAWBERRY_EAR_L_DOWN, ART_STRAWBERRY_EAR_R_DOWN},
};

const theme_t THEMES[THEME_COUNT] = {
    {.id = "strawberry", .name = "小草莓", .hello = "我是小草莓，点点我，跟我说话吧", .main = 0xE8364A, .seed = 0xFFE08A, .mouth = 0x7A1020, .tongue = 0xFF9AA5,
     ART_SET(STRAWBERRY), FRUIT(STRAWBERRY), .ear = EARS, .ear_x = 50, .ear_y = 116, .ear_peek_y = 232},
    {.id = "persimmon", .name = "小柿子", .hello = "我是小柿子，点点我，跟我说话吧", .main = 0xF5822A, .seed = 0xFFF1D6, .mouth = 0x7A1F14, .tongue = 0xFF7E6B,
     ART_SET(PERSIMMON), FRUIT(PERSIMMON)},
    {.id = "bunny", .name = "小兔子", .hello = "我是小兔子，点点我，跟我说话吧", .main = 0x5FA544, .seed = 0xFF8B2C, .mouth = 0x8A2A3A, .tongue = 0xFF9AA5,
     ART_SET(BUNNY), .night = ART_BUNNY_BODY, .mini = ART_BUNNY, .leaf = ART_NONE, .leaf_up = ART_NONE, .leaf_down = ART_NONE,
     .face_y = 198, .ear = EARS, .ear_x = 52, .ear_y = 102, .ear_peek_y = 216},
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
