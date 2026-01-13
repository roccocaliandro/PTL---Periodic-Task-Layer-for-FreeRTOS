/**
 * @file    ptl_scheduler.c
 * @brief   PTL Supervisor & Dispatcher Implementation
 * @author  Member 1 (Bartolini Riccardo) (Group 38)
 */

#include "ptl.h"
#include "ptl_trace.h"
#include "ptl_events.h"
#include "uart.h"

/* * The Supervisor runs at the absolute highest priority to ensure 
 * strict timing enforcement over all other tasks.
 */
#define PTL_SUPERVISOR_PRIORITY   ( configMAX_PRIORITIES - 1 )

/* Stack size for the supervisor */
#define PTL_SUPERVISOR_STACK      ( configMINIMAL_STACK_SIZE * 2 )

/* Required for KILL policy regeneration */
extern void prvPTL_GenericWrapper(void* pvParameters); 


static void prvPTL_SupervisorTask(void* pvParameters);
static void prvApplyPolicy_Kill(PTL_TaskObj_t* pxTask);


/**
 * Starts the High-Priority Supervisor Task.
 * Called by PTL_Start() in ptl_wrapper.c
 */
BaseType_t PTL_Scheduler_Start(void)
{
    BaseType_t xReturn;

    UART_printf("[SCHEDULER] Creating Supervisor Task...\n");

    xReturn = xTaskCreate(
        prvPTL_SupervisorTask,      
        "PTL_Sup",                  
        PTL_SUPERVISOR_STACK,       
        NULL,                       
        PTL_SUPERVISOR_PRIORITY,    
        NULL                        
    );

    if (xReturn == pdPASS)
    {
        /* Start the FreeRTOS Scheduler (blocking call) */
        vTaskStartScheduler();
    }

    return xReturn;
}

/* Placeholder*/
static void prvPTL_SupervisorTask(void* pvParameters)
{
    (void) pvParameters;
    PTL_TaskObj_t* pxTaskList;
    UBaseType_t uxTaskCount;
    TickType_t xNow;

    /* Initialize timing with current tick */
    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xFrequency = 1;

    pxTaskList = PTL_GetTaskList(&uxTaskCount);
    char pcDebugBuf[64];

    UART_printf(pcDebugBuf);

    for(;;)
    {  
       vTaskDelayUntil(&xLastWakeTime, xFrequency);
       xNow = xTaskGetTickCount();

       
         /* Check all registered periodic tasks */
        for (UBaseType_t i = 0; i < uxTaskCount; i++)
        {
            PTL_TaskObj_t* pxTask = &pxTaskList[i];

            /* Check if it's time to release this task */
            if (xNow >= pxTask->xNextReleaseTime)
            {
                if (pxTask->xIsActive == pdTRUE)
                {
                    switch (pxTask->xConfig.eOverrunPolicy)
                    {
                        case PTL_POLICY_SKIP:
                            pxTask->ulOverrunSkips++;
                            PTL_LogEvent(pxTask->xConfig.pcName, PTL_EVENT_DEADLINE_MISS, xNow);
                            
                            /* Advance deadline/release to next period without firing */
                            pxTask->xNextReleaseTime += pxTask->xConfig.xPeriod;
                            break;

                        case PTL_POLICY_CATCH_UP:
                            pxTask->ulDeadlineMisses++; 
                            PTL_LogEvent(pxTask->xConfig.pcName, PTL_EVENT_DEADLINE_MISS, xNow);

                            /* Release effectively queues the next run */
                            pxTask->xCurrentReleaseTime = pxTask->xNextReleaseTime;
                            pxTask->xNextReleaseTime += pxTask->xConfig.xPeriod;
                            
                            /* Signal the task (buffered) */
                            xTaskNotifyGive(pxTask->xTaskHandle);
                            break;

                        case PTL_POLICY_KILL:
                             PTL_LogEvent(pxTask->xConfig.pcName, PTL_EVENT_DEADLINE_MISS, xNow);
                             
                             /* Execute the Kill & Restart Sequence */
                             prvApplyPolicy_Kill(pxTask);

                             /* Now Release the new job */
                             pxTask->xCurrentReleaseTime = pxTask->xNextReleaseTime;
                             pxTask->xNextReleaseTime += pxTask->xConfig.xPeriod;
                             pxTask->xIsActive = pdFALSE; 
                             
                             xTaskNotifyGive(pxTask->xTaskHandle);
                            break;
                    }
                } else
                {
                    /* Update current release timestamp for deadline checking */
                    pxTask->xCurrentReleaseTime = pxTask->xNextReleaseTime;
                    
                    /* Schedule next release */
                    pxTask->xNextReleaseTime += pxTask->xConfig.xPeriod;

                    /* Wake up the task */
                    xTaskNotifyGive(pxTask->xTaskHandle);
                }
            }
        }
    }
}

static void prvApplyPolicy_Kill(PTL_TaskObj_t* pxTask)
{
    /* Delete the running task */
    vTaskDelete(pxTask->xTaskHandle);

    /* Re-create the task using the stored configuration */
    BaseType_t xResult = xTaskCreate(
        prvPTL_GenericWrapper,          
        pxTask->xConfig.pcName,
        pxTask->xConfig.usStackDepth,
        (void*)pxTask,                  
        pxTask->xConfig.uxPriority,
        &pxTask->xTaskHandle            
    );

    if (xResult != pdPASS)
    {
        UART_printf("[SCHEDULER] FATAL: Failed to resurrect task!\n");
    }
}