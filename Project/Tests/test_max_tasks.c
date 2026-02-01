/* Project/Tests/test_max_tasks.c */
#include "ptl.h"
#include "ptl_trace.h"
#include "uart.h"
#include <stdio.h>

/* We launch 6 worker tasks.
 * If the system handles 6 tasks + Supervisor correctly, memory is good.
 */
volatile int g_TotalExecs = 0;

void Job_Generic(void *p) {
    (void)p;
    /* Just do something */
    g_TotalExecs++;
    
    /* Simulate work */
    volatile int i; for(i=0; i<10000; i++) __asm("nop");
}

void Job_Check(void *p) {
    (void)p;
    /* Wait 2 seconds */
    static int c = 0; c++;
    if(c > 2) {
        UART_printf("\n=== MAX LOAD REPORT ===\n");
        char msg[64];
        snprintf(msg, sizeof(msg), "Total Task Executions: %d\n", g_TotalExecs);
        UART_printf(msg);
        
        if (g_TotalExecs > 90) {
            UART_printf("[PASS] System handled Max Task Count successfully.\n");
        } else {
            UART_printf("[FAIL] Tasks did not run as expected (Heap exhausted?).\n");
        }
        vTaskSuspend(NULL);
    }
}

int main(void) {
    UART_init();
    UART_printf("\n=== TEST: MAX CAPACITY (PRIME PERIODS) ===\n");

    static PTL_TaskConfig_t t[] = {
        /* Using Prime periods to force random overlaps */
        { "T1", pdMS_TO_TICKS(70),  pdMS_TO_TICKS(70),  1, 256, Job_Generic, NULL },
        { "T2", pdMS_TO_TICKS(110), pdMS_TO_TICKS(110), 1, 256, Job_Generic, NULL },
        { "T3", pdMS_TO_TICKS(130), pdMS_TO_TICKS(130), 2, 256, Job_Generic, NULL },
        { "T4", pdMS_TO_TICKS(170), pdMS_TO_TICKS(170), 2, 256, Job_Generic, NULL },
        { "T5", pdMS_TO_TICKS(190), pdMS_TO_TICKS(190), 3, 256, Job_Generic, NULL },
        { "T6", pdMS_TO_TICKS(230), pdMS_TO_TICKS(230), 3, 256, Job_Generic, NULL },
        
        /* Checker */
        { "Ck", pdMS_TO_TICKS(1000), pdMS_TO_TICKS(1000), 4, 256, Job_Check, NULL }
    };
    
    static PTL_GlobalConfig_t c = { PTL_POLICY_SKIP, pdTRUE, 7 };

    PTL_Init(&c, t, 7);
    PTL_Start();
    return 0;
}