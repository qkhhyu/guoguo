// 果果的板级代码：微雪 ESP32-S3-Touch-LCD-1.85B。
// 屏幕和音频初始化参考 78/xiaozhi-esp32 的同名板型（MIT 许可），触摸和 SD 卡参考微雪出厂工程（Apache-2.0）。
#include "application.h"
#include "button.h"
#include "config.h"
#include "guoguo_codec.h"
#include "guoguo_display.h"
#include "mcp_server.h"
#include "power_save_timer.h"
#include "sensors.h"
#include "st77916_init.h"
#include "wifi_board.h"

#include <driver/i2c_master.h>
#include <driver/spi_master.h>
#include <esp_check.h>
#include <esp_lcd_touch_cst816s.h>
#include <esp_log.h>
#include <esp_timer.h>
#include <wifi_manager.h>

#include <algorithm>
#include <memory>
#include <utility>

#define TAG "GuoguoBoard"

class GuoguoBoard : public WifiBoard {
public:
    GuoguoBoard() : boot_button_(BOOT_BUTTON_GPIO) {
        InitializeI2c();
        sensors_ = std::make_unique<Sensors>(i2c_bus_);
        esp_lcd_panel_io_handle_t io = nullptr;
        esp_lcd_panel_handle_t panel = InitializeLcd(&io);
        display_ = new GuoguoDisplay(io, panel, InitializeTouch(), *sensors_);

        power_save_timer_ = new PowerSaveTimer(-1, 90, -1);      // 90 秒没人理就调暗屏幕
        power_save_timer_->OnEnterSleepMode([this] { GetBacklight()->SetBrightness(std::min<uint8_t>(12, GetBacklight()->brightness())); });
        power_save_timer_->OnExitSleepMode([this] { GetBacklight()->RestoreBrightness(); });
        power_save_timer_->SetEnabled(true);
        display_->on_touch = [this] { power_save_timer_->WakeUp(); };
        display_->on_wifi_setup = [this] { SetupWifi(); };

        InitializeButton();
        InitializeTools();
        GetBacklight()->RestoreBrightness();
    }

    AudioCodec* GetAudioCodec() override {
        static GuoguoCodec codec(i2c_bus_, AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE, AUDIO_I2S_GPIO_MCLK, AUDIO_I2S_GPIO_BCLK,
                                 AUDIO_I2S_GPIO_WS, AUDIO_I2S_GPIO_DOUT, AUDIO_I2S_GPIO_DIN, GPIO_NUM_NC /* 功放由 guoguo_codec.h 管 */, AUDIO_CODEC_ES8311_ADDR,
                                 AUDIO_CODEC_ES7210_ADDR, AUDIO_INPUT_REFERENCE, AUDIO_MIC_GAIN, 2, AUDIO_REFERENCE_GAIN,      // 2 是第三路
                                 3.3f);      // 和音频芯片的电压填成一样，音量就不会被另外加减，换算只在 guoguo_codec.h 里做
        return &codec;
    }
    Display* GetDisplay() override { return display_; }
    Backlight* GetBacklight() override {
        static PwmBacklight backlight(LCD_BL_PIN, false);
        return &backlight;
    }
    // 小智连不上存过的 Wi-Fi 时，一分钟后会变成热点并停在那里，路由器好了也不再连。
    // 玩具在家长设置里有自己的换 Wi-Fi 入口，所以存过就一直在后台找，不自动变热点
    void StartNetwork() override {
        WifiBoard::StartNetwork();
        esp_timer_stop(connect_timer_);
    }
    void SetNetworkEventCallback(NetworkEventCallback callback) override {
        WifiBoard::SetNetworkEventCallback([this, callback = std::move(callback)](NetworkEvent event, const std::string& data) {
            if (event == NetworkEvent::WifiConfigModeExit) esp_timer_stop(connect_timer_);
            if (callback) callback(event, data);
        });
    }
    void SetPowerSaveLevel(PowerSaveLevel level) override {
        if (level != PowerSaveLevel::LOW_POWER) power_save_timer_->WakeUp();
        WifiBoard::SetPowerSaveLevel(level);
    }
    // 小智会把它告诉大模型，孩子问“你还有电吗”就能回答
    bool GetBatteryLevel(int& level, bool& charging, bool& discharging) override {
        if (sensors_->battery() < 0) return false;
        level = sensors_->battery();
        charging = sensors_->charging();
        discharging = !charging;
        return true;
    }

private:
    std::unique_ptr<Sensors> sensors_;
    i2c_master_bus_handle_t i2c_bus_ = nullptr;
    Button boot_button_;
    GuoguoDisplay* display_ = nullptr;
    PowerSaveTimer* power_save_timer_ = nullptr;

    void InitializeI2c() {
        i2c_master_bus_config_t cfg = {};
        cfg.i2c_port = I2C_NUM_0;
        cfg.sda_io_num = I2C_SDA_PIN;
        cfg.scl_io_num = I2C_SCL_PIN;
        cfg.clk_source = I2C_CLK_SRC_DEFAULT;
        cfg.glitch_ignore_cnt = 7;
        cfg.flags.enable_internal_pullup = 1;
        ESP_ERROR_CHECK(i2c_new_master_bus(&cfg, &i2c_bus_));
    }

    static esp_lcd_panel_io_handle_t OpenLcdIo(int hz) {
        esp_lcd_panel_io_spi_config_t cfg = {};
        cfg.cs_gpio_num = LCD_CS_PIN;
        cfg.dc_gpio_num = GPIO_NUM_NC;
        cfg.pclk_hz = static_cast<unsigned>(hz);
        cfg.trans_queue_depth = 10;
        cfg.lcd_cmd_bits = 32;
        cfg.lcd_param_bits = 8;
        cfg.flags.quad_mode = 1;
        esp_lcd_panel_io_handle_t io = nullptr;
        ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(static_cast<esp_lcd_spi_bus_handle_t>(SPI2_HOST), &cfg, &io));
        return io;
    }

    esp_lcd_panel_handle_t InitializeLcd(esp_lcd_panel_io_handle_t* out_io) {
        gpio_config_t rst = {};
        rst.pin_bit_mask = 1ULL << LCD_RST_PIN;
        rst.mode = GPIO_MODE_OUTPUT;
        ESP_ERROR_CHECK(gpio_config(&rst));
        gpio_set_level(LCD_RST_PIN, 0);
        vTaskDelay(pdMS_TO_TICKS(10));
        gpio_set_level(LCD_RST_PIN, 1);
        vTaskDelay(pdMS_TO_TICKS(10));

        spi_bus_config_t bus = {};
        bus.data0_io_num = LCD_D0_PIN;
        bus.data1_io_num = LCD_D1_PIN;
        bus.data2_io_num = LCD_D2_PIN;
        bus.data3_io_num = LCD_D3_PIN;
        bus.sclk_io_num = LCD_PCLK_PIN;
        bus.max_transfer_sz = DISPLAY_WIDTH * 80 * 2;
        ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));

        // 先用低速读出屏幕编号，再换成高速
        esp_lcd_panel_io_handle_t io = OpenLcdIo(3 * 1000 * 1000);
        uint8_t id[4] = {};
        const esp_err_t err = esp_lcd_panel_io_rx_param(io, (0x0B << 24) | (0x04 << 8), id, sizeof(id));
        ESP_ERROR_CHECK(esp_lcd_panel_io_del(io));
        ESP_LOGI(TAG, "LCD id %02x %02x %02x %02x (%s)", id[0], id[1], id[2], id[3], esp_err_to_name(err));
        io = OpenLcdIo(80 * 1000 * 1000);

        st77916_vendor_config_t vendor = {};
        vendor.flags.use_qspi_interface = 1;
        if (id[1] == 0x02 && id[2] == 0x7F) {
            vendor.init_cmds = kPanelInitV2;
            vendor.init_cmds_size = sizeof(kPanelInitV2) / sizeof(kPanelInitV2[0]);
        } else {
            if (id[1] != 0x7F) ESP_LOGW(TAG, "Unknown LCD id, using the first init table");
            vendor.init_cmds = kPanelInitV1;
            vendor.init_cmds_size = sizeof(kPanelInitV1) / sizeof(kPanelInitV1[0]);
        }
        esp_lcd_panel_dev_config_t cfg = {};
        cfg.reset_gpio_num = LCD_RST_PIN;
        cfg.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
        cfg.bits_per_pixel = 16;
        cfg.vendor_config = &vendor;
        esp_lcd_panel_handle_t panel = nullptr;
        ESP_ERROR_CHECK(esp_lcd_new_panel_st77916(io, &cfg, &panel));
        ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
        ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
        ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel, true));
        *out_io = io;
        return panel;
    }

    // 触摸坏了也要能开机，至少还能对话
    esp_lcd_touch_handle_t InitializeTouch() {
        esp_lcd_panel_io_i2c_config_t io_cfg = {};      // 组件自带的宏只能在 C 里用，这里逐项写
        io_cfg.dev_addr = ESP_LCD_TOUCH_IO_I2C_CST816S_ADDRESS;
        io_cfg.control_phase_bytes = 1;
        io_cfg.lcd_cmd_bits = 8;
        io_cfg.flags.disable_control_phase = 1;
        io_cfg.scl_speed_hz = 400 * 1000;
        esp_lcd_panel_io_handle_t io = nullptr;
        esp_lcd_touch_handle_t touch = nullptr;
        esp_lcd_touch_config_t cfg = {};
        cfg.x_max = DISPLAY_WIDTH;
        cfg.y_max = DISPLAY_HEIGHT;
        cfg.rst_gpio_num = TOUCH_RST_PIN;
        cfg.int_gpio_num = TOUCH_INT_PIN;
        if (esp_lcd_new_panel_io_i2c(i2c_bus_, &io_cfg, &io) != ESP_OK || esp_lcd_touch_new_i2c_cst816s(io, &cfg, &touch) != ESP_OK) {
            ESP_LOGE(TAG, "Touch controller not found");
            return nullptr;
        }
        return touch;
    }

    void InitializeButton() {
        boot_button_.OnClick([this] {
            // 刚开机时按一下：重新配网。平时按一下：回桌面
            if (Application::GetInstance().GetDeviceState() == kDeviceStateStarting && esp_timer_get_time() < 60 * 1000000) SetupWifi();
            else display_->GoHome();
        });
    }

    // 打开玩具的热点来换 Wi-Fi。小智正在连网或激活时不肯进配网，这时自己停下连接再进
    void SetupWifi() {
        display_->ExpectHotspot();
        Application::GetInstance().Schedule([this] {
            auto& wifi = WifiManager::GetInstance();
            if (wifi.IsConfigMode()) return;
            const DeviceState state = Application::GetInstance().GetDeviceState();
            if (state != kDeviceStateWifiConfiguring && state != kDeviceStateActivating) {
                EnterWifiConfigMode();
                return;
            }
            wifi.StopStation();
            StartWifiConfigMode();
        });
    }

    // 孩子用嘴巴打开应用：大模型听懂后调用这些工具
    void InitializeTools() {
        auto& mcp = McpServer::GetInstance();
        mcp.AddTool("self.toy.open_app",
                    "打开玩具里的应用。孩子说想听故事、拔萝卜、玩游戏、看照片、看动画片或者回家时调用。"
                    "app 只能是 story（故事）、garden（拔萝卜）、game（戳泡泡游戏）、album（照片）、show（动画）、home（主页）。"
                    "调用后只说一句简短的话，比如\"好呀，我们去听故事\"，应用会在你说完后打开。",
                    PropertyList({Property("app", kPropertyTypeString)}), [this](const PropertyList& p) -> ReturnValue {
                        const auto app = p["app"].value<std::string>();
                        for (const char* known : {"story", "garden", "game", "album", "show", "home"}) {
                            if (app != known) continue;
                            display_->OpenAfterTalking(app);
                            return true;
                        }
                        return std::string("没有这个应用");
                    });
        mcp.AddTool("self.toy.change_friend",
                    "更换屏幕上的小伙伴形象。孩子说想要草莓、小猫或兔子时调用。friend 只能是 strawberry（小草莓）、cat（小蓝猫）或 bunny（小兔子）。",
                    PropertyList({Property("friend", kPropertyTypeString)}),
                    [this](const PropertyList& p) -> ReturnValue { return display_->SetFriend(p["friend"].value<std::string>()); });
    }
};

DECLARE_BOARD(GuoguoBoard);
