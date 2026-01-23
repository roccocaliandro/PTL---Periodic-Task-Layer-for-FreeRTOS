#include "ptl.h"
#include "uart.h"
#include "task.h"
#include <stdio.h>

/* --- 1. Helper: CPU Burner --- */
void Test_Burn(int ms) {
    volatile int i, j;
    /* Adjust this 500000 multiplier for your QEMU speed */
    for(i = 0; i < ms; i++) {
        for(j = 0; j < 500000; j++) { __asm("nop"); }
    }
}

/* =========================================================================
 * SCENARIO A: DEADLINE MISS CHECK
 * Expectation: Task runs 5 times, burns too much time -> Should have 5 MISSES.
 * ========================================================================= */
void Job_Check_Misses(void *p) {
    /* We assume this is Task Index 0 */
    UBaseType_t my_index = 0; 
    static int count = 0;
    
    UART_printf("[Test] Job Running...\n");
    
    /* 1. Force a miss (Burn 60ms when Deadline is 50ms) */
    Test_Burn(60); 

    count++;
    
    /* 2. Check results after 5 iterations */
    if (count >= 5) {
        uint32_t jobs, misses, overruns;
        
        /* Retrieve stats from Member 2's Wrapper */
        PTL_GetTaskStats(my_index, &jobs, &misses, &overruns);
        
        UART_printf("\n--- SELF-CHECK REPORT ---\n");
        
        /* 3. Assertions */
        if (misses == 5) {
            UART_printf("[PASS] Expected 5 Misses, Got 5.\n");
        } else {
            char buf[64];
            snprintf(buf, sizeof(buf), "[FAIL] Expected 5 Misses, Got %u!\n", (unsigned int)misses);
            UART_printf(buf);
        }
        
        /* Stop Test */
        UART_printf("-------------------------\n");
        vTaskSuspend(NULL);
    }
}

void Run_AutoCheck_Deadline(void) {
    static PTL_TaskConfig_t t[] = {
        /* Period 100ms, Deadline 50ms, Name "TestMiss" */
        { "TestMiss", pdMS_TO_TICKS(100), pdMS_TO_TICKS(50), 1, 256, Job_Check_Misses, NULL }
    };
    
    /* Set Policy to SKIP so we just count misses without killing the task */
    static PTL_GlobalConfig_t conf = {
        .eOverrunPolicy = PTL_POLICY_SKIP,
        .xTracingEnabled = pdTRUE,
        .uxMaxTasks = 1
    };

    UART_printf("\n=== AUTO-TEST: DEADLINE MISS ===\n");
    PTL_Init(&conf, t, 1);
    PTL_Start();
}


/* =========================================================================
 * SCENARIO B: KILL POLICY CHECK
 * Expectation: Task overruns. Policy is KILL. 
 * Should have 'Overruns' (Kills) > 0.
 * ========================================================================= */
void Job_Check_Kill(void *p) {
    UBaseType_t my_index = 0;
    static int count = 0;
    
    UART_printf("[Test] Job Running (I will be killed)...\n");
    
    /* Force overrun: Period is 50ms, we burn 60ms. */
    Test_Burn(60);

    /* NOTE: If KILLED, we might never reach this line in the *same* instance.
     * But the task is re-created. The static 'count' might reset unless 
     * we store it globally. 
     * However, Member 2's PTL_TaskObj_t keeps the 'ulOverrunKills' persistent 
     * in the system array, even if the task handle changes.
     */
     
    /* Let's verify stats from a safe checking point. 
     * Since we might be killed mid-execution, self-checking inside the 
     * killer task is tricky. 
     * Instead, we just print stats every time we manage to finish.
     */
     
    uint32_t jobs, misses, kills;
    PTL_GetTaskStats(my_index, &jobs, &misses, &kills);
    
    if (kills > 0) {
        UART_printf("[PASS] System registered a KILL event.\n");
        /* Suspend self to end test */
        vTaskSuspend(NULL);
    }
}

void Run_AutoCheck_Kill(void) {
    static PTL_TaskConfig_t t[] = {
        { "TestKill", pdMS_TO_TICKS(50), pdMS_TO_TICKS(50), 1, 256, Job_Check_Kill, NULL }
    };
    
    static PTL_GlobalConfig_t conf = {
        .eOverrunPolicy = PTL_POLICY_KILL, /* <--- Testing THIS */
        .xTracingEnabled = pdTRUE,
        .uxMaxTasks = 1
    };

    UART_printf("\n=== AUTO-TEST: KILL POLICY ===\n");
    PTL_Init(&conf, t, 1);
    PTL_Start();
}