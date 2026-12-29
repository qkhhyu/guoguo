// SD 卡内容：故事、照片，以及把 JPEG 解码成界面能直接画的图。
//   /stories/01 小兔子.mp3 + 同名 .jpg 封面     /photos/*.jpg     /guoguo/say/*.mp3 界面短句
// 图片须为 360×360 的普通 JPEG，用 tools/sdcard.py 可以批量转换。
#pragma once
#include <lvgl.h>
#include <sdmmc_cmd.h>

#include <atomic>
#include <string>
#include <vector>

class Content {
public:
    static constexpr const char* kRoot = "/sdcard";

    bool Mount();      // 没插卡时返回 false，界面照常可用
    void Scan();

    int stories() const { return ready_ ? static_cast<int>(stories_.size()) : 0; }
    int photos() const { return ready_ ? static_cast<int>(photos_.size()) : 0; }
    const std::string& story(int i) const { return stories_[i]; }
    const std::string& photo(int i) const { return photos_[i]; }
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
    std::vector<std::string> stories_, photos_;
    std::atomic<bool> ready_{false};
    Slot slots_[3];
    uint32_t clock_ = 0;
};
