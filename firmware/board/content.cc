#include "content.h"
#include "config.h"
#include "kids_ui.h"

#include <dirent.h>
#include <driver/sdmmc_host.h>
#include <esp_heap_caps.h>
#include <esp_jpeg_dec.h>
#include <esp_log.h>
#include <esp_timer.h>
#include <esp_vfs_fat.h>
#include <fcntl.h>
#include <unistd.h>

#include <algorithm>
#include <cstring>

#define TAG "Content"

static constexpr size_t kKeep = 1400 * 1024;      // 解好的图最多占这么多：手机拍的照片，正在看的和左右两张都放得下
static constexpr size_t kReserve = 1024 * 1024;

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
    while (Drop()) {}      // 同名的图可能换过了，下次用到重新读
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

int32_t Content::Front(int fd, int32_t size, Size* dots) {
    struct { Size s; char tag[4]; } tail = {};
    constexpr int32_t kTail = sizeof(tail);
    if (size <= kTail || pread(fd, &tail, kTail, size - kTail) != kTail || memcmp(tail.tag, "R565", 4) != 0) return size;
    const int w = tail.s.w, h = tail.s.h, front = size - kTail - w * h * 2;
    if (!w || !h || std::max(w, h) > kLongest || w * h > kMostPixels || front <= 0) return size;
    if (dots) *dots = tail.s;
    return front;
}

const lv_image_dsc_t* Content::Image(const std::string& path) {
    for (auto& s : slots_) {
        if (s.path != path) continue;
        s.used = ++clock_;
        return &s.dsc;
    }
    const int64_t t0 = esp_timer_get_time();
    const int fd = open(path.c_str(), O_RDONLY);
    if (fd < 0) return nullptr;
    const int32_t size = lseek(fd, 0, SEEK_END);
    Size dots = {};
    const int32_t front = Front(fd, size, &dots);
    Slot* s = nullptr;
    if (dots.w) {
        s = Room(dots.w, dots.h);
        if (s && pread(fd, const_cast<uint8_t*>(s->dsc.data), s->dsc.data_size, front) != static_cast<ssize_t>(s->dsc.data_size)) {
            Clear(*s);
            s = nullptr;
        }
    } else if (size > 0 && size <= kMaxJpeg) {
        auto* jpeg = static_cast<uint8_t*>(heap_caps_malloc(size, MALLOC_CAP_SPIRAM));
        if (jpeg && pread(fd, jpeg, size, 0) == size) s = Decode(jpeg, size);
        heap_caps_free(jpeg);
    }
    close(fd);
    if (!s) {
        ESP_LOGW(TAG, "Cannot show %s (%d bytes); convert it with tools/sdcard.py", path.c_str(), static_cast<int>(size));
        return nullptr;
    }
    s->path = path;
    s->used = ++clock_;
    ESP_LOGI(TAG, "Loaded %s, %dx%d%s, in %d ms", path.c_str(), static_cast<int>(s->dsc.header.w), static_cast<int>(s->dsc.header.h), dots.w ? "" : " JPEG", static_cast<int>((esp_timer_get_time() - t0) / 1000));
    return &s->dsc;
}

void* Content::Alloc(size_t bytes) {
    return heap_caps_get_free_size(MALLOC_CAP_SPIRAM) > bytes + kReserve ? heap_caps_aligned_alloc(16, bytes, MALLOC_CAP_SPIRAM) : nullptr;
}

void Content::Clear(Slot& s) {
    heap_caps_free(const_cast<uint8_t*>(s.dsc.data));
    s = {};
}

bool Content::Drop() {
    Slot* oldest = nullptr;
    for (auto& s : slots_) if (s.dsc.data && (!oldest || s.used < oldest->used)) oldest = &s;
    if (oldest) Clear(*oldest);
    return oldest;
}

Content::Slot* Content::Room(int w, int h) {
    const size_t bytes = w * h * 2;
    Slot* s;
    while (true) {
        size_t total = bytes;
        s = nullptr;
        for (auto& t : slots_) {
            total += t.dsc.data_size;
            if (!t.dsc.data) s = &t;
        }
        if (s && total <= kKeep) break;
        Drop();
    }
    void* pixels = Alloc(bytes);
    while (!pixels && (kids_ui_spare() || Drop())) pixels = Alloc(bytes);      // 看照片时用不着的插画，先让位
    if (!pixels) return nullptr;
    s->dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
    s->dsc.header.cf = LV_COLOR_FORMAT_RGB565;
    s->dsc.header.w = w;
    s->dsc.header.h = h;
    s->dsc.header.stride = w * 2;
    s->dsc.data = static_cast<uint8_t*>(pixels);
    s->dsc.data_size = bytes;
    return s;
}

// 一次解 8 行（颜色减半的 JPEG 是 16 行），马上换成屏幕的颜色，不用另外放一整张原色的图
Content::Slot* Content::Decode(const uint8_t* jpeg, int size) {
    jpeg_dec_config_t cfg = DEFAULT_JPEG_DEC_CONFIG();
    cfg.output_type = JPEG_PIXEL_FORMAT_RGB888;
    cfg.block_enable = true;
    jpeg_dec_handle_t dec = nullptr;
    if (jpeg_dec_open(&cfg, &dec) != JPEG_ERR_OK) return nullptr;
    jpeg_dec_io_t io = {};
    io.inbuf = const_cast<uint8_t*>(jpeg);
    io.inbuf_len = size;
    jpeg_dec_header_info_t info = {};
    int bytes = 0;
    Slot* s = nullptr;
    if (jpeg_dec_parse_header(dec, &io, &info) == JPEG_ERR_OK) {
        const int w = info.width, h = info.height;
        if (!w || !h || w % 8 || h % 8 || std::max(w, h) > kLongest || w * h > kMostPixels) {
            ESP_LOGW(TAG, "%dx%d does not fit", w, h);
        } else if (jpeg_dec_get_outbuf_len(dec, &bytes) == JPEG_ERR_OK && (io.outbuf = static_cast<uint8_t*>(heap_caps_aligned_alloc(16, bytes, MALLOC_CAP_SPIRAM)))) {
            s = Room(w, h);
            for (int y = 0; s && y < h;) {
                const int rows = jpeg_dec_process(dec, &io) == JPEG_ERR_OK ? std::min(io.out_size / (w * 3), h - y) : 0;
                if (rows > 0) {
                    kids_ui_dither(io.outbuf, reinterpret_cast<uint16_t*>(const_cast<uint8_t*>(s->dsc.data)) + y * w, w, rows, y);
                    y += rows;
                } else {
                    Clear(*s);
                    s = nullptr;
                }
            }
        }
    }
    heap_caps_free(io.outbuf);
    jpeg_dec_close(dec);
    return s;
}
