#include "sensors.h"
#include "application.h"
#include "config.h"
#include "settings.h"

#include <driver/usb_serial_jtag.h>
#include <esp_attr.h>
#include <esp_log.h>
#include <esp_rtc_time.h>
#include <esp_system.h>
#include <esp_timer.h>
#include <sys/time.h>

#include <algorithm>
#include <cstdlib>
#include <ctime>

#define TAG "Sensors"

static constexpr uint8_t kGauge = 0x55, kClock = 0x51, kMotion = 0x6B;
static constexpr int kTimeout = 50;
static constexpr int64_t kSince2025 = 1735689600;      // 比这还早的时间肯定不对

// 断电睡觉时也留着：这一觉开始时的样子；打开电源以来一共睡了几次、多久、用了多少电。半夜被碰醒过，也能算清楚
static RTC_DATA_ATTR struct { int64_t at; int mah, millivolts; } before_nap;
static RTC_DATA_ATTR struct { int times, minutes, mah; } naps;
static RTC_DATA_ATTR int moved_at;      // 上一次动，是打开电源后第几秒

static int64_t Uptime() { return esp_timer_get_time() / 1000000; }

i2c_master_dev_handle_t Sensors::Open(uint8_t address, const char* name) {
    i2c_master_dev_handle_t dev = nullptr;
    i2c_device_config_t cfg = {};
    cfg.device_address = address;
    cfg.scl_speed_hz = 100 * 1000;
    if (i2c_master_probe(bus_, address, kTimeout) != ESP_OK || i2c_master_bus_add_device(bus_, &cfg, &dev) != ESP_OK) {
        ESP_LOGW(TAG, "%s does not answer", name);
        return nullptr;
    }
    return dev;
}

bool Sensors::Read(i2c_master_dev_handle_t dev, uint8_t reg, void* data, size_t size) {
    return dev && i2c_master_transmit_receive(dev, &reg, 1, static_cast<uint8_t*>(data), size, kTimeout) == ESP_OK;
}

int Sensors::Word(i2c_master_dev_handle_t dev, uint8_t reg) {
    uint8_t b[2];
    for (int i = 0; i < 3; i++) if (Read(dev, reg, b, 2) && (b[0] & b[1]) != 0xFF) return b[0] | b[1] << 8;      // 偶尔会读到全是 1，再问一次
    return -1;
}

Sensors::Sensors(i2c_master_bus_handle_t bus) : bus_(bus) {
    uint8_t id = 0;
    gpio_config_t pin = {};
    pin.pin_bit_mask = BIT64(MOTION_INT_PIN);
    pin.mode = GPIO_MODE_INPUT;
    ESP_ERROR_CHECK(gpio_config(&pin));
    motion_ = Open(kMotion, "Motion sensor");
    if (motion_ && esp_reset_reason() != ESP_RST_DEEPSLEEP) {      // 断电睡觉时六轴没断电，还记着怎么做
        Read(motion_, 0x00, &id, 1);
        const bool ok = WatchMotion() || WatchMotion();
        ESP_LOGI(TAG, "Motion sensor id 0x%02x (expected 0x05), %s", id, ok ? "watching" : "not watching");
    }

    gauge_ = Open(kGauge, "Battery gauge");
    if (gauge_) {
        ESP_LOGI(TAG, "Battery gauge: %d%%, %d mV, %d mA, status 0x%04x, %d of %d mAh, design %d mAh", Word(gauge_, 0x2C), Word(gauge_, 0x08),
                 static_cast<int16_t>(Word(gauge_, 0x0C)), Word(gauge_, 0x0A), Word(gauge_, 0x10), Word(gauge_, 0x12), Word(gauge_, 0x3C));
        ReadBattery();
    }

    tz_ = Settings("guoguo").GetString("tz", "UTC-08:00");
    setenv("TZ", tz_.c_str(), 1);
    tzset();
    clock_ = Open(kClock, "Clock");
    uint8_t bcd[7] = {}, control = 0;
    if (Read(clock_, 0x00, &control, 1) && Read(clock_, 0x04, bcd, sizeof(bcd))) {
        const int64_t utc = ToSeconds(bcd);
        ESP_LOGI(TAG, "Clock: control 0x%02x, %s", control, utc < 0 ? "not set yet" : "running");
        if (utc >= kSince2025) {      // 断电睡觉时系统自己的钟走不准，也以它为准
            const timeval tv = {static_cast<time_t>(utc), 0};
            settimeofday(&tv, nullptr);
        }
    }
    offset_ = time(nullptr) - Uptime();
}

void Sensors::BeforeNap() { before_nap = {time(nullptr), Word(gauge_, 0x10), Word(gauge_, 0x08)}; }

void Sensors::AfterNap(const char* woken_by, int looks) {
    const int minutes = static_cast<int>((time(nullptr) - before_nap.at) / 60), left = Word(gauge_, 0x10), mah = left < 0 || before_nap.mah < 0 ? 0 : before_nap.mah - left;
    naps = {naps.times + 1, naps.minutes + minutes, naps.mah + mah};
    char s[200];
    snprintf(s, sizeof(s), "Slept %d min, looked around %d times, used %d mAh, %d -> %d mV, woken by %s. Since power on: %d naps, %d min, %d mAh", minutes, looks, mah, before_nap.millivolts, Word(gauge_, 0x08), woken_by, naps.times, naps.minutes, naps.mah);
    nap_ = s;
    ESP_LOGI(TAG, "%s", s);
}

// 让六轴自己盯着，断电睡觉时也开着：一秒看 11 次，和上一次差 0.06 g 以上就算动了。
// 平静地拿到眼前，算下来大约差 0.06～0.15 g；躺在桌上，量到的抖动只有 0.012 g 上下。
// 动一次，INT1 就翻一次电平，要到下一次动才翻回来。手册说读过 STATUS1 就复原，在板子上量过，不会。
// 看得这么慢是为了省电，而且桌子被碰一下那种很快的抖动，大半会被它滤掉。步骤见 QMI8658A 手册第 12 章
bool Sensors::WatchMotion() {
    auto write = [this](uint8_t reg, uint8_t value) {
        const uint8_t data[] = {reg, value};
        return i2c_master_transmit(motion_, data, sizeof(data), kTimeout) == ESP_OK;
    };
    auto finished = [this](bool want) {      // 它做完一条命令，会在 STATUSINT 里说一声
        uint8_t status = 0;
        for (int i = 0; i < 20; i++) {
            if (Read(motion_, 0x2D, &status, 1) && (status >> 7) == want) return true;
            vTaskDelay(1);
        }
        return false;
    };
    if (!write(0x60, 0xB0)) return false;      // 复位，最多要 15 毫秒
    vTaskDelay(pdMS_TO_TICKS(30));
    return write(0x09, 0x80)                          // CTRL8：命令做完了看寄存器，不占用 INT1
           && write(0x03, 0x0E)                       // CTRL2：±2 g，省电，一秒 11 次
           && write(0x0B, 60) && write(0x0C, 0x84)    // CAL1：差 60 mg 算动了；用 INT1，从高电平开始，头 4 次不算
           && write(0x0A, 0x08) && finished(true) && write(0x0A, 0x00) && finished(false)      // CTRL9：就照上面的做
           && write(0x08, 0x01) && write(0x02, 0x48);      // CTRL7：开始；CTRL1：接通 INT1
}

int Sensors::Moved() {
    uint8_t status = 0;
    if (!Read(motion_, 0x2F, &status, 1) || status == 0xFF || !(status & 0x04)) return -1;
    const int now = static_cast<int>(esp_rtc_get_time_us() / 1000000), still = now - moved_at;      // 这个钟断电睡觉时也在走
    moved_at = now;
    return still;
}

bool Sensors::PickedUp() {
    const int level = gpio_get_level(MOTION_INT_PIN);
    if (level == motion_level_) return false;
    motion_level_ = level;
    Moved();
    return lift_.Moved(esp_timer_get_time() / 1000);
}

bool Sensors::StillMoving() {
    int level = gpio_get_level(MOTION_INT_PIN), moves = 0;
    for (int i = 0; i < 100 && moves < 2; i++) {
        vTaskDelay(pdMS_TO_TICKS(10));
        if (gpio_get_level(MOTION_INT_PIN) != level) level = !level, moves++;
    }
    return moves == 2;
}

// 板子没有哪个脚看得到充电线，只能看电流：插着线时用的是线的电，电池不放电。
// 线的电不够用时电池也会帮忙，看起来像没插线，所以连着电脑就一定不算
bool Sensors::on_battery() const { return draining_ >= 3 && !usb_serial_jtag_is_connected(); }

void Sensors::ReadBattery() {
    const int gauge = Word(gauge_, 0x2C), millivolts = Word(gauge_, 0x08), current = Word(gauge_, 0x0C);
    if (gauge < 0 || millivolts < 0 || current < 0) return;      // 偶尔没读到就沿用上次的
    battery_ = Percent(gauge, millivolts);
    const int milliamps = static_cast<int16_t>(current);
    charging_ = milliamps > 15;
    draining_ = milliamps < -15 ? draining_ + 1 : 0;
}

void Sensors::EverySecond() {
    if (gauge_ && ++seconds_ % 10 == 0) ReadBattery();

    const int64_t now = time(nullptr), offset = now - Uptime();
    if (now < kSince2025 || std::abs(offset - offset_) <= 2) return;
    offset_ = offset;
    ESP_LOGI(TAG, "Time came from the network; clock chip %s", WriteClock(now) ? "updated" : "not updated");
    const char* tz = getenv("TZ");
    if (tz && tz_ != tz) {
        tz_ = tz;
        Application::GetInstance().Schedule([tz = tz_] { Settings("guoguo", true).SetString("tz", tz); });
    }
}

bool Sensors::WriteClock(int64_t utc) {
    uint8_t control = 0, data[8] = {0x04};
    FromSeconds(utc, data + 1);
    if (!Read(clock_, 0x00, &control, 1)) return false;
    // 先停表再写，免得写到一半进位；电容选择等原有设置不动
    const uint8_t stop[] = {0x00, static_cast<uint8_t>(control | 0x20)}, start[] = {0x00, static_cast<uint8_t>(control & ~0x20)};
    return i2c_master_transmit(clock_, stop, 2, kTimeout) == ESP_OK && i2c_master_transmit(clock_, data, sizeof(data), kTimeout) == ESP_OK &&
           i2c_master_transmit(clock_, start, 2, kTimeout) == ESP_OK;
}

// 日期换算用的是把一年从三月算起的办法，闰日落在年底，不用查表
int64_t Sensors::ToSeconds(const uint8_t bcd[7]) {
    auto dec = [bcd](int i, int mask) { return (bcd[i] & mask) / 16 * 10 + (bcd[i] & mask & 15); };
    if (bcd[0] & 0x80) return -1;      // 芯片自己说停过电，时间不可信
    const int second = dec(0, 0x7F), minute = dec(1, 0x7F), hour = dec(2, 0x3F), day = dec(3, 0x3F), month = dec(5, 0x1F), year = 2000 + dec(6, 0xFF);
    if (second > 59 || minute > 59 || hour > 23 || day < 1 || day > 31 || month < 1 || month > 12) return -1;
    const int y = month < 3 ? year - 1 : year, m = (month + 9) % 12;
    const int64_t days = 365LL * y + y / 4 - y / 100 + y / 400 + (153 * m + 2) / 5 + day - 1 - 719468;
    return days * 86400 + hour * 3600 + minute * 60 + second;
}

void Sensors::FromSeconds(int64_t utc, uint8_t bcd[7]) {
    const int64_t days = utc / 86400, z = days + 719468, era = z / 146097;
    const int rest = static_cast<int>(utc % 86400), doe = static_cast<int>(z % 146097);
    const int yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, doy = doe - (365 * yoe + yoe / 4 - yoe / 100), m = (5 * doy + 2) / 153;
    const int month = m < 10 ? m + 3 : m - 9, year = static_cast<int>(era * 400) + yoe + (month < 3);
    const int v[7] = {rest % 60, rest / 60 % 60, rest / 3600, doy - (153 * m + 2) / 5 + 1, static_cast<int>((days + 4) % 7), month, year - 2000};
    for (int i = 0; i < 7; i++) bcd[i] = static_cast<uint8_t>(v[i] / 10 << 4 | v[i] % 10);
}

int Sensors::Percent(int gauge, int millivolts) {
    // 锂电池放电时电压和剩余电量的大致关系
    static constexpr int kCurve[][2] = {{3300, 0}, {3600, 8}, {3680, 20}, {3740, 35}, {3800, 50}, {3900, 65}, {4000, 80}, {4150, 100}};
    int guess = millivolts >= 4150 ? 100 : 0;
    for (size_t i = 1; i < sizeof(kCurve) / sizeof(kCurve[0]); i++) {
        const auto &a = kCurve[i - 1], &b = kCurve[i];
        if (millivolts >= a[0] && millivolts < b[0]) guess = a[1] + (b[1] - a[1]) * (millivolts - a[0]) / (b[0] - a[0]);
    }
    return gauge < 0 || gauge > 100 || std::abs(gauge - guess) > 35 ? guess : gauge;      // 差太多，说明电量计还不认识这块电池
}
