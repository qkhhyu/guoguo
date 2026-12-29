#include "content.h"
#include "config.h"

#include <dirent.h>
#include <driver/sdmmc_host.h>
#include <esp_heap_caps.h>
#include <esp_jpeg_dec.h>
#include <esp_log.h>
#include <esp_timer.h>
#include <esp_vfs_fat.h>
#include <src/misc/cache/instance/lv_image_cache.h>      // LVGL 没有把它放进公开头文件

#include <algorithm>
#include <cstring>

#define TAG "Content"

static constexpr int kSide = 360;
static constexpr size_t kPixelBytes = kSide * kSide * 2;

bool Content::Mount() {
    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    sdmmc_slot_config_t slot = SDMMC_SLOT_CONFIG_DEFAULT();
    slot.width = 4;
    slot.clk = SD_CLK_PIN;
    slot.cmd = SD_CMD_PIN;
    slot.d0 = SD_D0_PIN;
    slot.d1 = SD_D1_PIN;
    slot.d2 = SD_D2_PIN;
    slot.d3 = SD_D3_PIN;
    slot.flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP;
    esp_vfs_fat_sdmmc_mount_config_t cfg = {};
    cfg.format_if_mount_failed = false;      // 绝不格式化家长的卡
    cfg.max_files = 6;
    cfg.allocation_unit_size = 16 * 1024;
    const esp_err_t err = esp_vfs_fat_sdmmc_mount(kRoot, &host, &slot, &cfg, &card_);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "No SD card: %s", esp_err_to_name(err));
        card_ = nullptr;
        return false;
    }
    return true;
}

std::vector<std::string> Content::List(const char* dir, std::initializer_list<const char*> exts) {
    std::vector<std::string> out;
    const std::string base = std::string(kRoot) + "/" + dir;
    DIR* d = opendir(base.c_str());
    if (!d) return out;
    while (dirent* e = readdir(d)) {
        const char* dot = strrchr(e->d_name, '.');
        if (e->d_name[0] == '.' || !dot) continue;
        if (std::any_of(exts.begin(), exts.end(), [dot](const char* x) { return strcasecmp(dot, x) == 0; })) out.push_back(base + "/" + e->d_name);
        if (out.size() >= 200) break;
    }
    closedir(d);
    std::sort(out.begin(), out.end());
    return out;
}

Content::Files Content::Scan() const {
    if (!card_) return {};
    return {List("stories", {".mp3", ".wav"}), List("photos", {".jpg", ".jpeg"})};
}

void Content::Use(Files files) {
    files_ = std::move(files);
    for (auto& s : slots_) s.path.clear();      // 同名的图可能换过了，下次用到重新读
    ESP_LOGI(TAG, "SD card: %d stories, %d photos", stories(), photos());
}

// “01 小兔子”、“2、小猪”、“03小青蛙” 去掉序号，“3只小熊” 不动
std::string Content::Title(const std::string& path) {
    const size_t from = path.rfind('/') + 1, dot = path.rfind('.');
    const std::string name = path.substr(from, dot - from), comma = "、";
    size_t digits = 0;
    while (digits < name.size() && isdigit(static_cast<unsigned char>(name[digits]))) digits++;
    size_t i = digits;
    while (i < name.size()) {
        if (strchr(" ._-", name[i])) i++;
        else if (name.compare(i, comma.size(), comma) == 0) i += comma.size();
        else break;
    }
    return digits && i < name.size() && (i > digits || name[0] == '0') ? name.substr(i) : name;
}

const lv_image_dsc_t* Content::Image(const std::string& path) {
    Slot* oldest = &slots_[0];
    for (auto& s : slots_) {
        if (s.pixels && s.path == path) {
            s.used = ++clock_;
            return &s.dsc;
        }
        if (s.used < oldest->used) oldest = &s;
    }
    Slot& s = *oldest;
    if (!s.pixels) {
        s.pixels = static_cast<uint8_t*>(heap_caps_aligned_alloc(16, kPixelBytes, MALLOC_CAP_SPIRAM));
        if (!s.pixels) {
            ESP_LOGE(TAG, "No memory for image");
            return nullptr;
        }
        s.dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
        s.dsc.header.cf = LV_COLOR_FORMAT_RGB565;
        s.dsc.header.w = kSide;
        s.dsc.header.h = kSide;
        s.dsc.header.stride = kSide * 2;
        s.dsc.data = s.pixels;
        s.dsc.data_size = kPixelBytes;
    }
    const int64_t t0 = esp_timer_get_time();
    s.path.clear();
    if (!Decode(path, s.pixels)) return nullptr;
    lv_image_cache_drop(&s.dsc);
    s.path = path;
    s.used = ++clock_;
    ESP_LOGI(TAG, "Loaded %s in %d ms", path.c_str(), static_cast<int>((esp_timer_get_time() - t0) / 1000));
    return &s.dsc;
}

bool Content::Decode(const std::string& path, uint8_t* pixels) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    const long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size <= 0 || size > 400 * 1024) {
        ESP_LOGW(TAG, "%s is %ld bytes; convert it with tools/sdcard.py", path.c_str(), size);
        fclose(f);
        return false;
    }
    auto* data = static_cast<uint8_t*>(heap_caps_malloc(size, MALLOC_CAP_SPIRAM));
    bool ok = data && fread(data, 1, size, f) == static_cast<size_t>(size);
    fclose(f);

    jpeg_dec_handle_t dec = nullptr;
    if (ok) {
        jpeg_dec_config_t cfg = DEFAULT_JPEG_DEC_CONFIG();
        cfg.output_type = JPEG_PIXEL_FORMAT_RGB565_LE;
        jpeg_dec_io_t io = {};
        io.inbuf = data;
        io.inbuf_len = static_cast<int>(size);
        io.outbuf = pixels;
        jpeg_dec_header_info_t info = {};
        ok = jpeg_dec_open(&cfg, &dec) == JPEG_ERR_OK && jpeg_dec_parse_header(dec, &io, &info) == JPEG_ERR_OK;
        if (ok && (info.width != kSide || info.height != kSide)) {
            ESP_LOGW(TAG, "%s is %dx%d, need 360x360; convert it with tools/sdcard.py", path.c_str(), info.width, info.height);
            ok = false;
        }
        ok = ok && jpeg_dec_process(dec, &io) == JPEG_ERR_OK;
    }
    if (dec) jpeg_dec_close(dec);
    heap_caps_free(data);
    return ok;
}
