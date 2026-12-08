/*
 * exam_base.c — 微算機上機考共用骨架
 * PIC18F4520 / XC8 v2.50 / 內部振盪器 4 MHz / 搭配 lib.h
 *
 * 用法：每一題都複製一份這個檔案，只改最下面「題目程式碼」區塊的
 *       onTick / onButton / onLine / onAdc 四個函式。
 *
 * 接線（預設，可在「接線設定」改）：
 *   RD0~RD3 : LED0~LED3（LED0 = LSB）
 *   RB0     : 按鈕接 GND（用內部上拉，按下 = 0）
 *   RA0/AN0 : 可變電阻中間腳
 *   RC2/CCP1: 伺服馬達訊號線
 *   RC6/RC7 : UART TX/RX（PuTTY 9600 baud）
 */

#include <xc.h>
#include <stdint.h>     // 一定要放在 lib.h 前面（lib.h 會 #define uint16_t）
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define _XTAL_FREQ 4000000   // 不要調高：超過 4 MHz，Timer2 產生的 PWM 週期會比伺服馬達脈寬還短
#include "lib.h"

#pragma config OSC = INTIO67  // 內部振盪器，RA6/RA7 當 I/O
#pragma config WDT = OFF
#pragma config PWRT = OFF
#pragma config BOREN = ON
#pragma config PBADEN = OFF   // RB0~RB4 開機為數位腳
#pragma config LVP = OFF
#pragma config CPD = OFF

/* ======================= 接線設定（依題目修改） ======================= */
#define LED0 PIN_RD0
#define LED1 PIN_RD1
#define LED2 PIN_RD2
#define LED3 PIN_RD3

#define USE_ADC 1             // 1：RA0 當類比輸入 AN0；0：所有腳都是數位（例如 LED 要接 RA0 時）

#define BTN_PIN PORTBbits.RB0
#define BTN_PRESSED_LEVEL 0   // 接 GND + 上拉：按下 = 0；若改用下拉電阻接 VDD，改成 1

/* ======================= 伺服馬達校正（實測後修改） ===================== */
#define SERVO_MIN_US 450      // -90° 對應的脈寬 (µs)
#define SERVO_MAX_US 2450     // +90° 對應的脈寬 (µs)

/* ======================= 計時設定 ======================= */
#define TICK_MS 10            // onTick() 每 10 ms 被呼叫一次
#define DEBOUNCE_TICKS 3      // 按鈕狀態要穩定 3 個 tick (30 ms) 才算數
#define TMR1_RELOAD (65536UL - (_XTAL_FREQ / 4 / 1000UL) * TICK_MS)  // Timer1 預除 1:1

/* ======================= 共用變數 ======================= */
volatile bool btnFlag = false;    // 按鈕「放開」一次 → 設為 true，主迴圈處理
volatile bool lineReady = false;  // UART 收到一整行 → 設為 true
char lineBuf[32];                 // 收到的那一行（不含 Enter）

void onTick(void);
void onButton(void);
void onLine(char *s);
void onAdc(uint16_t v);
void onInit(void);

/* ======================= 工具函式 ======================= */

/* 4 顆 LED 顯示 v 的低 4 bit（LED0 = bit0） */
void ledOut(uint8_t v) {
    digitalWrite(LED0, (v >> 0) & 1);
    digitalWrite(LED1, (v >> 1) & 1);
    digitalWrite(LED2, (v >> 2) & 1);
    digitalWrite(LED3, (v >> 3) & 1);
}

/* 伺服馬達轉到 deg 度（-90 ~ +90），整數運算，可在中斷裡呼叫 */
void servoDeg(int deg) {
    if (deg < -90) deg = -90;
    if (deg > 90) deg = 90;
    uint32_t us = SERVO_MIN_US + (uint32_t)(deg + 90) * (SERVO_MAX_US - SERVO_MIN_US) / 180;
    // PWM 高電位時間 = value × Tosc × Timer2 預除(16)  →  value = us × (Fosc/1e6) / 16
    uint16_t value = (uint16_t)(us * (_XTAL_FREQ / 1000000UL) / 16);
    CCP1CONbits.DC1B = value & 0b11;   // 低 2 bit = CCP1CON<5:4>
    CCPR1L = (uint8_t)(value >> 2);    // 高 8 bit
}

/* 讀一次 ADC（AN0），回傳 0~1023 */
uint16_t readADC(void) {
    startADConverter();
    while (ADCON0bits.GO);
    return getADConverter();
}

/* 線性映射：把 x 從 [inMin, inMax] 換算到 [outMin, outMax] */
long mapRange(long x, long inMin, long inMax, long outMin, long outMax) {
    return (x - inMin) * (outMax - outMin) / (inMax - inMin) + outMin;
}

/* ======================= 中斷 ======================= */

/* 按鈕防彈跳：每個 tick 取樣一次，狀態穩定才更新；「放開」時觸發 */
static void buttonScan(void) {
    static bool stablePressed = false;
    static uint8_t cnt = 0;
    bool raw = (BTN_PIN == BTN_PRESSED_LEVEL);
    if (raw == stablePressed) {
        cnt = 0;
    } else if (++cnt >= DEBOUNCE_TICKS) {
        cnt = 0;
        stablePressed = raw;
        if (!stablePressed) btnFlag = true;   // 剛放開
    }
}

void __interrupt(high_priority) H_ISR(void) {
    if (PIE1bits.TMR1IE && PIR1bits.TMR1IF) {
        TMR1H = (uint8_t)(TMR1_RELOAD >> 8);   // RD16 模式：先寫高位元組
        TMR1L = (uint8_t)(TMR1_RELOAD & 0xFF);
        PIR1bits.TMR1IF = 0;
        buttonScan();
        onTick();
    }
}

/* lib.h 收到一整行時呼叫（在低優先中斷裡），只複製，不做事 */
void uartLine(char *line, byte len) {
    if (lineReady) return;                   // 上一行還沒處理完就丟掉
    uint8_t i = 0;
    while (line[i] && i < sizeof(lineBuf) - 1) { lineBuf[i] = line[i]; i++; }
    lineBuf[i] = '\0';
    lineReady = true;
}

void __interrupt(low_priority) L_ISR(void) {
    processSerialReceive();                  // lib.h：收字元、回顯、遇到 Enter 呼叫 uartLine
}

/* ======================= 初始化 + 主迴圈 ======================= */
void main(void) {
    setIntrnalClock();

#if USE_ADC
    setANPinADConfig(0b1110);                // 只有 AN0 是類比，其餘數位
#else
    setANPinADConfig(0b1111);                // 全部數位
#endif

    /* LED */
    pinMode(LED0, PIN_OUTPUT);
    pinMode(LED1, PIN_OUTPUT);
    pinMode(LED2, PIN_OUTPUT);
    pinMode(LED3, PIN_OUTPUT);
    ledOut(0);

    /* 按鈕 RB0 */
    pinMode(PIN_RB0, PIN_INPUT);
    setPortBPullup(PORTB_PULLUP_ENABLE);

    /* 伺服馬達：Timer2 預除 16、PR2 = 255 → PWM 週期 4.096 ms（4 MHz 下的最大值） */
    pinMode(PIN_RC2, PIN_OUTPUT);
    PR2 = 255;
    enableTimer2(TIMER2_PRESCALE_16, 0b0000);
    setCCP1Mode(ECCP_MODE_PWM_HH);
    servoDeg(0);

#if USE_ADC
    pinMode(PIN_RA0, PIN_INPUT);
    setANPinVoltageReferenceConfig(0, 0);    // 參考電壓 VSS ~ VDD
    setANPinAnalogChannelSelect(0);          // AN0
    enableADConverter();
#endif

    /* UART 9600，接收用低優先中斷 */
    serialBegin(9600, 0);
    serialOnReadLine = uartLine;

    /* Timer1：10 ms tick，高優先中斷 */
    enableTimer1(TIMER1_PRESCALE_1);
    TMR1H = (uint8_t)(TMR1_RELOAD >> 8);
    TMR1L = (uint8_t)(TMR1_RELOAD & 0xFF);
    enableInterrupt_Timer1Overflow(1);

    onInit();                                // 題目自己的初始狀態

    /* 中斷總開關（最後才開） */
    enableInterruptPriorityMode(1);
    enablePeripheralInterrupt(1);            // 低優先
    enableGlobalInterrupt(1);                // 高優先

    printf("\r\nReady\r\n");

    while (1) {
        if (btnFlag) { btnFlag = false; onButton(); }
        if (lineReady) { onLine(lineBuf); lineReady = false; }
#if USE_ADC
        onAdc(readADC());
#endif
    }
}

/* =====================================================================
 *                      題目程式碼（每題只改這裡）
 * 規則：
 *   onInit()   開機執行一次（中斷開啟前），設定初始狀態
 *   onTick()   每 10 ms 在中斷裡執行 → 只做短動作，不要 printf、不要 __delay_ms
 *   onButton() 按鈕放開一次執行一次（主迴圈）
 *   onLine()   UART 收到一行（按 Enter）執行一次（主迴圈）
 *   onAdc()    主迴圈每圈都會帶最新 ADC 值進來
 *   需要計時就在 onTick 裡數 tick（50 次 = 0.5 s），不要用 delay
 * ===================================================================== */

/* ---- 2023 Q1b：可變電阻分三段控制 LED0 閃爍速度，每閃一次在 PuTTY 印出狀態和累計次數 ----
 * 接線：可變電阻中間腳 RA0，LED0 接 RD0，UART 接 PuTTY（9600）
 * 可變電阻由左到右：State_1 = 1 秒、State_2 = 0.5 秒、State_3 = 0.25 秒
 * 輸出範例：
 *   State_1 count = 1
 *   State_1 count = 2
 *   State_2 count = 3     ← 換狀態後 count 繼續累加，不歸零
 */

volatile uint8_t state = 0;                    // 目前在第幾段：0 = State_1, 1 = State_2, 2 = State_3
volatile uint16_t cnt = 0;                     // 累計閃爍次數（會一直加，用 uint16_t 才不會超過 255 繞回 0）
volatile bool print = false;                   // 旗標：onTick 設成 true，onAdc 看到後印出（onTick 不能 printf）
const uint8_t periodTicks[3] = {100, 50, 25};  // 各段要數幾個 tick：100×10ms = 1s, 0.5s, 0.25s
uint8_t tick = 0;                              // 計數器：每 10 ms 加 1

/* 開機執行一次：LED0 先暗 */
void onInit(void) {
    digitalWrite(LED0, 0);
}

/* 每 10 ms 執行一次（在中斷裡）：時間到就切換 LED0，並通知主迴圈要印 */
void onTick(void) {
    if (++tick >= periodTicks[state]) {        // 數到了 → 時間到
        tick = 0;                              // 歸零，重新數
        digitalWrite(LED0, !pinState(LED0));   // LED0 亮滅切換
        print = true;                          // 只設旗標，不在這裡印
    }
}

/* 這題沒用到按鈕 */
void onButton(void) {}

/* 這題沒用到 UART 輸入 */
void onLine(char *s) {}

/* 主迴圈每圈呼叫：用 ADC 值決定在第幾段；有旗標就印出 */
void onAdc(uint16_t v) {
    uint8_t z = v / 342;                       // 1024 / 3 ≈ 342 → 0, 1, 2
    if (z > 2) z = 2;                          // 保險：避免超出陣列範圍
    state = z;

    if (print) {                               // onTick 通知要印了
        print = false;                         // 先清旗標，避免重複印
        cnt++;                                 // 累計次數 +1
        printf("State_%u count = %u\r\n", state + 1, cnt);
    }
}