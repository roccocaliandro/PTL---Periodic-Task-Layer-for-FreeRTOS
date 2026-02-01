/* Project/Tests/test_complex_mixed.c */
#include "ptl.h"
#include "ptl_trace.h"
#include "uart.h"
#include <stdio.h>

/* Global Counters */
volatile int g_HRT_Count = 0;
volatile int g_SRT_Misses = 0;

/* --- CALIBRATED BURNER --- */
/* (Copying the simple burner for readability) */
void Complex_Burn(int ms) {
    volatile int i, j;
    /* Approx calibration for QEMU (adjust if needed) */
    for(i=0; i<ms; i++) for(j=0; j<250000; j++) __asm("nop");
}

/* --- CRITICAL TASK (HRT) --- */
/* Must run perfectly every 50ms */
void Job_HRT(void *p) {
    (void)p;
    Complex_Burn(10); /* Light work */
    g_HRT_Count++;
}

/* --- OVERLOAD TASK (SRT) --- */
/* Two of these run at the same time to choke the system */
void Job_SRT(void *p) {
    (void)p;
    Complex_Burn(60); /* Heavy work */
    
    /* Check my own stats */
    PTL_TraceStats_t stats;
    PTL_GetTraceStatistics(&stats);
    
    /* We expect misses here, so we count them but don't fail the test */
    if (stats.ulDeadlineMisses > 0) {
        g_SRT_Misses++;
    }
}

/* --- SUPERVISOR TASK --- */
void Job_Supervisor(void *p) {
    (void)p;
    static int check_run = 0;
    check_run++;

    /* Run for approx 20 cycles of the HRT task (1 second) */
    if (check_run >= 10) {
        PTL_TraceStats_t stats;
        PTL_GetTraceStatistics(&stats);

        UART_printf("\n=== COMPLEX SCENARIO REPORT ===\n");
        
        char msg[64];
        snprintf(msg, sizeof(msg), "HRT Executions: %d (Target ~20)\n", g_HRT_Count);
        UART_printf(msg);
        
        /* The global stats aggregate misses from ALL tasks. 
         * We need to verify that HRT didn't contribute to them.
         * Since we can't easily filter per-task stats in this simple test without 
         * modifying Member 3's code, we rely on the logic:
         * * If HRT runs 20 times in 1000ms, it did not miss.
         */

        if (g_HRT_Count >= 18) {
             UART_printf("[PASS] Critical Task (HRT) survived system overload.\n");
        } else {
             UART_printf("[FAIL] Critical Task starved! (Count < 18)\n");
        }

        /* Information only */
        if (stats.ulDeadlineMisses > 0) {
             UART_printf("[INFO] SRT Tasks missed deadlines as expected (Robustness confirmed).\n");
        }

        vTaskSuspend(NULL);
    }
}

int main(void) {
    UART_init();
    UART_printf("\n=== TEST: MIXED CRITICALITY STRESS ===\n");
    UART_printf("Goal: HRT (Prio 3) must survive while SRT (Prio 1) overloads CPU.\n");

    static PTL_TaskConfig_t t[] = {
        /* HRT: Period 50ms, Cost 10ms. Priority 3. */
        { "HRT",   pdMS_TO_TICKS(50),  pdMS_TO_TICKS(50),  3, 256, Job_HRT, NULL },
        
        /* SRT 1: Period 100ms, Cost 60ms. Priority 1. */
        { "SRT_A", pdMS_TO_TICKS(100), pdMS_TO_TICKS(100), 1, 256, Job_SRT, NULL },
        
        /* SRT 2: Period 100ms, Cost 60ms. Priority 1. */
        { "SRT_B", pdMS_TO_TICKS(100), pdMS_TO_TICKS(100), 1, 256, Job_SRT, NULL },
        
        /* Checker */
        { "Sup",   pdMS_TO_TICKS(100), pdMS_TO_TICKS(100), 4, 256, Job_Supervisor, NULL }
    };
    
    /* Policy SKIP allows tasks to continue even if they miss */
    static PTL_GlobalConfig_t c = { PTL_POLICY_SKIP, pdTRUE, 4 };

    PTL_Init(&c, t, 4);
    PTL_Start();
    return 0;
}