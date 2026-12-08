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
#define SERVO_MIN_US 500      // -90° 對應的脈寬 (µs)
#define SERVO_MAX_US 2500     // +90° 對應的脈寬 (µs)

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

/* ---- 在這裡寫題目程式碼 ---- */
volatile uint8_t mode = 0;
volatile uint8_t wait = 0;
volatile int angle = -90;
volatile uint8_t dir = 0;
volatile uint8_t tick = 0;

void onInit(void) {}

void onTick(void) {
    if(mode == 0){
        if(wait>0){
            wait--;
        }
        else if(dir == 0){
            angle++;
            if(angle>=90){
                angle = -90;
                wait = 30; // wait for 0.3s
            }
        }
        else if (dir == 1){
            angle = -90;
            dir = 0;
            wait = 30; // wait for 0.3s
        }
        servoDeg(angle);
    }
    else if(mode == 1){
        if(dir == 0){
            angle++;
            if(angle>=90){
                dir = 1;
            }
        }
        else if(dir == 1){
            if (++tick >= 3) {
                tick = 0;
                angle--;
                if(angle<=-90){
                    dir = 0;
                }
            }
        }
        servoDeg(angle);
    }
}

void onButton(void) {}

void onLine(char *s) {
    if(strcmp(s, "mode1")==0){
        mode = 0;
    }
    else if(strcmp(s, "mode2")==0){
        mode = 1;
    }
}

void onAdc(uint16_t v) {}