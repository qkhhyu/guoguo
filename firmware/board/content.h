// 存储卡里家长自己放的故事和照片，以及把 JPEG 解码成界面能直接画的图。自带的内容在 ui/builtin.c。
//   /stories/01 小兔子.mp3 + 同名 .jpg 封面     /photos/*.jpg     /guoguo/say/*.mp3 自己录的界面短句
// 图片最前面是一张普通的 JPEG，手机和电脑看的是它。后面接着同一张图的每一个点，已经换成屏幕的颜色，一个点两个字节，
// 玩具直接读进内存就能显示：不用解码，也没有压缩的痕迹。最后 8 个字节是宽、高和 "R565"。
// 封面 360×360；照片是完整的一张，短边 360，长边不超过 1080。玩具上的传内容网页和 tools/sdcard.py 都会转换好。
// 只有一张 JPEG 的也能看，就是慢一些、没那么清楚。它的长宽要是 8 的倍数，不超过 400 KB。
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
    static constexpr int kLongest = 1080, kMostPixels = kLongest * 360, kMaxJpeg = 400 * 1024, kMaxFile = kMaxJpeg + kMostPixels * 2 + 8;
    struct Size { uint16_t w, h; };
    static int32_t Front(int fd, int32_t size, Size* dots = nullptr);      // 前面那张 JPEG 有多少字节。后面没有接着给玩具看的点，就是整个文件

    // 下面三个在界面任务里调用。
    // 读一张图，读不出来时返回 nullptr。看过的几张会留着，放不下了就丢掉最久没看的，所以地址不要存起来
    const lv_image_dsc_t* Image(const std::string& jpeg_path);
    bool Drop();                           // 丢掉最久没看的一张，一张也没有就返回 false
    static void* Alloc(size_t bytes);      // 放图片的外部内存。总要给聊天和联网留 1 MB，不够就返回 nullptr。用 heap_caps_free 还

private:
    struct Slot {
        std::string path;
        lv_image_dsc_t dsc = {};
        uint32_t used = 0;
    };
    static void Clear(Slot& s);
    Slot* Room(int w, int h);      // 腾出一个空位，放得下这么大的图
    Slot* Decode(const uint8_t* jpeg, int size);
    static std::vector<std::string> List(const char* dir, std::initializer_list<const char*> exts);

    sdmmc_card_t* card_ = nullptr;
    Files files_;
    Slot slots_[4];
    uint32_t clock_ = 0;
};
