/* Project/main.c */
#include "uart.h"

extern void Run_AutoCheck_Deadline(void);
extern void Run_AutoCheck_Kill(void);

int main(void) {
    UART_init();
    
    /* Uncomment the one you want to run */
    // Run_AutoCheck_Deadline();
    Run_AutoCheck_Kill();

    for(;;);
    return 0;
}