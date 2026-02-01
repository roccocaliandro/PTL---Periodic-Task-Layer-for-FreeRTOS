/* Project/Tests/test_edge_gap.c */
#include "ptl.h"
#include "ptl_trace.h"
#include "uart.h"
#include <stdio.h>

/* Global counter to track how many times the fast task ran */
volatile int g_FastCount = 0;

void Job_Fast(void *p) {
    (void)p;
    g_FastCount++;
    /* Minimal work: just burn a tiny bit of time (approx 1ms) 
       We use a raw loop to avoid yielding, testing pure overhead. */
    volatile int i;
    for(i=0; i<1000; i++) __asm("nop");
}

void Job_Slow(void *p) {
    (void)p;
    /* Just a placeholder to ensure multiple tasks exist */
    volatile int i; 
    for(i=0; i<1000; i++) __asm("nop");
}

void Job_Check(void *p) {
    (void)p;
    static int check_run = 0;
    check_run++;

    /* Run check after approx 1 second (10 runs of this 100ms task) */
    if (check_run >= 10) {
        PTL_TraceStats_t stats;
        PTL_GetTraceStatistics(&stats);

        char msg[64];
        snprintf(msg, sizeof(msg), "[TEST] Fast Task Ran: %d times (Expected ~100)\n", g_FastCount);
        UART_printf(msg);

        /* * PASS CRITERIA:
         * 1. No deadlines missed.
         * 2. The fast task ran at least 90 times (allowing for start-up jitter).
         */
        if (stats.ulDeadlineMisses == 0 && g_FastCount >= 90) {
            UART_printf("[PASS] Scheduler handled High Frequency (10ms) load.\n");
        } else {
            snprintf(msg, sizeof(msg), "[FAIL] Misses: %u, Counts: %d\n", 
                    (unsigned int)stats.ulDeadlineMisses, g_FastCount);
            UART_printf(msg);
        }

        vTaskSuspend(NULL);
    }
}

int main(void) {
    UART_init();
    UART_printf("\n=== TEST: EDGE CASE (10ms PERIOD) ===\n");

    static PTL_TaskConfig_t t[] = {
        /* FAST: 10ms Period (Stress Test for Overhead) */
        { "Fast", pdMS_TO_TICKS(10),  pdMS_TO_TICKS(10),  2, 256, Job_Fast, NULL },
        /* SLOW: 100ms Period (Background) */
        { "Slow", pdMS_TO_TICKS(100), pdMS_TO_TICKS(100), 1, 256, Job_Slow, NULL },
        /* CHECK: 100ms Period (Observer) */
        { "Check",pdMS_TO_TICKS(100), pdMS_TO_TICKS(100), 3, 256, Job_Check, NULL }
    };
    
    static PTL_GlobalConfig_t c = { PTL_POLICY_SKIP, pdTRUE, 3 };

    PTL_Init(&c, t, 3);
    PTL_Start();
    return 0;
}