//--------------------------------------------------------------------------------------------------
// Configures the profiler according to platform

#ifdef TASKS_PROFILER_ENABLE
  volatile unsigned long _task_max_runtime[4] = {0, 0, 0, 0};
  volatile unsigned long _task_total_runtime[4] = {0, 0, 0, 0};
  volatile unsigned long _task_total_runtime_count[4] = {0, 0, 0, 0};
  #ifdef TASKS_HWTIMER1_ENABLE
    #define TASKS_HWTIMER1_PROFILER_PREFIX unsigned long runtime_t0 = micros()
    #define TASKS_HWTIMER1_PROFILER_SUFFIX { unsigned long at = micros()-runtime_t0; _task_total_runtime[0] += at; _task_total_runtime_count[0]++; if (at > _task_max_runtime[0]) _task_max_runtime[0] = at; }
  #endif
  #ifdef TASKS_HWTIMER2_ENABLE
    #define TASKS_HWTIMER2_PROFILER_PREFIX unsigned long runtime_t0 = micros()
    #define TASKS_HWTIMER2_PROFILER_SUFFIX { unsigned long at = micros()-runtime_t0; _task_total_runtime[1] += at; _task_total_runtime_count[1]++; if (at > _task_max_runtime[1]) _task_max_runtime[1] = at; }
  #endif
  #ifdef TASKS_HWTIMER3_ENABLE
    #define TASKS_HWTIMER3_PROFILER_PREFIX unsigned long runtime_t0 = micros()
    #define TASKS_HWTIMER3_PROFILER_SUFFIX { unsigned long at = micros()-runtime_t0; _task_total_runtime[2] += at; _task_total_runtime_count[2]++; if (at > _task_max_runtime[2]) _task_max_runtime[2] = at; }
  #endif
  #ifdef TASKS_HWTIMER4_ENABLE
    #define TASKS_HWTIMER4_PROFILER_PREFIX unsigned long runtime_t0 = micros()
    #define TASKS_HWTIMER4_PROFILER_SUFFIX { unsigned long at = micros()-runtime_t0; _task_total_runtime[3] += at; _task_total_runtime_count[3]++; if (at > _task_max_runtime[3]) _task_max_runtime[3] = at; }
  #endif

  // Use microseconds throughout, retaining period + lateness for the arrival average.
  #define TASKS_PROFILER_PREFIX \
    double arrival_scale = period_units == PU_MICROS ? 1.0 : 1000.0; \
    double arrival_lateness = (double)(0UL - time_to_next_task)*arrival_scale; \
    average_arrival_time -= (double)period*arrival_scale + arrival_lateness; \
    average_arrival_time_count++; \
    if (arrival_lateness > max_arrival_time) max_arrival_time = arrival_lateness; \
    unsigned long runtime_t0 = micros(); 
  #define TASKS_PROFILER_SUFFIX \
    unsigned long at = micros()-runtime_t0; \
    total_runtime += at; \
    total_runtime_count++; \
    if (at > max_runtime) max_runtime = at;

#else
  #define TASKS_HWTIMER1_PROFILER_PREFIX
  #define TASKS_HWTIMER1_PROFILER_SUFFIX
  #define TASKS_HWTIMER2_PROFILER_PREFIX
  #define TASKS_HWTIMER2_PROFILER_SUFFIX
  #define TASKS_HWTIMER3_PROFILER_PREFIX
  #define TASKS_HWTIMER3_PROFILER_SUFFIX
  #define TASKS_HWTIMER4_PROFILER_PREFIX
  #define TASKS_HWTIMER4_PROFILER_SUFFIX
  #define TASKS_PROFILER_PREFIX
  #define TASKS_PROFILER_SUFFIX
#endif
