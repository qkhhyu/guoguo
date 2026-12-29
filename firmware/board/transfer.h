// 传内容：手机或电脑打开玩具上的网页，往存储卡里放故事和照片。
// 只在家长打开设置里的“内容”那一页时才开，每次换一个 4 位口令，离开就关。只在家里的 Wi-Fi 内能访问。
#pragma once
#include <esp_http_server.h>
#include <sdmmc_cmd.h>

#include <atomic>
#include <string>

class Transfer {
public:
    explicit Transfer(const sdmmc_card_t* card) : card_(card) {}

    bool Start();
    void Stop();                                    // 正在收的文件会作废。最多等两三秒
    bool running() const { return server_ != nullptr; }
    const char* code() const { return code_; }

    // 以下可在任何任务里读
    int received() const { return received_; }      // 收到了几个
    int permille() const { return permille_; }      // 正在收的到哪了，没在收是 -1
    bool changed() const { return changed_; }       // 卡上的内容有没有变过
    int idle_seconds() const;                       // 多久没人用了

    // 下面几个不碰硬件，在电脑上测（tools/hosttest.py）
    static std::string Decode(const std::string& s);          // 网址里的 %E5%B0%8F -> 小
    static bool Allowed(const std::string& path);             // 只许碰 stories/ 和 photos/ 里的声音和图片
    static std::string Quote(const std::string& s);           // 给 JSON 加引号

private:
    static esp_err_t Page(httpd_req_t* req);
    static esp_err_t List(httpd_req_t* req);
    static esp_err_t Get(httpd_req_t* req);
    static esp_err_t Put(httpd_req_t* req);
    static esp_err_t Delete(httpd_req_t* req);
    static esp_err_t Rename(httpd_req_t* req);

    static Transfer& Of(httpd_req_t* req);
    bool Enter(httpd_req_t* req);                   // 核对口令。不对就回绝并返回 false
    static std::string Query(httpd_req_t* req, const char* key);
    static esp_err_t Fail(httpd_req_t* req, const char* status, const char* why);
    static esp_err_t Done(httpd_req_t* req);
    std::string Folder(const char* name) const;     // 一个文件夹里的文件，写成 JSON

    const sdmmc_card_t* card_;
    httpd_handle_t server_ = nullptr;
    char code_[8] = "";
    int wrong_ = 0;
    std::atomic<int> received_{0}, permille_{-1};
    std::atomic<bool> changed_{false}, stopping_{false};
    std::atomic<uint32_t> used_at_{0};
};
