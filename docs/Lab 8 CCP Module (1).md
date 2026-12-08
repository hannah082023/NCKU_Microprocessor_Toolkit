# Lab 8 CCP Module

Reference: [PIC18F4520 Data Sheet](https://ww1.microchip.com/downloads/aemDocuments/documents/OTH/ProductDocuments/DataSheets/PIC18F2420-2520-4420-4520-28-40-44-Pin-Microcontrollers-with-XLP-Technology-30009613F.pdf)

>Each Capture/Compare/PWM module is associated with a control register(generically,  CCPxCON ) and a data register ( `CCPRx` ).
The data register, in turn, is comprised of two 8-bit registers:  `CCPRxL`  (low byte) and `CCPRxH`  (high byte). All registers are both readable and writable.

CCP 為 <font color="#F7A004">C</font>apture/<font color="#F7A004">C</font>ompare/<font color="#F7A004">P</font>WM 的縮寫，每個模組都會對應到：

- Control Register ( `CCPxCON` )：⽤來設定模組的運作模式（Capture、Compare 或 PWM）。
- Data Register ( `CCPRx` )：⽤來存放比較值或捕獲到的時間值。
其中， `CCPRx`  是由兩個 8-bit Register 組成：
  - `CCPRxL`  : Low Byte
  - `CCPRxH`  : High Byte

這些 Register 都能被讀取與寫入。
![image](https://hackmd.io/_uploads/B1RwBk9Tfg.png)


## Timer

![image](https://hackmd.io/_uploads/Hy4KSJq6fg.png)

### <font color="#F7A004">PWM - T2CON</font>
![image](https://hackmd.io/_uploads/Hyg9HJq6Gx.png)

### <font color="#F7A004">Capture、Compare - T3CON</font>
![image](https://hackmd.io/_uploads/SyP9Syc6fl.png)


## Mode Selection
![image](https://hackmd.io/_uploads/ByIoB156Mg.png)


## Capture mode

在 Capture mode 下，當指定的輸入事件發⽣時，Timer 的值會被複製並保存到 Capture Register 中。也就是說，我們可以藉此量測外部事件的到達時間。

### CCP Pin Configuration

>In Capture mode, the appropriate  CCPx  pin needs to be configured as an input by setting the corresponding  TRIS  direction bit.

在 Capture mode 下，對應的  CCPx  腳位必須透過 **SET** 相應的  `TRIS`  direction bit 來設定為 **Input**。

EX:　以 CCP1 為例，就要將 RC2 設為 input
![image](https://hackmd.io/_uploads/BJkASkcaGg.png)


### Event definition

>In Capture mode, the  `CCPRxH:CCPRxL`  register pair captures the 16-bit value of the `TMR1`  or  `TMR3`  register when an event occurs on the corresponding  `CCPx`  pin.

在 Capture mode 下，當對應的  `CCPx`  腳位偵測到事件時， `CCPRxH:CCPRxL`  會擷取  `TMR1`  或 `TMR3`  的 16-bit value。

其中，「事件」被定義為下列其中⼀種：

* 每⼀次 Falling Edge
* 每⼀次 Rising Edge
* 每第 4 次 Rising Edge
* 每第 16 次 Rising Edge

### Interrupt

> When a capture is made, the interrupt request flag bit,  `CCPxIF` , is set; it must be cleared in software. If another capture occurs before the value in register  `CCPRx`  is read, the old captured value is overwritten by the new captured value.

當發⽣⼀次 Capture 時，Interrupt Request Flag Bit  `CCPxIF`  會被設為 1；這個 Flag Bit 必須在程式碼中清除。若在讀取  `CCPRx`  的值之前⼜有新的 Capture 發⽣，先前捕獲的值將被新值覆寫。

### Capture Mode Operation Block Diagram
![image](https://hackmd.io/_uploads/ryvXUJ5Tzl.png)


*  `T3CON`  ⽤來設定  `TMR1`  或  `TMR3` ，以作為 CCP modules 的 Time Base。
* 當在  `CCPx`  腳位偵測到 Rising 或 Falling Edge 時， `CCPxIF`  會被設為 1。
* 當 Interrupt 發⽣時，⽬前 Timer 的值會被複製到  `CCPRx`  ( `CCPRxH:CCPRxL` ) 中。

## Compare mode

在 Compare mode 下，當 Timer 的值與  `CCPRx`  中設定的比較值相等時，會觸發⼀個事件。依照設定，這個事件可以讓  `CCPx`  腳位改變狀態（例如設為⾼電位、低電位或翻轉），或產⽣⼀個 Interrupt。也就是說，我們可以利⽤ Compare mode 在特定時間點產⽣控制訊號或中斷。

### CCP Pin Configuration

> The user must configure the  `CCPx`  pin as an output by clearing the appropriate  `TRIS` bit.

在 Compare mode 下，對應的  `CCPx`  腳位必須透過 **CLEAR** 相應的  `TRIS`  direction bit 來設定為 **Output**。

### Compare Mode Operation

> In Compare mode, the 16-bit  `CCPRx`  register value is constantly compared against either the  `TMR1`  or  `TMR3`  register pair value.

在 Compare mode 下，16-bit 的  `CCPRx`  內容會不斷與  `TMR1`  或  `TMR3`  的 Register Pair 值進⾏比較。

當發⽣ match 時， CCPx  腳位可以被設定為：

* Driven High（輸出⾼電位）
* Driven Low（輸出低電位）
* Toggled（在 High 與 Low 之間切換）
* Remain Unchanged（保持不變，也就是維持 I/O latch 的狀態）


### Interrupt

>The action on the pin is based on the value of the mode select bits ( `CCPxM<3:0>` ). At the same time, the interrupt flag bit,  `CCPxIF`, is set.

腳位的動作取決於 Mode Select Bits  `CCPxM<3:0>`  的設定。於此同時，Interrupt Flag Bit  `CCPxIF` 會被設為 1；這個 Flag Bit 必須在程式碼中清除。

### Compare Mode Operation Block Diagram

![image](https://hackmd.io/_uploads/ryMiIkcaMx.png)

- `T3CON`  ⽤來設定  `TMR1`  或  `TMR3` ，以作為 CCP modules 的 Time Base。
- `CCPRx`  的值會持續與 Timer 的值進⾏比較。
- 當兩者相等時， `CCPxIF`  會被設為 1，並且  `CCPx`  腳位的輸出狀態會依照設定⽽改變。

## PWM mode

PWM（Pulse-Width Modulation）是⼀種透過改變 Duty Cycle 來控制輸出平均電壓的⽅式。輸出的⽅波訊號，其平均電壓由 Duty Cycle 與週期的比例決定。PWM 廣泛應⽤於各種領域，例如呼吸燈、伺服⾺達控制等。
![image](https://hackmd.io/_uploads/B1yaI1qpMl.png)

### PWM Period

PWM 週期（PWM Period）是透過寫入  `PR2`  Register 來設定的。其計算公式如下：

$$\text{PWM Period} = \bigl[(\text{PR2}) + 1 \bigr] \times 4 \times T_{osc} \times (\text{TMR2 Prescale Value})$$

PWM 頻率（PWM Frequency）的定義為：
$$\text{PWM Frequency} = \frac{1}{\text{[ PWM Period ]}}$$

當  `TMR2`  的值等於  `PR2`  時，在下⼀個 Cycle 會發⽣以下三件事：

1. `TMR2`  被清除
2. `CCPx`  腳位被設為 High
例外：如果 PWM duty cycle = 0%， `CCPx`  腳位不會被設為 High
3. PWM Duty Cycle 的值會從  `CCPRxL`  latch 到  `CCPRxH`

NOTE:

>The Timer2 postscalers are not used in the determination of the PWM frequency.
The postscaler could be used to have a servo update rate at a different frequency than the PWM output.

Timer2 的 Postscalers 不會影響 PWM Frequency 的計算。
不過，Postscaler 可以⽤來讓伺服⾺達的更新速率與 PWM 輸出頻率不同。

### PWM Duty Cycle

PWM Duty Cycle 是透過寫入  `CCPRxL`  Register 以及  `CCPxCON<5:4>`  bits 來設定的，最⾼可達 10-bit Resolution。其中， `CCPRxL`  儲存⾼ 8 個 MSB，⽽  `CCPxCON<5:4>`  bits 則儲存低 2 個
LSB。
這個 10-bit 值以  `CCPRxL`:`CCPxCON<5:4>`  的形式表⽰。

計算 PWM Duty Cycle 的公式如下：

$$\text{PWM Duty Cycle} = (\mathrm{CCPRxL} : \text{CCPxCON}<5:4>) \times T_{osc} \times (\text{TMR2 Prescale Value})$$

 `CCPRxL`  和  `CCPxCON<5:4>`  可以在任何時間寫入，但 Duty Cycle 的值不會立即⽣效，必須等到 `PR2`  與  `TMR2`  發⽣ match（也就是⼀個週期結束）後，才會被 latch 到  `CCPRxH` 。
在 PWM mode 下， `CCPRxH`  是⼀個 Read-Only Register。


### Simplified PWM Block Diagram

![image](https://hackmd.io/_uploads/ry0dvkcpfg.png)

1. **Initialization**

* Load the period value (in  `PR2` ) and duty cycle (in  `CCPRxL`  and  `CCPxCON<5:4>` ).
* Initiate the  `CCPx`  pin as an Output.
* Configure  `T2CON`  and  `TMR2` , set  `TMR2`  to 0, and start Timer2.
* Set the output to **High**.
*Exception: if PWM duty cycle = 0%, the  CCPx  pin will not be set.*

2. **During the PWM cycle**
-  `TMR2`  is compared with  `CCPRxH` .
- When they are the same, the output pin goes **Low**.

3. **End of the PWM cycle**
When  `TMR2`  =  `PR2` :
-  `TMR2`  is cleared.
- The duty cycle value from  `CCPRxL`  and  `CCPxCON<5:4>`  is **latched** into  `CCPRxH`.
- The  `CCPx`  pin is set **High** (if duty cycle ≠ 0%).
- A new PWM cycle begins.

### Setup for PWM Operation

>The following steps need to be taken when configuring the CCP module for PWM operation:
> 1. Set the PWM period by writing to the  PR2  register.
> 2. Set the PWM duty cycle by writing to the  `CCPRxL`  register and  `CCPxCON<5:4>`  bits.
> 3. Make the CCPx pin an output by clearing the appropriate  TRIS  bit.
> 4. Set the  `TMR2`  prescale value, then enable Timer2 by writing to  T2CON.
> 5. Configure the  `CCPx`  module for PWM operation.
> 

1. 透過寫入  `PR2`  Register 來設定 PWM Period。
2. 透過寫入  `CCPRxL`  Register 與  `CCPxCON<5:4>`  bits 來設定 PWM Duty Cycle。
3. 將  CCPx  腳位設為 Output，⽅法是清除對應的  `TRIS`  bit。
4. 設定  `TMR2`  的 Prescale Value，然後透過寫入  `T2CON`  來啟⽤ Timer2。
5. 將  `CCPx`  Module 設定為 PWM Operation。

![image](https://hackmd.io/_uploads/B1Awu19Tzl.png)

![image](https://hackmd.io/_uploads/rJNv_yqpzg.png)

## Tower Pro SG90 specs
|Specification|Value|
|----|----|
|Modulation|	Analog|
|Torque	|4.8 V|
|Speed	|0.12 sec/60°|
|Motor Type|	3-pole|
|Gear Type	|Plastic|
|Rotation/Support	|Bushing|
|Pulse Width	|<font color="red">500 ~ 2400 µs (-90° ~ 90°, 1450 µs → 0°)</font>|
|Connector Type	|JR|

注意：⾺達很脆弱，請⼩⼼使⽤！請參考下⾯說明
![image](https://hackmd.io/_uploads/B1i3uk96Gl.png)

- 如果遇到 error message 顯示「WARNING: Tool is detecting the target VDD as 1.7 volts.」等類似訊息，或是成功燒錄但馬達無法順利運轉，很有可能是你的筆電供電太低、不穩，可以嘗試以下幾種做法：
  1. 如果你原本用燒錄器供電，改成 TTL 供電（記得要把 Properties 中的 5V 設定關掉）
  2. 讓筆電保持充電狀態，因為筆電電量過低可能會導致輸出電壓下降
  3. 直接讓 TTL 線插豆腐頭，插在插座上

### 接線圖
![image](https://hackmd.io/_uploads/SyBTukq6zg.png)
![image](https://hackmd.io/_uploads/ryFQjyqpGe.png)



## Sample Code

The following code will rotate the servomotor into 0°.

```c=
// PIC18F4520 Configuration Bit Settings
// 'C' source line config statements

#pragma config OSC = INTIO67    // Oscillator Selection bits (Internal oscillator b
#pragma config PWRT = OFF       // Power-up Timer Enable bit (PWRT disabled)
#pragma config BOREN = ON       // Brown-out Reset Enable bits (Brown-out Reset ena
#pragma config WDT = OFF        // Watchdog Timer Enable bit (WDT disabled (control
#pragma config PBADEN = OFF     // PORTB A/D Enable bit (PORTB<4:0> pins are config
#pragma config LVP = OFF        // Single-Supply ICSP Enable bit (Single-Supply ICS
#pragma config CPD = OFF        // Data EEPROM Code Protection bit (Data EEPROM not

// #pragma config statements should precede project file includes.
// Use project enums instead of #define for ON and OFF.

#include <xc.h>
#include <pic18f4520.h>

void main(void){
    // Timer2 -> On, prescaler -> 4
    T2CONbits.TMR2ON = 0b1;
    T2CONbits.T2CKPS = 0b01;

    // Internal Oscillator Frequency, Fosc = 125 kHz, Tosc = 8 µs
    OSCCONbits.IRCF = 0b001;

    // PWM mode, P1A, P1C active-high; P1B, P1D active-high
    CCP1CONbits.CCP1M = 0b1100;

    // CCP1/RC2 -> Output
    TRISC = 0;
    LATC = 0;

    // Set up PR2, CCP to decide PWM period and Duty Cycle
    /*
     * PWM period
     * = (PR2 + 1) * 4 * Tosc * (TMR2 prescaler)
     * = (0x9B + 1) * 4 * 8µs * 4
     * = 0.019968s ~= 20ms
     */
    PR2 = 0x9B;

    /*
     * Duty cycle
     * = (CCPR1L:CCP1CON<5:4>) * Tosc * (TMR2 prescaler)
     * = (0x0B*4 + 0b01) * 8µs * 4
     * = 0.00144s ~= 1450µs
     */
    CCPR1L = 0x0B;
    CCP1CONbits.DC1B = 0b01;

    while(1);
    return;
}
```

> For additional implementation details, please refer to the [MPLAB XC8 C Compiler User’s Guide for PIC MCU](https://ww1.microchip.com/downloads/aemDocuments/documents/DEV/ProductDocuments/UserGuides/MPLAB-XC8-C-Compiler-Users-Guide-for-PIC-DS50002737.pdf).
> 
> In particular, see:
> 
> <5.9> Interrupts
> <9.2>  `<xc.h>`  Device-specific Functions
> 
> Reading these sections will provide you with a great deal of useful information and help you work smoothly during the lab sessions.