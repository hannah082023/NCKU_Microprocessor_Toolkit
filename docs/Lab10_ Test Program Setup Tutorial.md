# Lab10: Test Program Setup Tutorial

------------------------------------
Reference: https://hackmd.io/mjG1ikd4Q7un420LOI-xwg?both

Download Lab10 files: https://drive.google.com/drive/folders/1s-kGenPWxlCOP4O9L65akEVo_8QKyXEa

Download Putty: https://www.chiark.greenend.org.uk/~sgtatham/putty/latest.html

Slide:
https://docs.google.com/presentation/d/1Y72o81blxFktVTYhD60kjOvF-RJTkdTyE35s1MPpIGc/edit?slide=id.p#slide=id.p

------------------------------------
:::info
:information_source: Please download [`test_uart.zip`](https://drive.google.com/file/d/1u6SISby0XR3Cl4rUC9zPXD2I455ygCJ9/view?usp=sharing) first
:::

## Project Setting

Create a new standalone project with the following settings

- **Device**: PIC18F4520
- **Hardware Tool**: PICkit 3 / PICkit 4
- **Compiler**: XC8
- **Encoding**: UTF-8

![20694](https://hackmd.io/_uploads/SkygkCF-ke.jpg)

Extract `test_uart.zip` then add `test_uart.h`, `libtest_uart.a` and `main.c` into your project.

- Source Files - main.c
- Header Files - test_uart.h
- Libraries - libtest_uart.a

![image](https://hackmd.io/_uploads/BJgcTZU-Je.png)
![image](https://hackmd.io/_uploads/SkfeAbIWyl.png)
![image](https://hackmd.io/_uploads/By6nTW8Zyx.png)
![image](https://hackmd.io/_uploads/r1ui6WUZkx.png)

The project layout should look like the picture shown below:

![image](https://hackmd.io/_uploads/HyUTA-UZ1e.png)

## Wiring

- Connect PIC18F's RC6(TX) to the `white` wire of the UART.
- Connect PIC18F's RC7(RX) to the `green` wire of the UART.

## Run and Test

First, right click on the Windows icon on the bottom-left of your screen, select and open `Device Manager` to check which port your UART is using (it might be `COM1`, `COM2` or `COM3`). It is `COM3` in the example below.

![image](https://hackmd.io/_uploads/S1kY-QvZJe.png)

:::warning
:warning: If the Prolific driver cannot be recognized as shown above, please use the [given driver](https://drive.google.com/file/d/1arQNCsTusPRYLMo31AqB9DzZkiQ43D8V/view?usp=sharing) with the following steps:

- Install `driver.exe`
- Right click on the unrecognized port in Device Manager
- Update the device driver on your computer
- Choose the old version (`3.3.2.105`).

Then you should see a recognized COM* just like the example above.
:::

Open `PuTTY` and specify your **Serial line** to `COM3` and set **Speed** to `1200` then press <kbd>Open</kbd>.

![image](https://hackmd.io/_uploads/HyiAo8DbJx.png)

:::info
:information_source: You can get PuTTY from putty.org
:::

If your hardware is connected and set up properly, you can enter some text and see the direct output on the screen.

![](https://i.imgur.com/BiKkAqs.gif)

:::success
Congrat that you have completed the test program!
Good luck for Lab 10 :100:
:::

---

## Troubleshooting UART Issues

If your UART is not working properly, please check the following before contacting the TAs:

1. **Check the wiring:** Make sure the TTL's `white` wire is correctly connected to **RC6 (TX)** and the `green` wire is connected to **RC7 (RX)**.

2. **Check the project setup:** Make sure your project is created correctly and all files from `test_uart.zip` are placed in the correct locations:
   - Source Files: `main.c`
   - Header Files: `test_uart.h`
   - Libraries: `libtest_uart.a`

3. **Check the PuTTY settings:** Go to **Connection → Serial** and set **Flow control** to `None`, as shown below. Also, make sure you have selected the correct COM port and baud rate.
![image](https://hackmd.io/_uploads/Byxf9qYTMx.png)


:::warning
:warning: The screenshot is only for demonstrating the **Flow control** setting. Please use your actual COM port and set the baud rate to **1200**, rather than copying the values shown in the screenshot.
:::

If the UART still does not work after checking all the above, please contact the TAs for assistance or to request a replacement TTL cable.