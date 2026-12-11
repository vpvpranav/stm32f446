#include <inttypes.h>
#include <stdbool.h>

#define BIT(x) (1UL << (x))
#define PIN(bank, num) ((((bank) - 'A') << 8) | (num))
#define PINNO(pin) (pin & 255)
#define PINBANK(pin) (pin >> 8)

#define NVIC_ISER1 (*(volatile uint32_t *)0xE000E104)
#define NVIC_ISER2 (*(volatile uint32_t *)0xE000E108)

struct rcc {
  volatile uint32_t CR, PLLCFGR, CFGR, CIR, AHB1RSTR, AHB2RSTR, AHB3RSTR,
      RESERVED0, APB1RSTR, APB2RSTR, RESERVED1[2], AHB1ENR, AHB2ENR, AHB3ENR,
      RESERVED2, APB1ENR, APB2ENR, RESERVED3[2], AHB1LPENR, AHB2LPENR,
      AHB3LPENR, RESERVED4, APB1LPENR, APB2LPENR, RESERVED5[2], BDCR, CSR,
      RESERVED6[2], SSCGR, PLLI2SCFGR;
};
#define RCC ((struct rcc *) 0x40023800)

struct gpio {
  volatile uint32_t MODER, OTYPER, OSPEEDR, PUPDR, IDR, ODR, BSRR, LCKR, AFR[2];
};
#define GPIO(bank) ((struct gpio *) (0x40020000 + 0x400 * (bank)))

//internal timer systick
struct systick{
    volatile uint32_t CTRL, LOAD, VAL, CALIB;
};
#define SYSTICK ((struct systick *)0xE000E010)

static inline void systick_timer_init(uint32_t load){
    if(load-1 > 0xffffff) return;
    SYSTICK->VAL = 0;
    SYSTICK->LOAD = load-1;
    SYSTICK->CTRL = (1)|(1<<1)|(1<<2);
    RCC->APB2ENR |= (1<<14);
}

static volatile uint32_t ctr; //edited by the interrupt
void timer_interrupt(void){
    ctr++;
}

void delayms(int32_t ms){
    int32_t time_to_die;
    time_to_die = ctr + ms;
    while(ctr<time_to_die){};
    return;
}

struct USART{
    volatile uint32_t SR, DR, BRR, CR1, CR2, CR3, GTPR;
};
#define USART1 ((struct USART *)0x40011000)

//initialization of UART
void USART_init(struct USART *usart,uint32_t brr_value, char tx_bank,int tx_pin,int tx_af, char rx_bank,int rx_pin,int rx_af, int usart_no){
    if(usart_no==1){RCC->APB2ENR |= (1<<4);}
    else if(usart_no>1 & usart_no<6){RCC->APB1ENR |= (1<<(15+usart_no));}
    else if(usart_no==6){RCC->APB2ENR |= (1<<5);}
    else return;

    uint32_t tx = PIN(tx_bank,tx_pin);
    uint32_t rx = PIN(rx_bank,rx_pin);

    //enabling gpio pins
    RCC->AHB1ENR |= (1UL << PINBANK(tx)) | (1UL << PINBANK(rx));

    GPIO(PINBANK(tx))->MODER &= ~(3UL << (2 * tx_pin));
    GPIO(PINBANK(tx))->MODER |=  (2UL << (2 * tx_pin));

    GPIO(PINBANK(rx))->MODER &= ~(3UL << (2 * rx_pin));
    GPIO(PINBANK(rx))->MODER |=  (2UL << (2 * rx_pin));
    
    GPIO(PINBANK(tx))->AFR[PINNO(tx) >> 3] &= ~(0xFUL << 4*(PINNO(tx) % 8));
    GPIO(PINBANK(tx))->AFR[PINNO(tx) >> 3] |=  (tx_af  << 4*(PINNO(tx) % 8));
    GPIO(PINBANK(rx))->AFR[PINNO(rx) >> 3] &= ~(0xFUL << 4*(PINNO(rx) % 8));
    GPIO(PINBANK(rx))->AFR[PINNO(rx) >> 3] |=  (rx_af  << 4*(PINNO(rx) % 8));

    //enabling USART
    if(!brr_value){brr_value = 0x683;}//default 9600bps
    usart->CR1 = 0;
    usart->BRR = brr_value;
    usart->CR1 = (1<<13)|(1<<5)|(1<<3)|(1<<2);

    //USART interrupt
    if(usart_no==1 | usart_no==2 | usart_no==3){NVIC_ISER1 = (1<<(4+usart_no));}
    else if(usart_no==4 | usart_no==5){NVIC_ISER1 = (1<<(16+usart_no));}
    else if(usart_no==6){NVIC_ISER2 = (1<<7);}
}

char USART_read(struct USART *usart){ 
    while((usart->SR&0x20)==0);
    return (usart->DR&0xFF);
}

void USART_write(struct USART *usart, char c){
    while((usart->SR&0x80) ==0){};
    usart->DR = (uint8_t) c;
}

static volatile char charbuff[256];
static volatile uint8_t writer,reader;

void write_charbuff(char c,uint8_t posn){
    charbuff[posn] = c;
}

char read_charbuff(uint8_t posn){
    return charbuff[posn];
}

void USART_handler_reciever(void){
     if (USART1->SR & ((1 << 5) | (1 << 3))) {
        char c = (char)USART1->DR;              
        uint8_t next = (uint8_t)(writer + 1);
        if (next != reader) {                
            charbuff[writer] = c;
            writer = next;
        }
    }
}
void main(void){
    USART_init(USART1,0,'A',9,7,'A',10,7,1);
    systick_timer_init(16000);

    GPIO(0)->MODER &= ~(3UL << (5 * 2));
    GPIO(0)->MODER |=  (1UL << (5 * 2));    // PA5 as output
    
    while (1) {
        if(reader != writer){
            USART_write(USART1,read_charbuff(reader++));
        }   
        GPIO(0)->BSRR = BIT(5);
        delayms(500);
        GPIO(0)->BSRR = BIT(21);
        delayms(500);
    }
}    