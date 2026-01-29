/* Project/Tests/test_stress.c */
#include "ptl.h"
#include "ptl_trace.h"
#include "uart.h"

#define LOOP_MULTIPLIER 500000 
void Test_Burn(int ms) {
    volatile int i, j;
    for(i=0; i<ms; i++) for(j=0; j<LOOP_MULTIPLIER; j++) __asm("nop");
}

/* High Prio: Should run immediately */
void Job_High(void *p) {
    (void)p;
    UART_printf("[HIGH] Running...\n");
    Test_Burn(10);
    UART_printf("[HIGH] Done.\n");
}

/* Low Prio: Should be interrupted */
void Job_Low(void *p) {
    (void)p;
    UART_printf("[LOW]  Running (Start)...\n");
    Test_Burn(50); 
    UART_printf("[LOW]  Done.\n");
}

/* Checker Task: verifies system survived */
void Job_Check(void *p) {
    (void)p;
    static int count = 0;
    count++;
    if(count >= 2) {
        UART_printf("[PASS] System kept running under stress.\n");
        vTaskSuspend(NULL);
    }
}

int main(void) {
    UART_init();
    UART_printf("\n=== TEST SUITE: STRESS TEST ===\n");

    static PTL_TaskConfig_t t[] = {
        { "High",  pdMS_TO_TICKS(50),  pdMS_TO_TICKS(50),  3, 256, Job_High, NULL },
        { "Low",   pdMS_TO_TICKS(100), pdMS_TO_TICKS(100), 1, 256, Job_Low,  NULL },
        { "Check", pdMS_TO_TICKS(200), pdMS_TO_TICKS(200), 4, 256, Job_Check, NULL }
    };
    
    static PTL_GlobalConfig_t c = { PTL_POLICY_SKIP, pdTRUE, 3 };

    PTL_Init(&c, t, 3);
    PTL_Start();
    return 0;
}