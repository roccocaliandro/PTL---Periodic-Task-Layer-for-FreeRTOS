/* Project/Tests/test_policy_catchup.c */
#include "ptl.h"
#include "ptl_trace.h"
#include "uart.h"
#include <stdio.h> /* Required for snprintf */

void Job_CatchUp(void *p) {
    (void)p;
    static int runs = 0;
    runs++;

    /* Capture the time right now */
    TickType_t now = xTaskGetTickCount();

    if (runs == 1) {
        UART_printf("[TEST] Run 1: Started at 0ms. Blocking for 150ms...\n");
        /* Period is 100ms. We sleep for 150ms.
         * We finish at T=150ms.
         * The activation at T=100ms is "pending".
         */
        vTaskDelay(pdMS_TO_TICKS(150)); 
    }
    else if (runs == 2) {
        /* Format the timestamp into a string buffer */
        char msg[64];
        snprintf(msg, sizeof(msg), "[TEST] Run 2: Started at %u ticks.\n", (unsigned int)now);
        UART_printf(msg);

        /* CHECK:
         * If Policy is SKIP, we would start at 200 ticks.
         * If Policy is CATCH_UP, we should start immediately after Run 1 (approx 150 ticks).
         * We set a threshold: If we started BEFORE 190 ticks, Catch-Up worked.
         */
        if (now < pdMS_TO_TICKS(190)) {
            UART_printf("[PASS] Task caught up! Started immediately after Run 1.\n");
        } else {
            UART_printf("[FAIL] Task waited for next period (SKIP behavior detected).\n");
        }

        /* End Test */
        vTaskSuspend(NULL);
    }
}

int main(void) {
    UART_init();
    UART_printf("\n=== TEST: CATCH-UP POLICY CHECK ===\n");

    static PTL_TaskConfig_t t[] = {
        /* Period 100ms */
        { "Worker", pdMS_TO_TICKS(100), pdMS_TO_TICKS(100), 1, 256, Job_CatchUp, NULL }
    };
    
    /* CRITICAL: Set Policy to CATCH_UP */
    static PTL_GlobalConfig_t c = { PTL_POLICY_CATCH_UP, pdTRUE, 1 };

    PTL_Init(&c, t, 1);
    PTL_Start();
    return 0;
}