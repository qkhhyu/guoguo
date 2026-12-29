// 存储卡里家长自己放的故事和照片，以及把 JPEG 解码成界面能直接画的图。自带的内容在 ui/builtin.c。
//   /stories/01 小兔子.mp3 + 同名 .jpg 封面     /photos/*.jpg     /guoguo/say/*.mp3 自己录的界面短句
// 图片须为 360×360 的普通 JPEG。玩具上的传内容网页和 tools/sdcard.py 都会转换好。
#pragma once
#include <lvgl.h>
#include <sdmmc_cmd.h>

#include <string>
#include <vector>

class Content {
public:
    static constexpr const char* kRoot = "/sdcard";

    struct Files { std::vector<std::string> stories, photos; };

    bool Mount();      // 没插卡时返回 false，界面照常可用
    const sdmmc_card_t* card() const { return card_; }
    Files Scan() const;            // 看看卡上现在有什么。比较慢，不要在界面任务里调用
    void Use(Files files);         // 换上新的列表。要先锁住界面

    int stories() const { return static_cast<int>(files_.stories.size()); }
    int photos() const { return static_cast<int>(files_.photos.size()); }
    const std::string& story(int i) const { return files_.stories[i]; }
    const std::string& photo(int i) const { return files_.photos[i]; }
    static std::string Title(const std::string& path);      // 去掉目录、序号和扩展名

    // 在界面任务里调用。最多缓存 3 张，读不出来时返回 nullptr。
    const lv_image_dsc_t* Image(const std::string& jpeg_path);

private:
    struct Slot {
        std::string path;
        lv_image_dsc_t dsc = {};
        uint8_t* pixels = nullptr;
        uint32_t used = 0;
    };
    static bool Decode(const std::string& path, uint8_t* pixels);
    static std::vector<std::string> List(const char* dir, std::initializer_list<const char*> exts);

    sdmmc_card_t* card_ = nullptr;
    Files files_;
    Slot slots_[3];
    uint32_t clock_ = 0;
};
