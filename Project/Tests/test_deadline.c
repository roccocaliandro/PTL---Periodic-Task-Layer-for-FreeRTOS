/* Project/Tests/test_deadline.c */
#include "ptl.h"
#include "ptl_trace.h"
#include "uart.h"
#include <stdio.h>

/* --- CPU BURNER (Calibrate for QEMU) --- */
/* Tune LOOP_MULTIPLIER until 1000ms actually takes 1s */
#define LOOP_MULTIPLIER 500000 

void Test_Burn(int ms) {
    volatile int i, j;
    for(i=0; i < ms; i++) {
        for(j=0; j < LOOP_MULTIPLIER; j++) { __asm("nop"); }
    }
}

/* --- THE JOB --- */
void Job_Miss(void *p) {
    (void)p;
    UART_printf("[TEST] Task Started. Burning 60ms (Deadline is 50ms)...\n");
    
    Test_Burn(60); 

    /* --- THE CHECK --- */
    PTL_TraceStats_t stats;
    PTL_GetTraceStatistics(&stats); /* */

    UART_printf("[TEST] Finished. Misses detected: ");
    char buf[16]; sprintf(buf, "%u", (unsigned int)stats.ulDeadlineMisses);
    UART_printf(buf); 
    UART_printf("\n");

    /* Grep looks for this specific tag */
    if (stats.ulDeadlineMisses > 0) {
        UART_printf("[PASS] Deadline Miss Detected Successfully.\n");
    } else {
        UART_printf("[FAIL] System failed to detect deadline miss.\n");
    }
    
    vTaskSuspend(NULL);
}

/* --- MAIN --- */
int main(void) {
    UART_init();
    UART_printf("\n=== TEST SUITE: DEADLINE MISS CHECK ===\n");

    static PTL_TaskConfig_t t[] = {
        { "BadTask", pdMS_TO_TICKS(100), pdMS_TO_TICKS(50), 1, 256, Job_Miss, NULL }
    };
    /* Policy SKIP allows us to count misses without killing the task immediately */
    static PTL_GlobalConfig_t c = { PTL_POLICY_SKIP, pdTRUE, 1 };

    PTL_Init(&c, t, 1);
    PTL_Start();
    
    return 0;
}