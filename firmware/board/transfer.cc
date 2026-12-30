#include "transfer.h"
#include "content.h"
#include "transfer_page.h"

#include <ff.h>
#include <diskio_sdmmc.h>      // 要用到 ff.h 里的类型，不能换到前面
#include <esp_heap_caps.h>
#include <esp_log.h>
#include <esp_random.h>
#include <esp_timer.h>
#include <esp_vfs_fat.h>
#include <fcntl.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cctype>
#include <cstring>
#include <memory>

#define TAG "Transfer"

static constexpr size_t kChunk = 8 * 1024;
static constexpr int kMaxWrong = 20;

static uint32_t Seconds() { return static_cast<uint32_t>(esp_timer_get_time() / 1000000); }
static std::string Full(const std::string& path) { return std::string(Content::kRoot) + "/" + path; }

int Transfer::idle_seconds() const { return static_cast<int>(Seconds() - used_at_); }
Transfer& Transfer::Of(httpd_req_t* req) { return *static_cast<Transfer*>(req->user_ctx); }

bool Transfer::Start() {
    if (server_) return true;
    if (!card_) return false;
    snprintf(code_, sizeof(code_), "%04u", static_cast<unsigned>(1000 + esp_random() % 9000));
    wrong_ = 0;
    received_ = 0;
    permille_ = -1;
    changed_ = stopping_ = false;
    used_at_ = Seconds();

    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.stack_size = 8 * 1024;
    cfg.task_caps = MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT;      // 内部内存紧张，栈放外部
    cfg.ctrl_port += 1;                                       // 配网的网页用了默认的那个
    cfg.max_open_sockets = 4;
    cfg.lru_purge_enable = true;
    cfg.recv_wait_timeout = 2;
    const esp_err_t err = httpd_start(&server_, &cfg);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Cannot start the web server: %s", esp_err_to_name(err));
        server_ = nullptr;
        return false;
    }
    const httpd_uri_t routes[] = {
        {"/", HTTP_GET, Page, this},          {"/api/list", HTTP_GET, List, this},     {"/api/file", HTTP_GET, Get, this},
        {"/api/file", HTTP_PUT, Put, this},   {"/api/file", HTTP_DELETE, Delete, this}, {"/api/rename", HTTP_POST, Rename, this},
    };
    for (const auto& r : routes) httpd_register_uri_handler(server_, &r);
    ESP_LOGI(TAG, "Started, code %s", code_);
    return true;
}

void Transfer::Stop() {
    if (!server_) return;
    stopping_ = true;
    httpd_stop(server_);
    server_ = nullptr;
    permille_ = -1;
    ESP_LOGI(TAG, "Stopped, received %d", received());
}

// ---------- 小工具 ----------
std::string Transfer::Decode(const std::string& s) {
    auto hex = [](char c) { return c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : -1; };
    std::string out;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '%' && i + 2 < s.size() && hex(s[i + 1]) >= 0 && hex(s[i + 2]) >= 0) {
            out += static_cast<char>(hex(s[i + 1]) << 4 | hex(s[i + 2]));
            i += 2;
        } else {
            out += s[i] == '+' ? ' ' : s[i];
        }
    }
    return out;
}

bool Transfer::Allowed(const std::string& path) {
    const size_t slash = path.find('/'), dot = path.rfind('.');
    if (slash == std::string::npos || dot == std::string::npos || dot <= slash + 1 || path.size() > 200) return false;
    const std::string folder = path.substr(0, slash), name = path.substr(slash + 1);
    std::string ext = path.substr(dot);
    for (char& c : ext) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));      // 用读卡器放进去的，可能是 .MP3
    if (name[0] == '.' || name[0] == ' ') return false;
    for (unsigned char c : name) if (c < 32 || strchr("\\/:*?\"<>|", c)) return false;
    return (folder == "stories" && (ext == ".mp3" || ext == ".wav" || ext == ".jpg")) || (folder == "photos" && (ext == ".jpg" || ext == ".jpeg"));
}

std::string Transfer::Quote(const std::string& s) {
    std::string out = "\"";
    for (unsigned char c : s) {
        if (c < 32) continue;
        if (c == '"' || c == '\\') out += '\\';
        out += static_cast<char>(c);
    }
    return out + '"';
}

std::string Transfer::Query(httpd_req_t* req, const char* key) {
    std::string query(httpd_req_get_url_query_len(req) + 1, 0), value(query.size(), 0);
    if (httpd_req_get_url_query_str(req, query.data(), query.size()) != ESP_OK || httpd_query_key_value(query.c_str(), key, value.data(), value.size()) != ESP_OK) return "";
    return Decode(value.c_str());
}

esp_err_t Transfer::Fail(httpd_req_t* req, const char* status, const char* why) {
    ESP_LOGW(TAG, "%s: %s", status, why);
    httpd_resp_set_status(req, status);
    httpd_resp_set_type(req, "text/plain; charset=utf-8");
    httpd_resp_set_hdr(req, "Connection", "close");      // 没收完的内容不要了
    httpd_resp_sendstr(req, why);
    return ESP_FAIL;
}

esp_err_t Transfer::Done(httpd_req_t* req) {
    Of(req).changed_ = true;
    return httpd_resp_sendstr(req, "ok");
}

bool Transfer::Enter(httpd_req_t* req) {
    used_at_ = Seconds();
    char code[8] = "";
    if (httpd_req_get_hdr_value_str(req, "X-Code", code, sizeof(code)) != ESP_OK) strlcpy(code, Query(req, "k").c_str(), sizeof(code));
    if (wrong_ < kMaxWrong && strcmp(code, code_) == 0) return true;
    wrong_++;
    Fail(req, "403 Forbidden", wrong_ < kMaxWrong ? "口令不对" : "错太多次了，请在玩具上退出再进一次");
    return false;
}

// ---------- 网页和接口 ----------
esp_err_t Transfer::Page(httpd_req_t* req) {
    Of(req).used_at_ = Seconds();
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Content-Encoding", "gzip");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, reinterpret_cast<const char*>(kTransferPage), sizeof(kTransferPage));
}

std::string Transfer::Folder(const char* name) const {
    char path[32];
    snprintf(path, sizeof(path), "%u:/%s", ff_diskio_get_pdrv_card(card_), name);
    std::string out = "[";
    FF_DIR dir;
    if (f_opendir(&dir, path) != FR_OK) return "[]";
    auto info = std::make_unique<FILINFO>();
    while (f_readdir(&dir, info.get()) == FR_OK && info->fname[0]) {
        if (info->fattrib & AM_DIR || !Allowed(std::string(name) + "/" + info->fname)) continue;
        if (out.size() > 1) out += ',';
        out += "{\"name\":" + Quote(info->fname) + ",\"size\":" + std::to_string(info->fsize) + "}";
    }
    f_closedir(&dir);
    return out + "]";
}

esp_err_t Transfer::List(httpd_req_t* req) {
    auto& t = Of(req);
    if (!t.Enter(req)) return ESP_FAIL;
    uint64_t total = 0, free = 0;
    esp_vfs_fat_info(Content::kRoot, &total, &free);
    const std::string json = "{\"total\":" + std::to_string(total) + ",\"free\":" + std::to_string(free) + ",\"stories\":" + t.Folder("stories") + ",\"photos\":" + t.Folder("photos") + "}";
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, json.data(), static_cast<ssize_t>(json.size()));
}

static bool Ends(const std::string& path, const char* ext) { return path.size() >= strlen(ext) && strcasecmp(path.c_str() + path.size() - strlen(ext), ext) == 0; }
static bool IsImage(const std::string& path) { return Ends(path, ".jpg") || Ends(path, ".jpeg"); }

esp_err_t Transfer::Get(httpd_req_t* req) {
    auto& t = Of(req);
    if (!t.Enter(req)) return ESP_FAIL;
    const std::string path = Query(req, "path");
    const int fd = Allowed(path) ? open(Full(path).c_str(), O_RDONLY) : -1;
    if (fd < 0) return Fail(req, "404 Not Found", "没有这个文件");
    httpd_resp_set_type(req, IsImage(path) ? "image/jpeg" : Ends(path, ".mp3") ? "audio/mpeg" : "audio/wav");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    int32_t left = lseek(fd, 0, SEEK_END);
    if (IsImage(path)) left = Content::Front(fd, left);      // 后面是给玩具看的，手机用不着
    lseek(fd, 0, SEEK_SET);
    auto* buf = static_cast<char*>(heap_caps_malloc(kChunk, MALLOC_CAP_DMA));
    esp_err_t err = buf ? ESP_OK : ESP_ERR_NO_MEM;
    for (ssize_t n; err == ESP_OK && !t.stopping_ && (n = read(fd, buf, std::min<size_t>(kChunk, left))) > 0; left -= n) err = httpd_resp_send_chunk(req, buf, n);
    heap_caps_free(buf);
    close(fd);
    return err == ESP_OK && !t.stopping_ ? httpd_resp_send_chunk(req, nullptr, 0) : ESP_FAIL;
}

// 先写进临时文件，收齐了再改名。中途断了不会留下半个故事
esp_err_t Transfer::Put(httpd_req_t* req) {
    auto& t = Of(req);
    if (!t.Enter(req)) return ESP_FAIL;
    const std::string path = Query(req, "path");
    const size_t size = req->content_len;
    if (!Allowed(path) || size == 0) return Fail(req, "400 Bad Request", "文件名不行，换一个试试");
    if (IsImage(path) && size > Content::kMaxFile) return Fail(req, "413 Payload Too Large", "图片太大了");
    uint64_t total = 0, free = 0;
    esp_vfs_fat_info(Content::kRoot, &total, &free);
    if (size + 1024 * 1024 > free) return Fail(req, "507 Insufficient Storage", "存储卡满了，先删掉一些");

    const std::string folder = path.substr(0, path.find('/')), part = Full(folder + "/.part"), full = Full(path);
    mkdir(Full(folder).c_str(), 0775);
    auto* buf = static_cast<char*>(heap_caps_malloc(kChunk, MALLOC_CAP_DMA));
    const int fd = buf ? open(part.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0664) : -1;
    size_t got = 0;
    bool ok = fd >= 0;
    const int64_t begin = esp_timer_get_time();
    t.permille_ = 0;
    while (ok && got < size && !t.stopping_) {
        size_t n = 0;      // 攒满一块再写，比来一点写一点快得多
        const size_t want = std::min(kChunk, size - got);
        for (int waits = 0; n < want && !t.stopping_;) {
            const int r = httpd_req_recv(req, buf + n, want - n);
            if (r > 0) n += static_cast<size_t>(r), waits = 0;
            else if (r != HTTPD_SOCK_ERR_TIMEOUT || ++waits > 4) break;      // 断了，或者十秒没动静
        }
        ok = n == want && write(fd, buf, n) == static_cast<ssize_t>(n);
        got += n;
        t.permille_ = static_cast<int>(static_cast<uint64_t>(got) * 1000 / size);
        t.used_at_ = Seconds();
    }
    if (fd >= 0) ok = close(fd) == 0 && ok;
    heap_caps_free(buf);
    ok = ok && got == size;
    if (ok) {
        unlink(full.c_str());
        ok = rename(part.c_str(), full.c_str()) == 0;
    }
    t.permille_ = -1;
    if (!ok) {
        unlink(part.c_str());
        return Fail(req, "500 Internal Server Error", "没传完，再试一次");
    }
    t.received_++;
    ESP_LOGI(TAG, "Received %u KB in %d ms", static_cast<unsigned>(size / 1024), static_cast<int>((esp_timer_get_time() - begin) / 1000));
    return Done(req);
}

esp_err_t Transfer::Delete(httpd_req_t* req) {
    if (!Of(req).Enter(req)) return ESP_FAIL;
    const std::string path = Query(req, "path");
    if (!Allowed(path) || unlink(Full(path).c_str()) != 0) return Fail(req, "404 Not Found", "没有这个文件");
    return Done(req);
}

esp_err_t Transfer::Rename(httpd_req_t* req) {
    if (!Of(req).Enter(req)) return ESP_FAIL;
    const std::string from = Query(req, "path"), to = Query(req, "to");
    struct stat st;
    if (!Allowed(from) || !Allowed(to)) return Fail(req, "400 Bad Request", "名字不行，换一个试试");
    if (stat(Full(to).c_str(), &st) == 0) return Fail(req, "409 Conflict", "已经有同名的了");
    if (rename(Full(from).c_str(), Full(to).c_str()) != 0) return Fail(req, "404 Not Found", "没有这个文件");
    return Done(req);
}
