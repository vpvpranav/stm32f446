//readme.md
1.linker file:
more on this later

2.startup file:
//more on this later

3.systick counter:
Systick is a counter internal to the Cortex M family
The internal peripherals of the cortex M processor starts at 0xE000E000
The offset of systick is 0x10 therefore its location is 0xE000E010
This clock is generally used by RTOS or can be used as a general purpose downcounter
The interrupt at IVT 0x3C (0d60 or the 15th IVT) is triggered when this downcounter reaches 0
reference1: https://www.se.rit.edu/~swen-340/slides/instructor-specific/rcliver/wk4%20SysTick.pdf
refernce 2: https://support.arm.com/documentation/dui0552/a/cortex-m3-peripherals/system-timer--systick

4.UART:
UART 4,5,7,8 and USART 2,3 in APB1
USART 1,6 in APB2
USART 1 starting address: 0x40011000
USART registers offset: {page no: 1013, file: docs/rm*}
USART1 pins A9 - Tx, A10 - Rx
USART clock: since PLLCLK, HPRE (High speed Prescalar,AHB), PPRE2(APB2 Prescalar) are all zero, the HSI(16Mhz) is directly given to the UART without any scalilng.
