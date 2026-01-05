#ifndef PTL_H
#define PTL_H

#include "FreeRTOS.h"
#include "task.h"

#ifdef __cplusplus
extern "C" {
#endif

// CONSTANTS
// #define PTL_MAX_TASKS           8 (not really useful)
#define PTL_TASK_NAME_MAX_LEN   configMAX_TASK_NAME_LEN

// overrun policy (global)
typedef enum {
    PTL_POLICY_SKIP,
    PTL_POLICY_KILL,
    PTL_POLICY_CATCH_UP
} PTL_OverrunPolicy_t;

// GLOBAL congiguration structure

typedef struct {
    PTL_OverrunPolicy_t     eOverrunPolicy;     /* Global policy for all tasks */
    BaseType_t              xTracingEnabled;    /* pdTRUE to enable tracing */
    UBaseType_t             uxMaxTasks;         /* Maximum number of tasks */
} PTL_GlobalConfig_t;

/* 
typedef struct {
    PTL_OverrunPolicy_t     ePolicy;           
    BaseType_t              xTraceEnabled;     
    UBaseType_t             uxMaxTasks;        
    const PTL_TaskConfig_t* pxTasks;          
    UBaseType_t             uxNumTasks;         
} PTL_SchedulerConfig_t;
 */

// user driven configuration (per task)
typedef struct {
    const char*             pcName;
    TickType_t              xPeriod;
    TickType_t              xDeadline;
    UBaseType_t             uxPriority;
    configSTACK_DEPTH_TYPE  usStackDepth;
    void                    (*pvEntryFunction)(void*);
    void*                   pvParameters;
} PTL_TaskConfig_t;

// INTERNAL TASK OBJECT (runtime state)

typedef struct {
    PTL_TaskConfig_t        xConfig;
    TaskHandle_t            xTaskHandle;
    TickType_t              xNextReleaseTime;
    TickType_t              xCurrentReleaseTime;
    volatile BaseType_t     xIsActive;
    volatile BaseType_t     xDeadlineMissed;
    uint32_t                ulJobsCompleted;
    uint32_t                ulDeadlineMisses;
    uint32_t                ulOverrunCount;
} PTL_TaskObj_t;

// API (public)

// BaseType_t PTL_Init(const PTL_TaskConfig_t* pxTaskConfigs, UBaseType_t uxTaskCount);
// BaseType_t PTL_Init(const PTL_SchedulerConfig_t* pxConfig);
BaseType_t PTL_Start(void);
void PTL_GetTaskStats(UBaseType_t uxTaskIndex, uint32_t* pulJobs, 
                      uint32_t* pulMisses, uint32_t* pulOverruns);
PTL_TaskObj_t* PTL_GetTaskList(UBaseType_t* puxCount);
BaseType_t PTL_IsTracingEnabled(void);
PTL_OverrunPolicy_t PTL_GetPolicy(void);
#ifdef __cplusplus
}
#endif

#endif /* PTL_H */