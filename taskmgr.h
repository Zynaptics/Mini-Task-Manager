#ifndef TASKMANAGER_H
#define TASKMANAGER_H

#include <pthread.h>
#include <semaphore.h>
#include <sys/mman.h>
#include <signal.h>
#include <dirent.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/sysinfo.h>

#define MAX_PROCESSES 100
#define MAX_TASKS 20

typedef struct {
    int pid;
    char name[256];
    int threads;
    long long memory_kb;
} ProcessInfo;

typedef struct {
    int task_id;
    char name[64];
    int burst_time;
    int remaining_time;
    pid_t real_pid;
} Task;

typedef struct {
    ProcessInfo procs[MAX_PROCESSES];
    int proc_count;
    
    Task tasks[MAX_TASKS];
    int task_count;
    
    int sort_by;
    char schedule_request;
    int schedule_requested;
    int should_exit;
    
    pthread_mutex_t lock;
    sem_t sched_sem;
} SharedData;

long long get_total_memory_kb(void);
long long get_memory_usage_kb(int pid);
int get_thread_count(int pid);
int get_process_name(int pid, char *name, size_t size);
void get_system_memory(long long *total_kb, long long *used_kb);
int is_user_process(int pid);
int read_all_processes(ProcessInfo *procs);

int compare_by_name(const void *a, const void *b);
int compare_by_memory(const void *a, const void *b);

void launch_real_task(SharedData *data, char *cmd);
void kill_process_by_pid(SharedData *data, int pid);
void simulate_scheduling_logic(SharedData *data, char algo);
void *scheduling_thread_func(void *arg);
void *monitor_thread_func(void *arg);
double get_cpu_usage(void);

#endif
