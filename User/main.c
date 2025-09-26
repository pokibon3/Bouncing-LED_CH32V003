// Boucing LED for CH32V00x by K.Ohe
// Based on https://github.com/KenKenMkIISR/Bouncing-LED by KenKenMkIISR
// For SWIO programming
#include "debug.h"
#include <string.h>  // 追加
// Include the Green Dragon Bitbanging driver
#include "GD_WS2812_DRIVER.h"

#define LED_NUM   144   // LEDの総数
// #define REVERSE // 有効にすると逆向きに落下

#define BLOCK     8     // LEDブロックの長さ
#define BRIGHT    60    // 明るさ
#define GRAVITY   20    // 重力加速度

// 最下点での跳ね返り係数＝R1/R2
#define R1        3     // 跳ね返り係数1
#define R2        5     // 跳ね返り係数2
#define REFMINV  -80    // 跳ね返り最小速度

// LED色配列: 0（消灯）, 1（赤）～8（緑）～16（青）～24（赤）
uint8_t LEDs[LED_NUM];

static void set_block(uint16_t y, uint8_t c)
{
    // LEDブロック表示
    // y: 表示するLEDブロックの先頭位置
    // c: 表示色 0（消灯）, 1（赤）～8（緑）～16（青）～24（赤）
    for (uint8_t i = 0; i < BLOCK; i++) {
        LEDs[y] = c;
        if (y == 0) break;
        y--;
    }
}

static void LEDshow(void)
{
    // NeoPixelにLEDs配列を出力
    uint8_t c;
    for (uint8_t i = 0; i < LED_NUM; i++) {
#ifdef REVERSE
        c = LEDs[LED_NUM - 1 - i];
#else
        c = LEDs[i];
#endif
        if (c == 0) {
            LED_SendColour(0, 0, 0);
        } else if (c <= 8) {
            LED_SendColour(((uint16_t)c * BRIGHT) >> 3, ((uint16_t)(8 - c) * BRIGHT) >> 3, 0);
        } else if (c <= 16) {
            LED_SendColour(((uint16_t)(16 - c) * BRIGHT) >> 3, 0, ((uint16_t)(c - 8) * BRIGHT) >> 3);
        } else if (c <= 24) {
            LED_SendColour(0, ((uint16_t)(c - 16) * BRIGHT) >> 3, ((uint16_t)(24 - c) * BRIGHT) >> 3);
        } else {
            LED_SendColour(0, 0, 0);
        }
    }
}

// 落下中のLEDブロックの色
static uint8_t col = 1;

int main(void)
{
    // Initialise delay
    Delay_Init();
    // configures GPIOC pin 4 as Output Push/Pull for data out
    GPIO_INITZ();
    Delay_Ms(5);
    memset(LEDs, 0, sizeof(LEDs));
    while (1) {
        int32_t y;                         // LEDブロック先頭位置（0が一番上）
        int32_t v;                         // 落下速度
        int32_t h = (int32_t)LED_NUM << 8; // 最下点位置 (固定小数点 8bit)

        // 跳ねるLEDのループ
        do {
            // LEDブロック初期位置、初期速度設定
            y = 0;
            v = 0;

            do {
                set_block((uint16_t)(y >> 8), col); // LEDブロック表示
                LEDshow();
                Delay_Ms(10);
                set_block((uint16_t)(y >> 8), 0);   // LEDブロック消去

                v = v + GRAVITY; // 落下速度更新
                y = y + v;       // 先頭位置更新

                if (y >= h) {    // 最下点に衝突
                    y = h - 256;                 // 衝突位置に戻す
                    v = -v * R1 / R2;            // 跳ね返り
                    if (v > REFMINV) {           // 跳ね返り速度が一定値より小さければ停止
                        set_block((uint16_t)(h >> 8) - 1, col); // 最下点の上にLEDブロックを固定表示
                        h = h - (int32_t)(BLOCK * 256);         // 最下点を1ブロック分上げる
                        col = (col + 18) % 24 + 1;              // 次の色に変更
                    }
                }
            } while (y < h); // 先頭が最下点より上にある間繰り返す

        } while (h >= 256); // 最下点が1未満になるまで繰り返す

        LEDshow();
        Delay_Ms(500);

        // 接続されたLED全体の落下
        y = 0; // 接続されて落下するLEDの最後尾の位置
        v = 0; // 全体の落下速度

        do {
            y = y + v;                 // 最後尾位置更新
            v = v + GRAVITY / 2;       // 落下速度更新（摩擦を考慮）

            for (int16_t i = (int16_t)LED_NUM - 1; i >= (int16_t)(y >> 8); i--) {
                // LED番号 i の位置に次に落ちて来るLEDの現在位置
                int32_t y1 = ((int32_t)i << 8) + (y & 0xFF) - v;

                if (y1 >= y) {
                    // y1 の位置のLEDの色を LED番号 i にコピー
                    LEDs[i] = LEDs[(uint8_t)(y1 >> 8)];
                } else {
                    // 最後尾より上はLED消灯
                    LEDs[i] = 0;
                }
            }

            LEDshow();
            Delay_Ms(10);
        } while (y < ((int32_t)LED_NUM << 8)); // 最後尾がLED総数を超えるまで

        Delay_Ms(500);
    } // end of while
} // end of main
