/* Project/Tests/test_stress_preempt.c */
#include "ptl.h"
#include "ptl_trace.h"
#include "uart.h"
#include <stdio.h>

/* Global calibration variable */
volatile int g_LoopsPerMs = 0;

/* * Helper: Burn CPU cycles (Blocking)
 * We need this to simulate a heavy task that refuses to yield.
 */
void Burn_CPU(int ms) {
    if (g_LoopsPerMs == 0) return; /* Safety */
    volatile int i, j;
    for(i=0; i < ms; i++) {
        for(j=0; j < g_LoopsPerMs; j++) { __asm("nop"); }
    }
}

/* * Task 1: The "Hog" (Low Priority)
 * It tries to block the CPU for 200ms.
 */
void Job_LowPrio(void *p) {
    (void)p;
    
    /* 1. Auto-Calibrate on first run if needed */
    if (g_LoopsPerMs == 0) {
        UART_printf("[TEST] Calibrating CPU...\n");
        TickType_t t1 = xTaskGetTickCount();
        TickType_t t2 = t1;
        while(t2 == t1) t2 = xTaskGetTickCount(); /* Wait for edge */
        
        t1 = t2;
        int count = 0;
        while(xTaskGetTickCount() == t1) { count++; } /* Count 1 tick */
        g_LoopsPerMs = count; 
        
        char msg[64];
        snprintf(msg, sizeof(msg), "[TEST] Calibration: 1ms ~ %d loops\n", g_LoopsPerMs);
        UART_printf(msg);
    }

    UART_printf("[LOW]  Burning CPU for 200ms...\n");
    Burn_CPU(200);
    UART_printf("[LOW]  Finished burning.\n");
    
    vTaskSuspend(NULL); /* Run once then stop */
}

/* * Task 2: The "Interrupter" (High Priority)
 * Runs every 50ms. Should interrupt [LOW] 3-4 times.
 */
void Job_HighPrio(void *p) {
    (void)p;
    /* Just print to show we are running */
    UART_printf("[HIGH] Preempting!\n");
}

/* * Task 3: The Judge (Highest Priority)
 * Runs after the experiment to check the score.
 */
void Job_Check(void *p) {
    (void)p;
    static int check_count = 0;
    check_count++;

    /* Wait for a few cycles to let the experiment finish */
    if (check_count > 3) {
        PTL_TraceStats_t stats;
        PTL_GetTraceStatistics(&stats);
        
        UART_printf("\n=== RESULT ===\n");
        /* * PASS CONDITION:
         * Task High (Period 50ms) should have run ~4 times during the 200ms Low task.
         * If Preemption works, it never misses a deadline.
         */
        if (stats.ulDeadlineMisses == 0) {
            UART_printf("[PASS] High Priority Task preempted Low Priority successfully.\n");
        } else {
            UART_printf("[FAIL] Deadline Missed! High Priority was blocked by Low Priority.\n");
        }
        vTaskSuspend(NULL);
    }
}

int main(void) {
    UART_init();
    UART_printf("\n=== TEST: STRESS & PREEMPTION ===\n");

    static PTL_TaskConfig_t t[] = {
        /* Name, Period, Deadline, Priority, Stack, Func, Arg */
        /* LOW: Priority 1 */
        { "Low",  pdMS_TO_TICKS(500), pdMS_TO_TICKS(500), 1, 256, Job_LowPrio, NULL },
        /* HIGH: Priority 2 (Must interrupt Low) */
        { "High", pdMS_TO_TICKS(50),  pdMS_TO_TICKS(50),  2, 256, Job_HighPrio, NULL },
        /* CHECKER: Priority 3 (Checks results) */
        { "Judge",pdMS_TO_TICKS(100), pdMS_TO_TICKS(100), 3, 256, Job_Check, NULL }
    };
    
    static PTL_GlobalConfig_t c = { PTL_POLICY_SKIP, pdTRUE, 3 };

    PTL_Init(&c, t, 3);
    PTL_Start();
    return 0;
}