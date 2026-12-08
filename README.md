# 微算機上機考工具包 使用指南

## 1. 資料夾結構

```
exam_base.X/              ← MPLAB 專案資料夾
├── lib.h                 學長姐的函式庫（不要改）
├── exam_base.c           空白骨架：每題都從這裡開始
├── 使用指南.md            本檔案
└── examples/
    ├── lib.h             同一份 lib.h 的複本（讓這個資料夾裡的檔案也能編譯）
    ├── selftest.c        硬體自我測試（考試開場先燒這個）
    ├── exam_2024_1a.c / my_xxxx_xx.c   考古題答案（見第 8 節索引）
    └── ...
```

---

## 2. 考試時的流程（每一題都一樣）

1. 讀題，判斷要用哪些東西：LED、按鈕、可變電阻 (ADC)、馬達、UART
2. 用檔案總管複製一份 `exam_base.c`，改名（例如 `q1a.c`），放在 `examples/`
3. MPLAB：Source Files 對舊檔案按右鍵 → **Remove From Project**；
   對 Source Files 按右鍵 → **Add Existing Item...** → 選新檔案
4. 視需要修改檔案上方的「接線設定」
5. **只改檔案最下面的「題目程式碼」區塊**
6. **Clean and Build** → **Make and Program Device** → 實際測試
7. 卡住就打開 `examples/` 裡相似題型的參考答案

> Source Files 裡永遠只放一個 .c 檔，不然會出現重複定義的錯誤。

---

## 3. 骨架上方：接線設定

| 設定 | 預設 | 什麼時候要改 |
|---|---|---|
| `LED0`~`LED3` | `PIN_RD0`~`PIN_RD3` | 題目指定別的腳，例如 Lab 6 用 RA0~RA2 → 改成 `PIN_RA0`… |
| `USE_ADC` | `1` | 不用可變電阻，而且 LED 要接 RA0 時改成 `0` |
| `BTN_PRESSED_LEVEL` | `0` | 按鈕改用下拉電阻接 VDD 時改成 `1` |
| `SERVO_MIN_US` / `SERVO_MAX_US` | 450 / 2450 | 馬達轉不到 ±90° 或在端點抖動時 |

固定接線：按鈕 RB0、可變電阻 RA0、馬達訊號 RC2、UART RC6/RC7（PuTTY 9600）。

---

## 4. 骨架下方：五個要自己寫的函式

| 函式 | 什麼時候執行 | 用來做什麼 |
|---|---|---|
| `onInit()` | 開機一次 | 設定初始狀態（初始 LED、初始角度） |
| `onTick()` | **每 10 ms**（在中斷裡） | 所有跟時間有關的事：閃爍、跑馬燈、馬達慢慢轉 |
| `onButton()` | 按鈕**放開**一次 | 切換狀態、模式 |
| `onLine(char *s)` | UART 按 Enter 一次 | 解析 PuTTY 輸入的指令或數字 |
| `onAdc(uint16_t v)` | 主迴圈每一圈 | 根據可變電阻的值 `v`（0~1023）更新狀態 |

**用不到的函式也要留著，保持空的** `{}`，不然會出現 link error。

### 三條規則
1. `onTick()` 裡**不能** `printf`，**不能** `__delay_ms`（它在中斷裡，會卡住整個系統）
2. **全程不要用 `__delay_ms`**：計時一律在 `onTick()` 數 tick（1 tick = 10 ms）
3. 要在 `onTick()` 裡印東西：先設一個旗標，在 `onAdc()` 或 `onButton()` 這些主迴圈函式裡檢查旗標再印

---

## 5. 可以直接用的工具函式

| 函式 | 說明 | 範例 |
|---|---|---|
| `ledOut(v)` | 4 顆 LED 顯示 v 的二進位（LED0 = 最低位） | `ledOut(5);` → 0101 |
| `digitalWrite(LEDx, 0/1)` | 單顆 LED 亮滅 | `digitalWrite(LED2, 1);` |
| `pinState(LEDx)` | 讀目前輸出狀態 | `digitalWrite(LED0, !pinState(LED0));` 切換亮滅 |
| `servoDeg(deg)` | 馬達轉到 -90 ~ +90 度 | `servoDeg(-45);` |
| `readADC()` | 讀一次 ADC（主迴圈已自動呼叫，通常用 `onAdc` 的 `v` 就好） | |
| `mapRange(x, a, b, c, d)` | 把 x 從 [a, b] 線性換算到 [c, d] | `mapRange(v, 0, 1023, -90, 90)` |
| `printf(...)` | 印到 PuTTY，換行用 `\r\n` | `printf("count=%u\r\n", n);` |
| `atoi(s)` | 字串轉整數（最大 32767） | `int x = atoi(s);` |
| `atol(s)` | 字串轉**大**整數（最大約 21 億） | `long x = atol(s);` |
| `strcmp(a, b)` | 字串相等時回傳 0 | `if (strcmp(s, "mode1") == 0)` |

`printf` 格式：`%d` 用於 int，`%u` 用於 unsigned，`%ld` / `%lu` 用於 long。

---

## 6. 常用寫法

### 計時（每 N 秒做一件事）
```c
uint8_t tick = 0;
void onTick(void) {
    if (++tick >= 50) {      // 50 × 10 ms = 0.5 s
        tick = 0;
        // 每 0.5 秒做的事
    }
}
```
秒數換算：0.25 s = 25、0.5 s = 50、1 s = 100、2 s = 200（超過 255 要把 tick 改成 `uint16_t`）

### 多種速度用陣列
```c
const uint8_t periodTicks[3] = {25, 50, 100};
volatile uint8_t state = 0;
// onTick 裡：if (++tick >= periodTicks[state]) ...
```

### 按鈕切換狀態
```c
void onButton(void) {
    state = (state + 1) % 3;   // 0 → 1 → 2 → 0
    tick = 0;                  // 立刻用新的速度重新計時
}
```

### ADC 切成 N 段
```c
void onAdc(uint16_t v) {
    uint8_t z = v / 342;       // 3 段：1024 / 3 ≈ 342 → 0, 1, 2
    if (z > 2) z = 2;          // 保險
    state = z;
}
```
N 段就除以 `1024 / N`，最後再把超過 N-1 的值壓回 N-1。

### 狀態改變時才印（避免洗版）
```c
uint8_t lastState = 255;
// 主迴圈函式裡：
if (state != lastState) {
    lastState = state;
    printf("State_%u\r\n", state + 1);
}
```

### 在 onTick 觸發、在主迴圈印
```c
volatile bool needPrint = false;
void onTick(void) { ... needPrint = true; ... }
void onAdc(uint16_t v) {
    if (needPrint) { needPrint = false; printf("...\r\n"); }
}
```

---

## 7. 常見錯誤

| 症狀 | 原因 |
|---|---|
| `'lib.h' file not found` | .c 檔所在資料夾裡沒有 `lib.h` → 複製一份過去 |
| 重複定義 (multiple definition) | Source Files 裡放了兩個 .c 檔 |
| PuTTY 亂碼 | PuTTY 鮑率不是 9600 |
| PuTTY 每行往右歪 | 換行只寫了 `\n` → 改 `\r\n`，或勾選 PuTTY 的 Implicit CR in every LF |
| 按鈕一次跳兩格 | 沒有用骨架的按鈕處理，自己另外寫了中斷 |
| 計時不準、按鈕沒反應 | 用了 `__delay_ms` |
| 馬達不動 | 先檢查接線、5V 電源、共地，再用 LED 接 RC2 確認有 PWM |

---

## 8. 題型索引：要用什麼，就翻哪個檔案

| 想做的事 | 參考檔案 | 關鍵在哪 |
|---|---|---|
| 一顆 LED 閃爍、速度用陣列 | `my_2023_1a.c` | `periodTicks[]` + `onTick` |
| 幾顆 LED 輪流亮、按鈕切換速度 | `exam_2024_1a.c` | `pos`、`showPos()` |
| 按鈕切換 LED 亮滅 | `my_button_a.c` | `onButton` 一行 |
| 按鈕開始 / 停止閃爍，按下馬上反應 | `my_button_b.c` | `running` + 在 `onButton` 直接改 LED |
| 閃爍 + 印狀態和**累計**次數 | `my_2023_1b.c` | `print` 旗標，在 `onAdc` 印 |
| UART 輸入兩個數字、倒數、印 END | `my_2024_1b.c` | `s[0]-'0'`、`running`、`end` 旗標 |
| 馬達來回掃、按鈕切換範圍 | `my_2023_2a.c`、`my_2024_2a.c` | `angle`、`dir`、`>=` / `<=` |
| 按一下轉固定角度、碰邊界反彈 | `my_2024_2b.c` | `target` 剩幾步、先檢查邊界再走 |
| UART 輸入 `mode1`/`mode2`、往回變慢、跳回 | `my_2023_2b.c` | `strcmp`、`tick` 數到 3 才動、`wait` |
| ADC 連續換算成角度 | `my_2023_3a.c` | `mapRange` |
| ADC 切 N 段 → LED 花樣 | `my_2024_3a.c` | `pattern[]` 陣列 |
| ADC 段數 + UART 偏移量 + 改變才印 + 防交界雜訊 | `my_2024_3b.c` | `seg`/`buf`/`shown`、`show()`、`v + 15 < low` |
| ADC ÷ UART 輸入的數 | `my_2023_3b.c` | `show()`、改 x 時強制印 |
| UART 先輸入指令、再輸入數字（多階段輸入） | `my_2021_1ab.c` | `stage` 變數 |
| 按一下走一步 / 按一下開始每秒自動走 | `my_2021_1ab.c` | `stepAngle()`、`(long)k * 180 / n` |
| **題目規定「用中斷處理按鈕」**（INT0） | `my_2021_2a.c` | 上方 `H_ISR` 的 INT0 區塊 + `onInit` 開 INT0 |
| UART 原地改寫數字（`\b` 退格） | `my_2021_2b.c` | `printf("\b\b%02u", sec)` |
| 5 顆 LED（用到 RD4）、依角度亮幾顆 | `my_2021_3a.c` | `lightsFor()`、`led5()` |
| 開機不印東西、按鈕切模式、同一行持續印 | `my_2021_3b.c` | 拿掉 Ready、`firstPress`、`printf(" %d")` |

---

## 9. 更多常用寫法

### 馬達來回掃（每 10 ms 動 1 度）
```c
volatile int angle = -90;      // 角度有負數 → int
uint8_t dir = 0;               // 0 = 往上, 1 = 往下
void onTick(void) {
    if (angle >= 90)  dir = 1; // 先檢查邊界
    if (angle <= -90) dir = 0;
    if (dir == 0) angle++; else angle--;   // 再走一步
    servoDeg(angle);
}
```
- 要慢一點：加 `tick`，數到 N 才動 1 度
- 跳回某角度：**改 `angle`**，再 `servoDeg(angle)`；只呼叫 `servoDeg` 不改 `angle` 會讓馬達之後突然甩過去

### ADC 連續換算（每一度都要有）
```c
int deg = mapRange(v, 0, 1023, -90, 90);   // 範圍依題目改
servoDeg(deg);
```

### UART 讀數字
```c
int a = s[0] - '0';          // 一位數
int n = atoi(s);             // 多位數（≤ 32767）
long x = atol(s);            // 大數字（題目到 10 億這種）
if (n == 0) return;          // 空白 Enter 會得到 0，有除法時一定要擋
```
兩個數字中間有空格：第二個用 `atoi(s + 2)`（或 `s[2] - '0'`）

### UART 比對指令
```c
if (strcmp(s, "mode1") == 0) { ... }
```

### 偏移量（輸入 X，結果往後挪 X 格）
```c
buf = (buf + atol(s) % 7) % 7;     // 累加，馬上取餘數，永遠 0~6
uint8_t now = (seg + buf) % 7;     // 要顯示的 = 電阻段數 + 偏移量
```

### 防交界雜訊（只有「一變就印」或「狀態跳很大」才需要）
```c
if (z != seg) {
    uint16_t low = seg * 146, high = low + 146;   // 146 = 段寬，依題目改
    if (v + 15 < low || v > high + 15) seg = z;   // 用加法！左邊往下、右邊往上
}
```

### 強制下一次一定印
```c
shown = 0xFFFF;   // 設成不可能出現的值
show();
```

### 一連串動作（狀態機）
```c
uint8_t step = 0; uint16_t t = 0;
void onTick(void) {
    t++;
    switch (step) {
    case 0: if (t >= 100) { step = 1; t = 0; /* 換下一步要做的事 */ } break;
    case 1: if (t >= 250) { step = 0; t = 0; } break;
    }
}
```

### 8-bit ADC
```c
uint8_t v8 = v >> 2;   // 0~1023 → 0~255
```

### 印小數（printf 不一定支援 %f）
```c
uint32_t r = (uint32_t)v * 100 / x;
printf("%lu.%02lu\r\n", r / 100, r % 100);   // 例：10.23
```

---

## 10. 型別小抄（這兩年的 bug 一半以上都在這裡）

| 型別 | 範圍 | 用在 |
|---|---|---|
| `uint8_t` | 0 ~ 255 | 段數、狀態、LED 花樣、≤ 2.5 秒的 tick |
| `uint16_t` | 0 ~ 65535 | **ADC 值**、> 2.5 秒的 tick、`段數 × 146` 這種乘出來的數、累計次數 |
| `int` | -32768 ~ 32767 | **角度**（有負數）⚠️ PIC 上 int 只有 16 位元 |
| `long` | 約 ±21 億 | UART 輸入的大數字（配 `atol`） |

寫完掃一遍所有 `uint8_t`：**會不會有負數？會不會超過 255？**

`uint8_t` / `uint16_t` 沒有負數：`0 - 1` 會變成 255 / 65535 → 比較時**用加法不要用減法**

---

## 11. Debug 流程

1. **列變數表**：每個變數的意思、範圍、型別。一個變數只能有一個意思
2. **檢查每個比較**：兩邊是不是同一種單位（ADC 值 vs 角度？）
3. **重讀題目**：數字、範圍、「累計」還是「各自」有沒有看錯
4. **畫表追蹤**：挑簡單情境，一步一步寫下變數的值
5. **還找不到就 printf**：寫在 `onAdc` / `onLine`（不是 `onTick`），搭配「有變才印」

測試一定要試：**最大值、最小值、電阻在兩端開機、連續快速操作、不同的初始值**

---

## 12. 考場檢查清單

**開場 10 分鐘**
- [ ] 燒 `selftest.c`：`Ready` 有出現、LED3 每秒閃、按鈕計數、`a` 看 ADC、`s 90` / `s -90` 馬達正確
- [ ] PuTTY 9600，勾 Implicit CR in every LF
- [ ] 打開一個 .c 確認中文註解正常（不是 `???`）

**每一題**
- [ ] 從 `exam_base.c` 複製，Source Files 只放這一個
- [ ] 先在紙上寫：要用哪幾個函式、需要哪些變數和型別
- [ ] 用不到的函式留空的 `{}`
- [ ] 寫完掃型別、照題目每一條測試
- [ ] 題目模糊的地方（例如「閃一次」怎麼算、0° 在哪）→ 直接問助教
- [ ] 一題卡超過 30 分鐘就先跳下一題