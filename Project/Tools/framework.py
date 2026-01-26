"""
@file: framework.py
@brief: Configuration file generator for project tools.
This script generates configuration files based on predefined templates
and user inputs.
@version: 2.0
@date: 2026-01-26
@author: Member 4 (Davide)

"""
import os
import math

# --- PREDEFINED TEST SCENARIOS ---
# These must match the function names in your Project/Tests/test_scenarios.c
TEST_SCENARIOS = [
    {"name": "Force Deadline Miss",  "func": "Run_Scenario_DeadlineMiss"},
    {"name": "Kill Policy Check",    "func": "Run_AutoCheck_Kill"},
    {"name": "Catch-Up Policy Check","func": "Run_AutoCheck_CatchUp"}, # Ensure this exists in C if you select it
]

# ==========================================
# 1. INPUTS & MENUS
# ==========================================
def main_menu():
    print("\n=======================================")
    print("      PTL FRAMEWORK CONSOLE (Mem 4)    ")
    print("=======================================")
    print("1. [Configure] Define Custom Tasks")
    print("2. [Verify]    Run Predefined Test Scenario")
    
    choice = input("Select Mode (1-2): ").strip()
    return choice


# ==========================================
# 2. TEST SCENARIO SELECTION
# ==========================================

def select_test_scenario():
    print("\n--- Available Test Scenarios ---")
    for i, test in enumerate(TEST_SCENARIOS):
        print(f"[{i+1}] {test['name']}")
    
    try:
        sel = int(input("Select Test: ").strip()) - 1
        if 0 <= sel < len(TEST_SCENARIOS):
            return TEST_SCENARIOS[sel]
    except ValueError:
        pass
    print("[ERROR] Invalid selection.")
    return None

# ==========================================
# 3. USER INPUT HANDLING
# ==========================================

def get_user_inputs():
    """
    Interactively gathers configuration data from the user.
    
    Returns:
        dict: A dictionary containing:
            - 'global_policy': The C-enum string for the system-wide overrun policy.
            - 'tasks': A list of dictionaries, where each dict is a task's config.
    """
    print("\n=== PTL CONFIGURATION FRAMEWORK ===")
    config = {}

    # =========================================================================
    # 1. GLOBAL SETTINGS
    # =========================================================================
    # According to ptl.h, the Overrun Policy is part of PTL_GlobalConfig_t.
    # It applies to the whole system, not individual tasks.
    print("\n[Global Configuration]")
    print("Select Default Overrun Policy: [1] SKIP, [2] KILL, [3] CATCH_UP")
    
    # MAPPING: Convert user's simple input ("1") to the actual C enum string ("PTL_POLICY_SKIP")
    # defined in ptl.h. This string will be written directly into main.c.
    p_map = {'1': "PTL_POLICY_SKIP", '2': "PTL_POLICY_KILL", '3': "PTL_POLICY_CATCH_UP"}
    
    g_choice = input("Enter choice (1-3): ").strip()
    
    # VALIDATION: If the user enters garbage or presses Enter, default to SKIP (safest option).
    # 'get' returns the value for the key, or the second argument if key is missing.
    global_policy = p_map.get(g_choice, "PTL_POLICY_SKIP")
    print(f"-> Global Policy set to: {global_policy}")

    # =========================================================================
    # 2. TASK DEFINITIONS
    # =========================================================================
    print("\n[Define Tasks]")
    print("Enter the parameters for each task. Type 'done' as the name to finish.")
    
    tasks = []
    num_tasks = 0
    
    while True:
        print(f"\n--- Task #{num_tasks + 1} ---")
        
        # 2.1 Task Name
        # Used for the C function name (Job_Name) and UART logging string.
        task_name = input(f"  Name (or 'done'): ").strip()
        
        # STOP CONDITION: User types 'done'
        if task_name.lower() == 'done':
            if not tasks:
                print("  [ERROR] You must define at least one task before finishing.")
                continue
            break # Exit the loop
            
        # AUTO-NAMING: If user presses Enter, give it a default name like "Task_1"
        if not task_name: 
            task_name = f"Task_{num_tasks + 1}"

        try:
            # 2.2 Timing Parameters (Crucial for Analysis)
            # Period (T): How often the task arrives.
            period = int(input(f"  Period (ms): ").strip())
            
            # WCET (C): "Worst Case Execution Time". How long the CPU is busy.
            wcet = int(input(f"  WCET (ms): ").strip())
            
            # 2.3 Deadline (D)
            # By default in RTS, Deadline equals Period (Implicit Deadline).
            # We allow the user to shorten it (Constrained Deadline).
            dl_in = input(f"  Deadline (Press Enter for {period}ms): ").strip()
            deadline = int(dl_in) if dl_in else period
            
            # 2.4 Priority (P)
            # In FreeRTOS, Higher Number = Higher Priority.
            # We default to 1 so the task runs above Idle (Priority 0).
            prio_in = input(f"  Priority (1-5): ").strip()
            priority = int(prio_in) if prio_in else 1

            # Note: We do NOT ask for "Policy" here anymore because ptl.h 
            # defines policy as a Global setting, not a per-task setting.
            
            # 2.5 Store Task Data
            # Append this task's dictionary to our list.
            tasks.append({
                "name": task_name,
                "period": period,
                "wcet": wcet,
                "deadline": deadline,
                "priority": priority
            })
            num_tasks += 1

        except ValueError:
            # ERROR HANDLING: Catches cases where user types text instead of numbers.
            print("  [ERROR] Invalid input. Please enter integer numbers for time/priority.")

    # =========================================================================
    # 3. FINALIZE CONFIG
    # =========================================================================
    # Pack everything into the config dictionary to return to main.
    config['tasks'] = tasks
    
    # CRITICAL: We must save the global policy string here so 'generate_c_code' 
    # can access it later to write the 'PTL_GlobalConfig_t' struct.
    config['global_policy'] = global_policy 
    
    return config

# ==========================================
# 2. ANALYSIS & SIMULATION (Updated)
# ==========================================
def perform_analysis(cfg):
    tasks = cfg['tasks']
    print(f"\n=== Schedulability Report ({len(tasks)} tasks) ===")
    
    # 2.1 Calculate Cycles
    periods = [t['period'] for t in tasks]
    
    # Calculate GCD (Minor Cycle)
    minor_cycle = periods[0]
    for p in periods[1:]:
        minor_cycle = math.gcd(minor_cycle, p)
        
    # Calculate LCM (Major Cycle / Hyperperiod)
    major_cycle = periods[0]
    for p in periods[1:]:
        major_cycle = (major_cycle * p) // math.gcd(major_cycle, p)

    print(f"MINOR CYCLE (GCD):         {minor_cycle} ms")
    print(f"MAJOR CYCLE (Hyperperiod): {major_cycle} ms")
    
    # 2.2 Utilization Check
    utilization = sum(t['wcet'] / t['period'] for t in tasks)
    print(f"TOTAL CPU LOAD:            {utilization*100:.2f}%")
    
    if utilization > 1.0:
        print("[FAIL] System is OVERLOADED (>100%).")
        return False
        
    # 2.3 SIMULATE SCHEDULE (Timeline)
    print(f"\n=== Simulated Schedule (0 to {major_cycle} ms) ===")
    print("Note: This assumes Rate Monotonic / Fixed Priority behavior.")
    
    # Initialize Simulation State
    # timeline[time] = TaskName or None
    timeline = [None] * major_cycle 

            
    # -- Better Simulation Logic: Tick by Tick --
    active_jobs = [] # List of {'task': t, 'rem': wcet, 'abs_deadline': d}
    
    history = [] # For printing
    
    for t in range(major_cycle):
        # A. Release new jobs
        for task in tasks:
            if t % task['period'] == 0:
                active_jobs.append({
                    'name': task['name'],
                    'prio': task['priority'],
                    'rem': task['wcet'],
                    'deadline': t + task['deadline']
                })
        
        # B. Pick Highest Priority Job
        # Filter out finished jobs
        active_jobs = [j for j in active_jobs if j['rem'] > 0]
        
        if not active_jobs:
            history.append("IDLE")
            continue
            
        # Sort: Highest Priority First. Tie-breaker: Earliest Deadline (optional)
        # FreeRTOS: Higher number = Higher Priority
        active_jobs.sort(key=lambda x: x['prio'], reverse=True)
        running_job = active_jobs[0]
        
        # C. Execute
        running_job['rem'] -= 1
        history.append(running_job['name'])
        
        # D. Check Deadline Miss
        if t + 1 > running_job['deadline'] and running_job['rem'] > 0:
            print(f"  [!] DEADLINE MISS: {running_job['name']} at {t+1}ms")

    # 2.4 Print Compact Timeline
    # Compress "A, A, A, B, B" into "0-3: A, 3-5: B"
    if not history: return True

    start_t = 0
    current_task = history[0]
    
    print(f"{'Time (ms)':<15} {'Running Task'}")
    print("-" * 30)
    
    for t in range(1, len(history)):
        if history[t] != current_task:
            print(f"{start_t:03d} - {t:03d}        {current_task}")
            current_task = history[t]
            start_t = t
            
    # Print final segment
    print(f"{start_t:03d} - {len(history):03d}        {current_task}")
    print("-" * 30)

    return True


# ==========================================
# 3. CODE GENERATOR
# ==========================================
def generate_custom_code(cfg):
    """
    Generates the main.c file compatible with Member 2's ptl.h.
    """
    # We write to the parent directory (Project/main.c) assuming script is in Tools/
    filename = os.path.join(os.path.dirname(os.path.dirname(__file__)), "main_gen.c")
    print(f"\n--- Generating {filename} ---")
    
    # 1. Retrieve Global Policy from the dictionary (Default to SKIP if missing)
    # This comes from the 'config['global_policy']' line we added to get_user_inputs
    policy_str = cfg.get('global_policy', 'PTL_POLICY_SKIP')

    # 2. Start constructing the C file content
    c_code = f"""/* * AUTO-GENERATED BY config_gen.py
 * * This file configures the PTL system based on user inputs.
 * It replaces the standard FreeRTOS main.c.
 */

#include "FreeRTOS.h"
#include "task.h"
#include "uart.h"
#include "ptl.h"       /* Member 2's API */
#include "ptl_events.h"

/* --- CPU Burner Helper --- */
/* * This function simulates "Work" by wasting CPU cycles.
 * You must calibrate the loop count (4000) to match 1ms on your specific hardware!
 */
void AutoGen_BurnCPU(int ms) {{
    volatile int i;
    for(i=0; i < ms * 4000; i++) {{ __asm("nop"); }}
}}
"""

    # 3. Generate Job Wrapper Functions
    # Each task gets a C function that prints its name and burns CPU for its WCET.
    for t in cfg['tasks']:
        c_code += f"""
/* Job Wrapper for Task: {t['name']} */
void Job_{t['name']}(void *p) {{
    (void)p;
    UART_printf("[{t['name']}] Start (Load: {t['wcet']}ms)\\n");
    AutoGen_BurnCPU({t['wcet']});
    UART_printf("[{t['name']}] End\\n");
}}
"""

    # 4. Generate Task Configuration Array (Member 2's PTL_TaskConfig_t)
    # We use pdMS_TO_TICKS to convert user milliseconds into FreeRTOS ticks.
    c_code += f"""
/* --- PTL Task Configuration Array --- */
#define NUM_TASKS {len(cfg['tasks'])}

PTL_TaskConfig_t user_tasks[NUM_TASKS] = {{
/* Name          Period (Ticks)        Deadline (Ticks)      Prio  Stack  Function       Arg */"""
    
    for t in cfg['tasks']:
        # Structure fields based on ptl.h:
        # pcName, xPeriod, xDeadline, uxPriority, usStackDepth, pvEntryFunction, pvParameters
        c_code += f"""
    {{ "{t['name']}", pdMS_TO_TICKS({t['period']}), pdMS_TO_TICKS({t['deadline']}), {t['priority']}, 256, Job_{t['name']}, NULL }},"""
        
    c_code += "\n};\n"

    # 5. Generate Global Configuration (Member 2's PTL_GlobalConfig_t)
    # This is where the Overrun Policy is defined.
    c_code += f"""
/* --- PTL Global Configuration --- */
PTL_GlobalConfig_t global_conf = {{
    .eOverrunPolicy = {policy_str},   /* Selected Global Policy */
    .xTracingEnabled = pdTRUE,        /* Always enable tracing for validation */
    .uxMaxTasks = NUM_TASKS           /* Set limit to current count */
}};
"""

    # 6. Generate Main Function
    # Initializes the system using PTL_Init and starts the scheduler.
    c_code += """
/* --- Main Entry Point --- */
int main(void) {
    /* 1. Initialize Hardware (UART) */
    UART_init();
    UART_printf("\\n=== AUTO-GENERATED PTL DEMO ===\\n");
    
    /* 2. Initialize the PTL Layer */
    /* We pass the address of our global config and the task array */
    if (PTL_Init(&global_conf, user_tasks, NUM_TASKS) == pdPASS) {
        UART_printf("System Initialized. Starting Scheduler...\\n");
        
        /* 3. Start the System */
        PTL_Start();
    } else {
        UART_printf("[FATAL] PTL Init Failed! Check configuration.\\n");
    }
    
    /* Should never reach here unless scheduler fails */
    for(;;);
    return 0;
}
"""
    
    # 7. Write to File
    try:
        with open(filename, "w") as f:
            f.write(c_code)
        print(f"[SUCCESS] Code generated in {filename}")
        print(f"          -> Policy: {policy_str}")
        print(f"          -> Tasks:  {len(cfg['tasks'])}")
    except IOError as e:
        print(f"[ERROR] Could not write file: {e}")


# --- GENERATOR B: Test Runner (NEW!) ---
def generate_test_runner(test_scenario):
    filename = "../main.c"
    print(f"\n--- Generating Test Runner for: {test_scenario['name']} ---")
    
    c_code = f"""/* AUTO-GENERATED TEST RUNNER by config_gen.py */
#include "uart.h"
#include "FreeRTOS.h"
#include "task.h"

/* Import the test function from Tests/test_scenarios.c */
extern void {test_scenario['func']}(void);

int main(void) {{
    /* 1. Init Hardware */
    UART_init();
    UART_printf("\\n=== TEST MODE: {test_scenario['name']} ===\\n");
    
    /* 2. Run the selected test scenario */
    /* This function initializes PTL and starts the scheduler */
    {test_scenario['func']}();
    
    /* 3. Safety Loop */
    for(;;);
    return 0;
}}
"""
    try:
        with open(filename, "w") as f:
            f.write(c_code)
        print(f"[SUCCESS] main.c updated to run '{test_scenario['func']}'.")
        print(f"Now run 'make qemu_start' to see the test.")
    except IOError as e:
        print(f"[ERROR] Could not write file: {e}")

# ==========================================
# MAIN EXECUTION
# ==========================================
if __name__ == "__main__":
    mode = main_menu()
    
    if mode == '1':
        # --- MODE 1: CUSTOM CONFIGURATION ---
        user_config = get_user_inputs()
        if perform_analysis(user_config):
            generate_custom_code(user_config)
            
    elif mode == '2':
        # --- MODE 2: PREDEFINED TEST ---
        test = select_test_scenario()
        if test:
            generate_test_runner(test)
            
    else:
        print("[ABORT] Invalid mode selected.")