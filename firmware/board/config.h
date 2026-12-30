// 微雪 ESP32-S3-Touch-LCD-1.85B 引脚。来源：docs/reference/hardware.md
#ifndef _BOARD_CONFIG_H_
#define _BOARD_CONFIG_H_

#include <driver/gpio.h>

#define AUDIO_INPUT_SAMPLE_RATE  24000
#define AUDIO_OUTPUT_SAMPLE_RATE 24000
#define AUDIO_INPUT_REFERENCE    true      // ES7210 第三路接喇叭回采，用来消除回声
// 麦克风和喇叭回采各放大多少 dB。音量最大时，回采的峰值要在 -3 到 -5 dB，麦克风不能爆音，玩具才分得清哪些是它自己的声音。
// 回采 24 dB 是在板子上量的：音量 100 时峰值 -5.5 dB，再加一档就会超过 -3 dB
#define AUDIO_MIC_GAIN       24.0f
#define AUDIO_REFERENCE_GAIN 24.0f

#define AUDIO_I2S_GPIO_MCLK GPIO_NUM_2
#define AUDIO_I2S_GPIO_WS   GPIO_NUM_38
#define AUDIO_I2S_GPIO_BCLK GPIO_NUM_48
#define AUDIO_I2S_GPIO_DIN  GPIO_NUM_39
#define AUDIO_I2S_GPIO_DOUT GPIO_NUM_47
// 改成 1 就怎么也不出声：功放不通电、只输出静音数据，但播放节奏和嘴型照常。平时在家长设置里把声音调到 0 也一样
#define GUOGUO_QUIET 0
#if GUOGUO_QUIET
#define AUDIO_CODEC_PA_PIN  GPIO_NUM_NC      // 板上有下拉电阻，不接就是关
#else
#define AUDIO_CODEC_PA_PIN  GPIO_NUM_9
#endif
#define AUDIO_CODEC_ES8311_ADDR ES8311_CODEC_DEFAULT_ADDR      // 8-bit 写法 0x30
#define AUDIO_CODEC_ES7210_ADDR ES7210_CODEC_DEFAULT_ADDR      // 8-bit 写法 0x80

#define I2C_SDA_PIN GPIO_NUM_11
#define I2C_SCL_PIN GPIO_NUM_10

#define LCD_PCLK_PIN GPIO_NUM_40
#define LCD_CS_PIN   GPIO_NUM_21
#define LCD_D0_PIN   GPIO_NUM_46
#define LCD_D1_PIN   GPIO_NUM_45
#define LCD_D2_PIN   GPIO_NUM_42
#define LCD_D3_PIN   GPIO_NUM_41
#define LCD_RST_PIN  GPIO_NUM_3
#define LCD_BL_PIN   GPIO_NUM_5
#define DISPLAY_WIDTH  360
#define DISPLAY_HEIGHT 360

#define TOUCH_RST_PIN GPIO_NUM_1
#define TOUCH_INT_PIN GPIO_NUM_4

#define MOTION_INT_PIN GPIO_NUM_8      // 六轴的 INT1。hardware.md 里没写，看原理图的 R51

#define SD_CLK_PIN GPIO_NUM_15
#define SD_CMD_PIN GPIO_NUM_14
#define SD_D0_PIN  GPIO_NUM_16
#define SD_D1_PIN  GPIO_NUM_17
#define SD_D2_PIN  GPIO_NUM_12
#define SD_D3_PIN  GPIO_NUM_13

#define BOOT_BUTTON_GPIO GPIO_NUM_0

#endif  // _BOARD_CONFIG_H_
