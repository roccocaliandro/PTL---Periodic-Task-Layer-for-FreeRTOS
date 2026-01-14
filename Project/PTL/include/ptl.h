/**
 * @file    ptl.h
 * @brief   Periodic Task Layer - API and Data Structures
 * @author  Rocks (Group 38)
 */

#ifndef PTL_H
#define PTL_H

#include "FreeRTOS.h"
#include "task.h"

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================
 * CONSTANTS
 *===========================================================================*/
#define PTL_MAX_TASKS           8
#define PTL_TASK_NAME_MAX_LEN   configMAX_TASK_NAME_LEN

/*============================================================================
 * OVERRUN POLICY
 *===========================================================================*/
typedef enum {
    PTL_POLICY_SKIP,
    PTL_POLICY_KILL,
    PTL_POLICY_CATCH_UP
} PTL_OverrunPolicy_t;

/*============================================================================
 * 1.1 USER CONFIGURATION STRUCTURE
 *===========================================================================*/
typedef struct {
    const char*             pcName;
    TickType_t              xPeriod;
    TickType_t              xDeadline;
    UBaseType_t             uxPriority;
    configSTACK_DEPTH_TYPE  usStackDepth;
    void                    (*pvEntryFunction)(void*);
    void*                   pvParameters;
    PTL_OverrunPolicy_t     eOverrunPolicy;
} PTL_TaskConfig_t;

/*============================================================================
 * 1.2 INTERNAL TASK OBJECT
 *===========================================================================*/
typedef struct {
    PTL_TaskConfig_t        xConfig;
    TaskHandle_t            xTaskHandle;
    TickType_t              xNextReleaseTime;
    TickType_t              xCurrentReleaseTime;
    volatile BaseType_t     xIsActive;
    volatile BaseType_t     xDeadlineMissed;
    uint32_t                ulJobsCompleted;
    uint32_t                ulDeadlineMisses;
    uint32_t                ulOverrunSkips;
} PTL_TaskObj_t;

/*============================================================================
 * 2.PUBLIC API
 *===========================================================================*/
BaseType_t PTL_Init(const PTL_TaskConfig_t* pxTaskConfigs, UBaseType_t uxTaskCount);
BaseType_t PTL_Start(void);
void PTL_GetTaskStats(UBaseType_t uxTaskIndex, uint32_t* pulJobs, 
                      uint32_t* pulMisses, uint32_t* pulSkips);
PTL_TaskObj_t* PTL_GetTaskList(UBaseType_t* puxCount);

void prvPTL_GenericWrapper(void* pvParameters);
BaseType_t PTL_Scheduler_Start(void);

#ifdef __cplusplus
}
#endif

#endif /* PTL_H */