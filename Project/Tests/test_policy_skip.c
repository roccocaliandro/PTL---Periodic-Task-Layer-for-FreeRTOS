/* Project/Tests/test_policy_skip.c */
#include "ptl.h"
#include "ptl_trace.h"
#include "uart.h"

void Job_Miss(void *p) {
    (void)p;
    /* Static variable keeps value between runs */
    static int run_count = 0;
    
    run_count++;

    if (run_count == 1) {
        /* --- RUN 1: COMMIT THE CRIME --- */
        UART_printf("[TEST] Run 1: Sleeping for 60ms (Deadline 50ms)...\n");
        /* This will take 60ms. When we return, the Wrapper will mark a MISS. */
        vTaskDelay(pdMS_TO_TICKS(60)); 
    }
    else if (run_count == 2) {
        /* --- RUN 2: CHECK THE SCOREBOARD --- */
        PTL_TraceStats_t stats;
        PTL_GetTraceStatistics(&stats);

        UART_printf("[TEST] Run 2: Checking stats...\n");

        if (stats.ulDeadlineMisses > 0) {
            UART_printf("[PASS] Deadline Miss Detected.\n");
        } else {
            /* If this fails, Member 2's Wrapper is not checking deadlines correctly */
            UART_printf("[FAIL] Stats still show 0 misses!\n");
        }
        
        /* Stop the test */
        vTaskSuspend(NULL);
    }
}

int main(void) {
    UART_init();
    UART_printf("\n=== TEST: DEADLINE MISS (MULTI-RUN) ===\n");

    static PTL_TaskConfig_t t[] = {
        /* Run frequently (every 100ms) so we get to Run 2 quickly */
        { "LateTask", pdMS_TO_TICKS(100), pdMS_TO_TICKS(50), 1, 256, Job_Miss, NULL }
    };
    
    static PTL_GlobalConfig_t c = { PTL_POLICY_SKIP, pdTRUE, 1 };

    PTL_Init(&c, t, 1);
    PTL_Start();
    return 0;
}