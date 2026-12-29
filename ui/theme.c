/* 角色主题。加一个新水果：照 art/persimmon.mjs 画 9 张图，再在这里加一行。耳朵可以不画。 */
#include <string.h>
#include "ui_internal.h"

#define ART_SET(X) .body = ART_##X##_BODY, .night = ART_##X##_NIGHT, .peek = ART_##X##_PEEK, .leaf = ART_##X##_LEAF, \
    .leaf_up = ART_##X##_LEAF_UP, .leaf_down = ART_##X##_LEAF_DOWN, .cheek = ART_##X##_CHEEK, .button = ART_##X##_BUTTON, .mini = ART_##X##_MINI

static const art_id_t BUNNY_EARS[3][2] = {
    {ART_STRAWBERRY_EAR_L, ART_STRAWBERRY_EAR_R}, {ART_STRAWBERRY_EAR_L_UP, ART_STRAWBERRY_EAR_R_UP}, {ART_STRAWBERRY_EAR_L_DOWN, ART_STRAWBERRY_EAR_R_DOWN},
};

const theme_t THEMES[THEME_COUNT] = {
    {.id = "strawberry", .name = "小草莓", .hello = "我是小草莓，点点我，跟我说话吧", .main = 0xE8364A, .seed = 0xFFE08A, .mouth = 0x7A1020, .tongue = 0xFF9AA5, .ear = BUNNY_EARS, .pick = ART_STRAWBERRY_PICK, ART_SET(STRAWBERRY)},
    {.id = "persimmon", .name = "小柿子", .hello = "我是小柿子，点点我，跟我说话吧", .main = 0xF5822A, .seed = 0xFFF1D6, .mouth = 0x7A1F14, .tongue = 0xFF7E6B, .pick = ART_PERSIMMON_MINI, ART_SET(PERSIMMON)},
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
