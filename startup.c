extern void main(void);
extern void timer_interrupt(void);

__attribute__((noreturn,naked)) void _reset(void)
{
    extern long _startdata,_enddata,_startbss,_endbss,_data_load;

    for(long *p=&_startbss;p<&_endbss;p++) *p=0;
    for(long *src=&_startdata, *dst=&_data_load; dst<&_enddata;) *dst++ =*src++;

    main();
    for (;;) (void) 0;
}

extern void _estack(void);

__attribute__((section(".vectors"))) void (*const tab[16 + 91])(void) = {_estack, _reset,0,0,0,0,0,0,0,0,0,0,0,0,0,timer_interrupt};