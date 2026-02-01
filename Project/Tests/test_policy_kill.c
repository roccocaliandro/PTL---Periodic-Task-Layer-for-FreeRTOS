/* Project/Tests/test_policy_kill.c */
#include "ptl.h"
#include "ptl_trace.h"
#include "uart.h"

void Job_Victim(void *p) {
    (void)p;
    static int runs = 0;
    runs++;
    
    if (runs == 1) {
        UART_printf("[TEST] Run 1: Blocking for 150ms (Period 100ms)...\n");
        UART_printf("[TEST] I should be KILLED by the Supervisor mid-sleep.\n");
        
        /* * Force Overrun:
         * We delay 150ms. The Period is 100ms.
         * The Supervisor (Member 1) wakes up at T=100ms.
         * It sees we are still 'Running' (Blocked).
         * It MUST delete us and restart us.
         */
        vTaskDelay(pdMS_TO_TICKS(150));
        
        /* !!! IF THIS LINE PRINTS, THE KILL FAILED !!! */
        UART_printf("[FAIL] I survived! The Supervisor failed to kill me.\n");
    }
    else {
        /* * Run 2 (Reincarnation):
         * If we are here, it means Run 1 was terminated and we started over.
         * We check the stats to confirm the system recorded the event.
         */
        PTL_TraceStats_t stats;
        PTL_GetTraceStatistics(&stats);
        
        UART_printf("[TEST] Run 2: Checking stats...\n");
        
        /* Member 3 records Kills/Policy Enforcements in ulOverrunCount */
        if (stats.ulOverrunCount > 0) {
            UART_printf("[PASS] Kill/Overrun Event Detected.\n");
        } else {
            UART_printf("[FAIL] No Overrun recorded (Count=0).\n");
        }
        
        /* End Test */
        vTaskSuspend(NULL);
    }
}

int main(void) {
    UART_init();
    UART_printf("\n=== TEST: KILL POLICY CHECK ===\n");

    static PTL_TaskConfig_t t[] = {
        /* Name, Period=100ms, Deadline=100ms */
        { "Victim", pdMS_TO_TICKS(100), pdMS_TO_TICKS(100), 1, 256, Job_Victim, NULL }
    };
    
    /* CRITICAL: Set Policy to KILL */
    static PTL_GlobalConfig_t c = { PTL_POLICY_KILL, pdTRUE, 1 };

    PTL_Init(&c, t, 1);
    PTL_Start();
    return 0;
}