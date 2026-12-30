#include "media_player.h"
#include "content.h"
#include "flash_data.h"
#include "guoguo_codec.h"

#include <esp_ae_rate_cvt.h>
#include <esp_audio_simple_dec.h>
#include <esp_heap_caps.h>
#include <esp_log.h>
#include <impl/esp_wav_dec.h>
#include <decoder/impl/esp_mp3_dec.h>
#include <decoder/impl/esp_pcm_dec.h>

#include <sys/stat.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <utility>

#define TAG "MediaPlayer"

static constexpr const char* kFlash = "flash:";
static constexpr int kClipRate = 16000, kTasteSeconds = 6;

// ADPCM：每个采样存 5 位，最高一位是正负。编码在 tools/adpcm.c
struct Adpcm {
    int value = 0, index = 0;
    int16_t Decode(int code) {
        static constexpr int8_t kIndex[16] = {-1, -1, -1, -1, -1, -1, -1, -1, 1, 2, 4, 6, 8, 10, 13, 16};
        static constexpr int16_t kStep[89] = {
            7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307,
            337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358,
            5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
        const int size = code & 15, delta = kStep[index] * (2 * size + 1) >> 4;
        value = std::clamp(code & 16 ? value - delta : value + delta, -32768, 32767);
        index = std::clamp(index + kIndex[size], 0, 88);
        return static_cast<int16_t>(value);
    }
};

// 正在播放的一段声音：读取、解码、混成单声道、转成喇叭的采样率
class Track {
public:
    ~Track() {
        if (rate_) esp_ae_rate_cvt_close(rate_);
        if (dec_) esp_audio_simple_dec_close(dec_);
        if (file_) fclose(file_);
        heap_caps_free(in_);
        heap_caps_free(out_);
    }

    static std::unique_ptr<Track> Open(const std::string& path, int out_rate, const uint8_t* voice) {
        auto t = std::unique_ptr<Track>(new Track);
        t->out_rate_ = out_rate;
        if (path.starts_with(kFlash)) return t->FindClip(voice, strtoul(path.c_str() + strlen(kFlash), nullptr, 16)) ? std::move(t) : nullptr;
        const auto dot = path.rfind('.');
        const bool wav = dot != std::string::npos && strcasecmp(path.c_str() + dot, ".wav") == 0;
        t->file_ = fopen(path.c_str(), "rb");
        if (!t->file_) {
            ESP_LOGW(TAG, "Cannot open %s", path.c_str());
            return nullptr;
        }
        struct stat st = {};
        fstat(fileno(t->file_), &st);
        t->size_ = std::max<long>(st.st_size, 1);
        t->in_ = static_cast<uint8_t*>(heap_caps_malloc(kInSize, MALLOC_CAP_SPIRAM));
        t->out_ = static_cast<uint8_t*>(heap_caps_malloc(kOutSize, MALLOC_CAP_SPIRAM));
        esp_audio_simple_dec_cfg_t cfg = {};
        cfg.dec_type = wav ? ESP_AUDIO_SIMPLE_DEC_TYPE_WAV : ESP_AUDIO_SIMPLE_DEC_TYPE_MP3;
        if (!t->in_ || !t->out_ || esp_audio_simple_dec_open(&cfg, &t->dec_) != ESP_AUDIO_ERR_OK) {
            ESP_LOGE(TAG, "Cannot start decoder for %s", path.c_str());
            return nullptr;
        }
        return t;
    }

    // 解出一小段声音。文件结束或损坏时返回 false。
    bool Next(std::vector<int16_t>& pcm) {
        pcm.clear();
        if (clip_) return NextOfClip(pcm);
        while (pcm.empty()) {
            if (pos_ == len_) {
                len_ = fread(in_, 1, kInSize, file_);
                pos_ = 0;
                if (len_ == 0) return false;
            }
            esp_audio_simple_dec_raw_t raw = {};
            raw.buffer = in_ + pos_;
            raw.len = len_ - pos_;
            raw.eos = feof(file_) != 0;
            esp_audio_simple_dec_out_t out = {};
            out.buffer = out_;
            out.len = kOutSize;
            const auto ret = esp_audio_simple_dec_process(dec_, &raw, &out);
            if (ret != ESP_AUDIO_ERR_OK) {
                ESP_LOGW(TAG, "Decode error %d", static_cast<int>(ret));
                return false;
            }
            pos_ += raw.consumed;
            if (raw.consumed == 0 && out.decoded_size == 0) pos_ = len_;      // 解不动就跳过这一块，避免死循环
            if (out.decoded_size > 0 && !Mono(out.decoded_size, pcm)) return false;
        }
        return true;
    }

    int loudness() const { return loudness_; }      // 原来有多响，给 Louder 用。存储卡上的文件不知道
    int permille() const { return static_cast<int>(static_cast<int64_t>(clip_ ? pos_ : ftell(file_)) * 1000 / size_); }

private:
    static constexpr size_t kInSize = 4096, kOutSize = 9216;      // MP3 一帧最多 1152×2 声道×2 字节

    // 语音包："SND2"、条数，然后每条 {哈希, 偏移, 字节数}。每条声音开头两个字节是它有多响
    bool FindClip(const uint8_t* voice, uint32_t hash) {
        if (!voice) return false;
        const auto* table = reinterpret_cast<const uint32_t*>(voice + 8);
        for (uint32_t i = 0, n = table[-1]; i < n; i++, table += 3) {
            if (table[0] != hash) continue;
            clip_ = voice + table[1] + 2;
            size_ = static_cast<long>(table[2]) - 2;
            loudness_ = clip_[-2] | clip_[-1] << 8;
            out_ = static_cast<uint8_t*>(heap_caps_malloc(kOutSize, MALLOC_CAP_SPIRAM));
            return out_ != nullptr;
        }
        return false;
    }

    bool NextOfClip(std::vector<int16_t>& pcm) {
        auto* s = reinterpret_cast<int16_t*>(out_);
        size_t n = 0;
        for (; pos_ + 5 <= static_cast<size_t>(size_) && n < 1024; pos_ += 5) {      // 5 个字节是 8 个采样
            uint64_t bits = 0;
            memcpy(&bits, clip_ + pos_, 5);
            for (int i = 0; i < 8; i++, bits >>= 5) s[n++] = adpcm_.Decode(bits & 31);
        }
        return n > 0 && Resample(s, n, kClipRate, pcm);
    }

    bool Mono(size_t bytes, std::vector<int16_t>& pcm) {
        esp_audio_simple_dec_info_t info = {};
        if (esp_audio_simple_dec_get_info(dec_, &info) != ESP_AUDIO_ERR_OK || info.bits_per_sample != 16 || info.channel < 1 || info.channel > 2) {
            ESP_LOGW(TAG, "Unsupported audio format");
            return false;
        }
        auto* s = reinterpret_cast<int16_t*>(out_);
        const size_t n = bytes / 2 / info.channel;
        if (info.channel == 2) for (size_t i = 0; i < n; i++) s[i] = static_cast<int16_t>((s[2 * i] + s[2 * i + 1]) / 2);
        return Resample(s, n, static_cast<int>(info.sample_rate), pcm);
    }

    bool Resample(int16_t* s, size_t n, int from, std::vector<int16_t>& pcm) {
        if (from == out_rate_) {
            pcm.assign(s, s + n);
            return true;
        }
        if (!rate_) {
            esp_ae_rate_cvt_cfg_t cfg = {};
            cfg.src_rate = static_cast<uint32_t>(from);
            cfg.dest_rate = static_cast<uint32_t>(out_rate_);
            cfg.channel = 1;
            cfg.bits_per_sample = 16;
            cfg.complexity = 2;
            cfg.perf_type = ESP_AE_RATE_CVT_PERF_TYPE_SPEED;
            if (esp_ae_rate_cvt_open(&cfg, &rate_) != ESP_AE_ERR_OK) {
                ESP_LOGE(TAG, "Cannot convert %d Hz", from);
                return false;
            }
        }
        uint32_t count = 0;
        esp_ae_rate_cvt_get_max_out_sample_num(rate_, n, &count);
        pcm.resize(count);
        esp_ae_rate_cvt_process(rate_, s, n, pcm.data(), &count);
        pcm.resize(count);
        return true;
    }

    FILE* file_ = nullptr;
    const uint8_t* clip_ = nullptr;      // 放 Flash 里的录音时用它，不用 file_
    Adpcm adpcm_;
    long size_ = 1;
    int out_rate_ = 0, loudness_ = Louder::kUnknown;
    uint8_t *in_ = nullptr, *out_ = nullptr;
    size_t pos_ = 0, len_ = 0;
    esp_audio_simple_dec_handle_t dec_ = nullptr;
    esp_ae_rate_cvt_handle_t rate_ = nullptr;
};

MediaPlayer::MediaPlayer(GuoguoCodec* codec) : codec_(codec), voice_(MapPartition("voice", "SND2")) {
    esp_mp3_dec_register();
    esp_pcm_dec_register();
    esp_wav_dec_register();
    queue_ = xQueueCreate(16, sizeof(Message));
    xTaskCreatePinnedToCore([](void* arg) { static_cast<MediaPlayer*>(arg)->Run(); }, "media", 6 * 1024, this, 4, nullptr, 0);
}

MediaPlayer::~MediaPlayer() = default;

void MediaPlayer::Send(Cmd cmd, const std::string* text, int a, int b, int c) {
    Message m = {cmd, a, b, c, text ? strdup(text->c_str()) : nullptr};
    if (xQueueSend(queue_, &m, 0) != pdTRUE) {
        ESP_LOGW(TAG, "Queue full, dropped command %d", static_cast<int>(cmd));
        free(m.text);
    }
}

void MediaPlayer::PlayStory(const std::string& path) { Send(Cmd::kPlayStory, &path); }
void MediaPlayer::PauseStory() { story_playing_ = false; Send(Cmd::kPauseStory); }      // 先置标志，正在写的这一小段之后就停
void MediaPlayer::ResumeStory() { Send(Cmd::kResumeStory); }
void MediaPlayer::StopStory() { story_playing_ = false; Send(Cmd::kStopStory); }
void MediaPlayer::Say(const std::string& text) { Send(Cmd::kSay, &text); }
void MediaPlayer::Announce(const std::string& title, const std::string& story) {
    const std::string both = title + '\n' + story;
    Send(Cmd::kAnnounce, &both);
}
void MediaPlayer::Beep(int from_hz, int to_hz, int ms) { Send(Cmd::kBeep, nullptr, from_hz, to_hz, ms); }
void MediaPlayer::Note(int hz) { Send(Cmd::kNote, nullptr, hz); }
void MediaPlayer::StopPrompt() { Send(Cmd::kStopPrompt); }

// FNV-1a，和 tools/voice.py 一致
uint32_t MediaPlayer::Hash(const std::string& text) {
    uint32_t h = 2166136261u;
    for (unsigned char c : text) h = (h ^ c) * 16777619u;
    return h;
}

std::string MediaPlayer::ClipPath(const std::string& text) {
    char name[24];
    snprintf(name, sizeof(name), "%s%08x", kFlash, static_cast<unsigned>(Hash(text)));
    return name;
}

// 家长在存储卡上放了自己录的，就用自己录的
bool MediaPlayer::OpenPrompt(const std::string& text) {
    char base[64];
    snprintf(base, sizeof(base), "%s/guoguo/say/%08x", Content::kRoot, static_cast<unsigned>(Hash(text)));
    std::string path = ClipPath(text);
    struct stat st;
    for (const char* ext : {".wav", ".mp3"}) if (stat((std::string(base) + ext).c_str(), &st) == 0) path = std::string(base) + ext;
    prompt_left_ = 0;
    fresh_ = true;
    prompt_ = Track::Open(path, codec_->output_sample_rate(), voice_);
    return prompt_ != nullptr;
}

void MediaPlayer::Handle(const Message& m) {
    switch (m.cmd) {
        case Cmd::kPlayStory:
            prompt_.reset();
            fresh_ = true;
            story_ = Track::Open(m.text, codec_->output_sample_rate(), voice_);
            story_playing_ = story_ != nullptr;
            if (!story_ && on_ended) on_ended();
            break;
        case Cmd::kPauseStory:      // 点得快时，前面排队的“放”刚把标志改成 true，这里要再改回来
            story_playing_ = false;
            break;
        case Cmd::kResumeStory:
            prompt_.reset();
            fresh_ = true;
            story_playing_ = story_ != nullptr;
            break;
        case Cmd::kStopStory:
            story_playing_ = false;
            story_.reset();
            break;
        case Cmd::kSay:
            if (story_playing_) break;
            if (OpenPrompt(m.text)) ESP_LOGI(TAG, "Say: %s", m.text);
            else ESP_LOGW(TAG, "No recording for: %s", m.text);
            break;
        case Cmd::kAnnounce: {
            char* story = strchr(m.text, '\n');
            *story++ = 0;
            if (story_playing_ || OpenPrompt(m.text) || !*story) break;
            prompt_ = Track::Open(story, codec_->output_sample_rate(), voice_);
            prompt_left_ = kTasteSeconds * codec_->output_sample_rate();
            break;
        }
        case Cmd::kBeep:
            if (!story_playing_ && !prompt_) PlayTone(m.a, m.b, m.c);
            break;
        case Cmd::kNote:
            prompt_.reset();
            if (!story_playing_) PlayTone(m.a, m.a, 700, true);
            break;
        case Cmd::kStopPrompt:
            prompt_.reset();
            break;
    }
    free(m.text);
}

// bell：加一点泛音，一下子响起来，慢慢散掉。孩子点得快时，后面又有事情排着队，就不等它散完
void MediaPlayer::PlayTone(int from_hz, int to_hz, int ms, bool bell) {
    const int rate = codec_->output_sample_rate(), total = rate * ms / 1000, piece = rate / 50;
    std::vector<int16_t> pcm;
    float phase = 0;
    for (int i = 0; i < total && !(bell && i && uxQueueMessagesWaiting(queue_));) {
        const bool first = i == 0;
        pcm.resize(std::min(piece, total - i));
        for (auto& s : pcm) {
            const float k = static_cast<float>(i) / total, left = 1 - k;
            phase += 6.2831853f * (from_hz + (to_hz - from_hz) * k) / rate;
            if (phase > 6.2831853f) phase -= 6.2831853f;
            const float wave = bell ? (sinf(phase) + 0.35f * sinf(2 * phase)) * 9000 * left * left * left : sinf(phase) * 6000 * left;
            s = static_cast<int16_t>(wave * std::min(1.0f, i++ / 60.0f));
        }
        codec_->PlayMedia(pcm, first ? Louder::kTarget : Louder::kContinue);      // 不用再放大
    }
}

void MediaPlayer::Run() {
    std::vector<int16_t> pcm;
    int reported = -1;
    for (;;) {
        Track* track = prompt_ ? prompt_.get() : story_playing_ ? story_.get() : nullptr;
        codec_->SetMediaActive(track != nullptr);
        Message m;
        if (xQueueReceive(queue_, &m, track ? 0 : portMAX_DELAY) == pdTRUE) {
            Handle(m);
            continue;
        }
        const bool is_story = track == story_.get();
        if (track->Next(pcm)) {
            if (!is_story && prompt_left_ > 0) {      // 只放开头：最后半秒慢慢变轻
                const int fade = codec_->output_sample_rate() / 2;
                for (auto& s : pcm) s = static_cast<int16_t>(prompt_left_ >= fade ? s : prompt_left_ <= 0 ? 0 : s * prompt_left_ / fade), prompt_left_--;
                if (prompt_left_ <= 0) prompt_.reset();
            }
            codec_->PlayMedia(pcm, std::exchange(fresh_, false) ? track->loudness() : Louder::kContinue);
            const int p = is_story ? track->permille() : reported;
            if (is_story && p / 5 != reported / 5) {
                reported = p;
                if (on_progress) on_progress(p);
            }
        } else if (is_story) {
            story_.reset();
            story_playing_ = false;
            reported = -1;
            if (on_ended) on_ended();
        } else {
            prompt_.reset();
        }
    }
}
