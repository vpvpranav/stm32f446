# 1. Startup and Linker
1. **Startup file:**
	- The file which runs immediately after a reset
	- Either written in C or Assembly
	- This file takes care of initialising the uninitialised variables(which is usually present in the ".bss" section) to zero.
	- This also takes care of inintialising the values from flash to sram for all the other variables which are initialised with a value (these are usually present in the ".data" section)
	- In addition to this, the startup file MAY add configuration for clocks, initialise the C Runtime and Other necessary peripherals depending upon the use case.
	- Usually, the manufacturer ships this as part of their software/compiler/CMSIS.
	- We can also write a custom startup file performing all the operations mentioned above, which is exactly what this repo is meant for.
2. **Linker :** 
	- The file which defines the memory layout for the Executable Binary File (The format is usually called ".elf" aka Executable and Linkable Format) and where each part of the executable is stored in the memory space of an embedded controller.
	- The **MEMORY** section allows us to define what each part of the memory is and what type it is(like, read-only, read-write, etc)
		- The most common types of memory in an MCU is Flash and SRAM
			- Flash is a "Non Volatile", "Read Only" memory and can also contain Executable file (well, that's how and where your code is stored).
			- SRAM is Static RAM, "Volatile" and "Read Write" and can also contain Executable file (well, that's how your code is executed)
	- The **SECTION** section allows us to define where exactly each part of the executable must be stored.
		- **.vectors** in the .vectors section which is at the start of the Flash.
		- **.text** stores your "program".
		- **.rodata** stores the readonly data (if any, and can be defined by using attributes in C).
		- **.data** section stores the variables which are initialised with a value.
			- The value of the variable is stored in flash, and the address of it corresponds to that of in the RAM, so Address Translation is performed to access the values.
			- *> sram AT> flash* : This indicates the address translation
			- The address of the ".data" in SRAM is called Virtual Memory Address(VMA) while in Flash is called Load Memory Address (LMA)
			- The startup file then uses this address to access the values from flash and initialises it in the RAM
			- *for (long *dst = &_startdata, *src = &_data_load; dst < &_enddata;){*dst++ = *src++;}*
		- **.bss** section stores the variables which are uninitialised and it only lives in the SRAM.
			- later, the startup file, zero-initialises these variables (or to be precise, these locations).
		- Well, how do you find where the ".data"  and ".bss" section starts, and more importantly why does it matter?
			- To start with, we must initialise the ".data" variables to the values from flash, to know where on flash these values are stored
				- found using: _data_load = LOADADDR(.data);
			- To end with, we must also know where on SRAM these variables are to be initialised.
				- found using: location counters
					- *start = "."*
					- *end = "."*
				- these start and end must be placed at the start of a section and at the end of a section respectively.
				- these are called SYMBOLS and not variable
				- Link usually happens after the compilation and hence all the variables that are there are converted to something called SYMBOLS during compilation, and these symbols can be cross-file defined, meaning, a symbol defined in the linker can be accessed by the program which uses this specific linker.
				- These symbols are mapped during the link-time (well, there is no such thing as link-time, just that it is mapped at the same time when the linking is performed.)
		- This is how your binary executable is separated into different sections and stored inside an MCU.
			
# 2. How to keep track of time?
1. Use Systick interrupt to keep track of time by incrementing a global volatile variable.
2. Systick is powered from HSI - Internal Clock
3. Use the value of that global variable to create delays which are REAL.
4. Actual Config:
	- Systick is a counter internal to the Cortex M family.
	- By default the system runs on 16MHz HSI.(ref the clock tree image below)
	- The internal peripherals of the cortex M processor starts at 0xE000E000.
	- The offset of systick is 0x10 therefore its location is 0xE000E010.
	- This clock is generally used by RTOS or can be used as a general purpose downcounter.
	- The interrupt at IVT 0x3C (0d60 or the 15th IVT) is triggered when this downcounter reaches 0.
	- reference1: https://www.se.rit.edu/~swen-340/slides/instructor-specific/rcliver/wk4%20SysTick.pdf.
	- refernce 2: https://support.arm.com/documentation/dui0552/a/cortex-m3-peripherals/system-timer--systick.
5. PS: This SYSTICK is not an external peripheral. It is a peripheral INTERNAL to Cortex M series processor and available on all platforms using the same.

# 3. GPIO
1. Use the delay to make an LED blink
2. //more on this later

# 4. USART
1. Barebones of communication
2. Happens bit by bit - Serial
3. UART is async, USART can be modified to support both Sync and Async
4. Use interrupt to read from the DR (Data register) instead of Polling
5. Use a character buffer to store the read(past tense) by defining it in the Interrupt Handler (the interrupt handler function should be specified in the startup file corresponding to it's value in the IVT)
6. First of all why a character buffer??
	1. Interrupt handler is not {a regular function which is called by software}.
	2. Interrupt Handler is a hardware-called function and it's return value cannot be stored in any variable since, it cannot be called by software.
	3. Moreover, it shouldn't return any value for the exact same reason
	4. Due to this, we create a global character buffer, to which this Interrupt handler feeds the received character.
	5. The processor can access this buffer through the main program and can read it at it's pwn pace.
7. The main function accesses the character buffer (specifically the type: ring buffer) as and when needed
8. Look at wikipedia for better understanding and explanation of the ring buffer: https://upload.wikimedia.org/wikipedia/commons/f/fd/Circular_Buffer_Animation.gif?utm_source=en.wikipedia.org&utm_campaign=parser&utm_content=thumbnail_unscaled
9. Actual Config:
	- UART 4,5,7,8 and USART 2,3 in APB1
	- USART 1,6 in APB2
	- USART 1 starting address: 0x40011000
	- USART registers offset: {page no: 1013, file: reference manual}
	- USART1 pins A9 - Tx, A10 - Rx
	- USART clock: since PLLCLK, HPRE (High speed Prescalar,AHB), PPRE2(APB2 Prescalar) are all zero, the HSI(16Mhz) is directly given to the UART without any scaling.
10. Ring buffer implementation:
	1. While the Interrupt handler keeps writing the buffer with the received data, the processor reads the data at it's own pace.
	2. When the write pointer is just before the read pointer, it means that the buffer is full and further writing can only be done after the processor has completed reading it.
	3. When the read pointer is exactly at the write pointer, it means there are no new data is received and further reading can only be done if any new data is received.
 ![[/home/pranav/Pictures/Screenshots/Pasted image.png]]

# 5. PLL and Clocks of the STM32F446
Image of the Clock Tree:
![[/home/pranav/Pictures/Screenshots/Screenshot From 2026-12-14 01-24-59.png]]

1. Three sources can be used for clocking the MCU
	1. HSI: Internal Oscillator and often prone to error of +/-1%. frequency = 16MHz.
	2. HSE: External Oscillator Crystal, oftentimes more accurate
	3. 2 PLLs
2. After a reset, the MCU runs on the HSI until and unless the clock tree is configured.
3. From the image we can see that, there are four inputs to select from, for the SYSCLK.
4. Which is followed by AHB prescaler which is followed by another APB1, APB2 prescalers: used to reduce the clock freqency since, these domains only support upto 90MHz(APB1) and 45MHz(APB2).
5. SDIO and USB run on the 48Mhz PLL clock(PLL48CLK).
6. PLLSAI is used for highly accurate audio processing applications and PLLI2S is used for I2S communication protocol.
7. The clock for the PLL is again either from HSI or HSE, it is usually preferred to use HSE when using PLL for higher accuracy at higher frequencies.
8. Actual Config:
