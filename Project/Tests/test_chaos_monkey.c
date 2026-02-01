/* Project/Tests/test_chaos_monkey.c */
#include "ptl.h"
#include "ptl_trace.h"
#include "uart.h"
#include <stdio.h>

/* Trackers */
volatile int g_SurvivorCount = 0;
volatile int g_VictimKills = 0;

/* --- CALIBRATION FREE DELAY --- */
/* We use vTaskDelay for "Good" behavior and loops for "Bad" behavior */
void Burn_Time_ms(int ms) {
    volatile int i, j;
    for(i=0; i<ms; i++) for(j=0; j<250000; j++) __asm("nop");
}

/* --- TASK 1: THE SURVIVOR (Critical) --- */
void Job_Survivor(void *p) {
    (void)p;
    /* Light work. Must never be disturbed. */
    Burn_Time_ms(5); 
    g_SurvivorCount++;
}

/* --- TASK 2: THE VICTIM (Always Dies) --- */
void Job_Victim(void *p) {
    (void)p;
    static int entry_count = 0;
    entry_count++;
    
    if (entry_count == 1) {
        /* Run 1: Behave nicely */
        vTaskDelay(pdMS_TO_TICKS(50));
    } else {
        /* Run 2+: GO ROGUE */
        /* Period is 100ms. We burn 150ms. 
           The Supervisor SHOULD kill us around 100ms. */
        Burn_Time_ms(150); 
        
        /* If we reach here, we survived (BAD) */
        UART_printf("[FAIL] Victim was NOT killed!\n");
    }
}

/* --- TASK 3: THE FLAKY ONE (Random) --- */
void Job_Flaky(void *p) {
    (void)p;
    static int toggle = 0;
    toggle = !toggle;
    
    if (toggle) {
        /* Pass */
        vTaskDelay(pdMS_TO_TICKS(50));
    } else {
        /* Fail (Burn 150ms on a 100ms period) */
        Burn_Time_ms(150);
    }
}

/* --- SUPERVISOR --- */
void Job_Check(void *p) {
    (void)p;
    static int checks = 0;
    checks++;

    /* Run for about 2 seconds (4 checks) */
    if (checks >= 4) {
        PTL_TraceStats_t stats;
        PTL_GetTraceStatistics(&stats);
        
        UART_printf("\n=== CHAOS TEST REPORT ===\n");
        char msg[64];
        snprintf(msg, sizeof(msg), "Survivor Runs: %d (Expected >30)\n", g_SurvivorCount);
        UART_printf(msg);
        snprintf(msg, sizeof(msg), "Total Kills: %u\n", (unsigned int)stats.ulOverrunCount);
        UART_printf(msg);

        /* CRITERIA:
         * 1. Survivor ran frequently (didn't get stuck waiting for zombies).
         * 2. Kills happened (Supervisor is doing its job).
         * 3. System didn't crash (Hard Fault).
         */
        if (g_SurvivorCount > 30 && stats.ulOverrunCount > 2) {
            UART_printf("[PASS] System stable under heavy Kill/Restart load.\n");
        } else {
            UART_printf("[FAIL] System instability detected.\n");
        }
        vTaskSuspend(NULL);
    }
}

int main(void) {
    UART_init();
    UART_printf("\n=== TEST: CHAOS MONKEY (STABILITY) ===\n");
    
    static PTL_TaskConfig_t t[] = {
        /* Name, Period, Deadline, Prio, Stack, Func, Arg */
        { "Survivor", pdMS_TO_TICKS(50),  pdMS_TO_TICKS(50),  3, 256, Job_Survivor, NULL },
        { "Victim",   pdMS_TO_TICKS(100), pdMS_TO_TICKS(100), 2, 256, Job_Victim,   NULL },
        { "Flaky",    pdMS_TO_TICKS(100), pdMS_TO_TICKS(100), 1, 256, Job_Flaky,    NULL },
        { "Check",    pdMS_TO_TICKS(500), pdMS_TO_TICKS(500), 4, 256, Job_Check,    NULL }
    };
    
    /* GLOBAL POLICY: KILL (The most dangerous one) */
    static PTL_GlobalConfig_t c = { PTL_POLICY_KILL, pdTRUE, 4 };

    PTL_Init(&c, t, 4);
    PTL_Start();
    return 0;
}