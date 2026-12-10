extern void main(void);
extern void timer_interrupt(void);
extern void USART_handler_reciever(void);

__attribute__((noreturn,naked)) void _reset(void)
{
    extern long _startdata,_enddata,_startbss,_endbss,_data_load;

    for(long *p=&_startbss;p<&_endbss;p++) *p=0;
    for (long *dst = &_startdata, *src = &_data_load; dst < &_enddata;){*dst++ = *src++;}

    main();
    for (;;) (void) 0;
}

extern void _estack(void);

__attribute__((section(".vectors"))) void (*const tab[16+91])(void)={
    [0]=_estack, [1]=_reset, [15]= timer_interrupt, [53]=USART_handler_reciever};