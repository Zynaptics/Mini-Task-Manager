#include <ncurses.h>
#include "taskmgr.h"
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <locale.h>

static void draw_bar(const char *label, double percent, int y) {
    int width = 30;
    mvprintw(y, 0, "%s: [", label);
    
    int fill = (int)(percent * (width - 2) / 100.0);
    if (fill < 0) fill = 0;
    if (fill > width - 2) fill = width - 2;
    
    for (int i = 0; i < width - 2; i++) {
        addch(i < fill ? '=' : ' ');
    }
    printw("] %d%%", (int)percent);
}

static double last_cpu = 0.0;
static unsigned long long last_idle = 0, last_total = 0;

double get_cpu_usage(void) {
    FILE *f = fopen("/proc/stat", "r");
    if (!f) return last_cpu;
    
    unsigned long long user, nice, sys, idle, iowait, irq, softirq, steal;
    if (fscanf(f, "cpu %llu %llu %llu %llu %llu %llu %llu %llu",
               &user, &nice, &sys, &idle, &iowait, &irq, &softirq, &steal) != 8) {
        fclose(f);
        return last_cpu;
    }
    fclose(f);
    
    unsigned long long total = user + nice + sys + idle + iowait + irq + softirq + steal;
    unsigned long long idle_time = idle + iowait;
    
    if (last_total == 0) {
        last_idle = idle_time;
        last_total = total;
        return 0.0;
    }
    
    unsigned long long diff_idle = idle_time - last_idle;
    unsigned long long diff_total = total - last_total;
    
    last_idle = idle_time;
    last_total = total;
    
    if (diff_total == 0) return last_cpu;
    
    last_cpu = 100.0 * (diff_total - diff_idle) / diff_total;
    
    if (last_cpu < 0) last_cpu = 0;
    if (last_cpu > 100) last_cpu = 100;
    
    return last_cpu;
}

int main(void) {
    setlocale(LC_ALL, "");
    
    SharedData *data = mmap(NULL, sizeof(SharedData),
                           PROT_READ | PROT_WRITE,
                           MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (data == MAP_FAILED) return 1;
    
    memset(data, 0, sizeof(SharedData));
    data->sort_by = 0;
    
    pthread_mutex_init(&data->lock, NULL);
    sem_init(&data->sched_sem, 0, 0);
    
    pthread_t mon_thread, sched_thread;
    
    if (pthread_create(&mon_thread, NULL, monitor_thread_func, data) != 0) goto cleanup;
    if (pthread_create(&sched_thread, NULL, scheduling_thread_func, data) != 0) goto cleanup;
    
    initscr();
    cbreak();
    noecho();
    curs_set(0);
    timeout(500);
    keypad(stdscr, TRUE);
    
    if (has_colors()) {
        start_color();
        use_default_colors();
        
        init_pair(1, COLOR_GREEN, COLOR_BLACK);
        init_pair(2, COLOR_WHITE, COLOR_BLACK);
        init_pair(3, COLOR_YELLOW, COLOR_BLACK);
        init_pair(4, COLOR_RED, COLOR_BLACK);
        init_pair(5, COLOR_CYAN, COLOR_BLACK);
        init_pair(6, COLOR_GREEN, COLOR_BLACK);
    } else {
        start_color();
        use_default_colors();
        for (int i = 1; i <= 6; i++) init_pair(i, COLOR_WHITE, COLOR_BLACK);
    }
    
    int input_mode = 0;
    char search_query[64] = {0};
    int color_theme = 0;
    
    while (1) {
        int ch = getch();
        if (ch == 'q') break;
        
        long long total_mem, used_mem;
        get_system_memory(&total_mem, &used_mem);
        double cpu = get_cpu_usage();
        double mem_pct = (total_mem > 0) ? (used_mem * 100.0 / total_mem) : 0;
        
        erase();
        
        attron(COLOR_PAIR(1) | A_BOLD);
        mvprintw(0, 0, "OS Task Manager - [q]Quit [s]Schedule [k]Kill [S]Sort [/]Search [C]Colors");
        attroff(COLOR_PAIR(1) | A_BOLD);
        
        attron(COLOR_PAIR(5));
        draw_bar("CPU", cpu, 2);
        draw_bar("MEM", mem_pct, 3);
        attroff(COLOR_PAIR(5));
        
        attron(COLOR_PAIR(2) | A_BOLD);
        mvprintw(5, 0, "%-6s %-20s %8s %12s", "PID", "NAME", "THREADS", "MEM(KB)");
        attroff(COLOR_PAIR(2) | A_BOLD);
        
        pthread_mutex_lock(&data->lock);
        int display_count = (data->proc_count < 15) ? data->proc_count : 15;
        for (int i = 0; i < display_count; i++) {
            int highlight = 0;
            
            if (search_query[0] != '\0') {
                if (strcasestr(data->procs[i].name, search_query)) {
                    highlight = 1;
                    attron(COLOR_PAIR(4) | A_BOLD);
                }
            }
            
            if (!highlight) attron(COLOR_PAIR(2));
            
            mvprintw(6 + i, 0, "%-6d %-20s %8d %12lld",
                    data->procs[i].pid,
                    data->procs[i].name,
                    data->procs[i].threads,
                    data->procs[i].memory_kb);
            
            if (highlight) attroff(COLOR_PAIR(4) | A_BOLD);
            else attroff(COLOR_PAIR(2));
        }
        
        if (data->task_count > 0) {
            attron(COLOR_PAIR(3) | A_BOLD);
            mvprintw(22, 0, "Scheduled Tasks (%d):", data->task_count);
            attroff(COLOR_PAIR(3) | A_BOLD);
            
            for (int i = 0; i < data->task_count && i < 5; i++) {
                attron(COLOR_PAIR(3));
                mvprintw(23 + i, 0, "T%d: %s (PID: %d)",
                        data->tasks[i].task_id,
                        data->tasks[i].name,
                        data->tasks[i].real_pid);
                attroff(COLOR_PAIR(3));
            }
        }
        pthread_mutex_unlock(&data->lock);
        
        mvprintw(30, 0, "%-70s", "");
        mvprintw(31, 0, "%-70s", "");
        
        if (input_mode == 1) {
            mvprintw(30, 0, "Enter command: ");
            clrtoeol();
            
            char cmd[256] = {0};
            curs_set(1);
            timeout(-1);
            echo();
            
            if (getnstr(cmd, sizeof(cmd) - 1) == OK) {
                noecho();
                if (cmd[0] != '\0') {
                    launch_real_task(data, cmd);
                    attron(COLOR_PAIR(6));
                    mvprintw(31, 0, "Launched: %s", cmd);
                    attroff(COLOR_PAIR(6));
                }
            } else {
                noecho();
            }
            
            input_mode = 0;
            timeout(500);
            curs_set(0);
            
        } else if (input_mode == 2) {
            mvprintw(30, 0, "Enter PID to kill: ");
            clrtoeol();
            
            char buf[32] = {0};
            curs_set(1);
            timeout(-1);
            echo();
            
            if (getnstr(buf, sizeof(buf) - 1) == OK) {
                noecho();
                if (buf[0] != '\0') {
                    int pid = atoi(buf);
                    if (pid > 0) {
                        kill_process_by_pid(data, pid);
                        attron(COLOR_PAIR(4));
                        mvprintw(31, 0, "Killed process %d", pid);
                        attroff(COLOR_PAIR(4));
                    }
                }
            } else {
                noecho();
            }
            
            input_mode = 0;
            timeout(500);
            curs_set(0);
            
        } else if (input_mode == 3) {
            mvprintw(30, 0, "Search for: ");
            clrtoeol();
            
            char query[64] = {0};
            curs_set(1);
            timeout(-1);
            echo();
            
            if (getnstr(query, sizeof(query) - 1) == OK) {
                noecho();
                int len = strlen(query);
                if (len >= (int)sizeof(search_query)) len = sizeof(search_query) - 1;
                memcpy(search_query, query, len);
                search_query[len] = '\0';
                if (search_query[0] == '\0') search_query[0] = '\0';
            } else {
                noecho();
            }
            
            input_mode = 0;
            timeout(500);
            curs_set(0);
            
        } else {
            if (ch == 's') input_mode = 1;
            else if (ch == 'k') input_mode = 2;
            else if (ch == '/') input_mode = 3;
            else if (ch == 'S') {
                pthread_mutex_lock(&data->lock);
                data->sort_by = (data->sort_by + 1) % 3;
                int current_sort = data->sort_by;
                pthread_mutex_unlock(&data->lock);
                
                char *sorts[] = {"PID", "Name", "Memory"};
                attron(COLOR_PAIR(6));
                mvprintw(31, 0, "Sorted by: %s", sorts[current_sort]);
                attroff(COLOR_PAIR(6));
                
            } else if (ch == 'C') {
                color_theme = (color_theme + 1) % 3;
                if (has_colors()) {
                    if (color_theme == 0) {
                        init_pair(1, COLOR_GREEN, COLOR_BLACK);
                        init_pair(2, COLOR_WHITE, COLOR_BLACK);
                    } else if (color_theme == 1) {
                        init_pair(1, COLOR_CYAN, COLOR_BLACK);
                        init_pair(2, COLOR_YELLOW, COLOR_BLACK);
                    } else {
                        init_pair(1, COLOR_WHITE, COLOR_BLACK);
                        init_pair(2, COLOR_GREEN, COLOR_BLACK);
                    }
                }
                attron(COLOR_PAIR(6));
                mvprintw(31, 0, "Color theme %d", color_theme + 1);
                attroff(COLOR_PAIR(6));
                
            } else if (ch == 'f' || ch == 'j' || ch == 'r') {
                pthread_mutex_lock(&data->lock);
                data->schedule_request = (char)ch;
                data->schedule_requested = 1;
                pthread_mutex_unlock(&data->lock);
                
                sem_post(&data->sched_sem);
                
                char *algo_name = ch == 'f' ? "FCFS" : ch == 'j' ? "SJF" : "Round Robin";
                attron(COLOR_PAIR(6));
                mvprintw(31, 0, "Scheduling: %s", algo_name);
                attroff(COLOR_PAIR(6));
            }
        }
        
        refresh();
    }
    
    data->should_exit = 1;
    sem_post(&data->sched_sem);
    
    pthread_join(mon_thread, NULL);
    pthread_join(sched_thread, NULL);
    
    pthread_mutex_destroy(&data->lock);
    sem_destroy(&data->sched_sem);
    
    endwin();
    munmap(data, sizeof(SharedData));
    return 0;
    
cleanup:
    endwin();
    if (data != MAP_FAILED) munmap(data, sizeof(SharedData));
    return 1;
}
