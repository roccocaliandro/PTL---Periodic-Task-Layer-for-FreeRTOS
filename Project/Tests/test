/* Project/Tests/test_burst_sync.c */
#include "ptl.h"
#include "ptl_trace.h"
#include "uart.h"
#include <stdio.h>

/* Global Log to record execution order */
volatile int g_ExecLog[3];
volatile int g_LogIdx = 0;

void Record_Execution(int id) {
    if (g_LogIdx < 3) {
        g_ExecLog[g_LogIdx] = id;
        g_LogIdx++;
    }
}

/* --- THE JOBS --- */
/* Each task just records its ID and stops */

void Job_High(void *p) {
    (void)p;
    UART_printf("[HIGH] Running (Prio 3)\n");
    Record_Execution(3);
    vTaskSuspend(NULL);
}

void Job_Med(void *p) {
    (void)p;
    UART_printf("[MED]  Running (Prio 2)\n");
    Record_Execution(2);
    vTaskSuspend(NULL);
}

void Job_Low(void *p) {
    (void)p;
    UART_printf("[LOW]  Running (Prio 1)\n");
    Record_Execution(1);
    vTaskSuspend(NULL);
}

/* --- THE JUDGE --- */
/* Runs last (Priority 0 or just after delay) to check the log */
void Job_Check(void *p) {
    (void)p;
    
    /* Wait a bit to ensure everyone ran */
    vTaskDelay(pdMS_TO_TICKS(100));

    UART_printf("\n=== CHECKING EXECUTION ORDER ===\n");
    
    char msg[64];
    snprintf(msg, sizeof(msg), "Log: [%d, %d, %d]\n", g_ExecLog[0], g_ExecLog[1], g_ExecLog[2]);
    UART_printf(msg);

    /* EXPECTED: [3, 2, 1] */
    if (g_ExecLog[0] == 3 && g_ExecLog[1] == 2 && g_ExecLog[2] == 1) {
        UART_printf("[PASS] Strict Priority Order Respected.\n");
    } else {
        UART_printf("[FAIL] Order Violation! (Expected 3 -> 2 -> 1)\n");
    }
    
    vTaskSuspend(NULL);
}

int main(void) {
    UART_init();
    UART_printf("\n=== TEST: BURST MODE (SYNCHRONOUS RELEASE) ===\n");

    static PTL_TaskConfig_t t[] = {
        /* All release at t=0. Order depends entirely on Priority. */
        { "Low",  pdMS_TO_TICKS(500), pdMS_TO_TICKS(500), 1, 256, Job_Low, NULL },
        { "Med",  pdMS_TO_TICKS(500), pdMS_TO_TICKS(500), 2, 256, Job_Med, NULL },
        { "High", pdMS_TO_TICKS(500), pdMS_TO_TICKS(500), 3, 256, Job_High, NULL },
        
        /* Check logic runs at Prio 4 to output results after startup */
        { "Chk",  pdMS_TO_TICKS(500), pdMS_TO_TICKS(500), 4, 256, Job_Check, NULL }
    };
    
    static PTL_GlobalConfig_t c = { PTL_POLICY_SKIP, pdTRUE, 4 };

    PTL_Init(&c, t, 4);
    PTL_Start();
    return 0;
}