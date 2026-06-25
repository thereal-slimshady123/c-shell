#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE

#include "../include/header.h"
#include "../include/function.h"
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

// Fallback definitions if not available
#ifndef SA_RESTART
#define SA_RESTART 0x10000000
#endif

// Job states
typedef enum {
    JOB_RUNNING,
    JOB_STOPPED,
    JOB_DONE
} job_state_t;

// Job structure for activities and job control
typedef struct job {
    pid_t pid;
    int job_id;
    char command[1024];
    job_state_t state;
    struct job *next;
} job_t;

// Global variables
static job_t *job_list = NULL;
static int next_job_id = 1;
static pid_t current_fg_pid = 0;
static pid_t current_fg_pgid = 0;

// Function prototypes
static job_t* find_job_by_id(int job_id);
static job_t* find_job_by_pid(pid_t pid);
static void add_job(pid_t pid, const char* command, job_state_t state);
static void remove_job(pid_t pid);
static void update_job_status();
static int job_compare(const void *a, const void *b);

// E.1: activities command implementation
void activities_command(char *args[]) {
    if (args[1] != NULL) {
        fprintf(stderr, "activities: too many arguments\n");
        return;
    }

    // Update job statuses first
    update_job_status();
    
    // Count active jobs
    int count = 0;
    job_t *current = job_list;
    while (current) {
        if (current->state == JOB_RUNNING || current->state == JOB_STOPPED) {
            count++;
        }
        current = current->next;
    }
    
    if (count == 0) {
        return; // No active jobs to display
    }
    
    // Create array for sorting
    job_t **jobs = malloc(count * sizeof(job_t*));
    if (!jobs) {
        fprintf(stderr, "activities: memory allocation failed\n");
        return;
    }
    
    // Collect active jobs
    int i = 0;
    current = job_list;
    while (current && i < count) {
        if (current->state == JOB_RUNNING || current->state == JOB_STOPPED) {
            jobs[i++] = current;
        }
        current = current->next;
    }
    
    // Sort by command name
    qsort(jobs, count, sizeof(job_t*), job_compare);
    
    // Display jobs
    for (i = 0; i < count; i++) {
        const char *state_str = (jobs[i]->state == JOB_RUNNING) ? "Running" : "Stopped";
        printf("[%d] : %s - %s\n", jobs[i]->pid, jobs[i]->command, state_str);
    }
    
    free(jobs);
}

// E.2: ping command implementation
void ping_command(char *args[]) {
    if (args[1] == NULL || args[2] == NULL) {
        fprintf(stderr, "ping: usage: ping <pid> <signal_number>\n");
        return;
    }
    
    if (args[3] != NULL) {
        fprintf(stderr, "ping: too many arguments\n");
        return;
    }
    
    // Parse PID
    char *endptr;
    long pid_long = strtol(args[1], &endptr, 10);
    if (*endptr != '\0' || pid_long <= 0) {
        fprintf(stderr, "ping: invalid pid\n");
        return;
    }
    pid_t pid = (pid_t)pid_long;
    
    // Parse signal number
    long signal_long = strtol(args[2], &endptr, 10);
    if (*endptr != '\0') {
        fprintf(stderr, "Invalid syntax!\n");
        return;
    }
    
    int original_signal = (int)signal_long;
    int actual_signal = original_signal % 32;
    
    // Send signal
#ifndef _WIN32
    if (kill(pid, actual_signal) == 0) {
        printf("Sent signal %d to process with pid %d\n", original_signal, pid);
    } else {
        if (errno == ESRCH) {
            printf("No such process found\n");
        } else {
            perror("ping");
        }
    }
#else
    printf("ping: not supported on Windows\n");
#endif
}

// E.4: fg command implementation
void fg_command(char *args[]) {
    int target_job_id = 0;
    
    if (args[1] != NULL) {
        if (args[2] != NULL) {
            fprintf(stderr, "fg: too many arguments\n");
            return;
        }
        
        char *endptr;
        long job_long = strtol(args[1], &endptr, 10);
        if (*endptr != '\0' || job_long <= 0) {
            fprintf(stderr, "fg: invalid job number\n");
            return;
        }
        target_job_id = (int)job_long;
    }
    
    update_job_status();
    
    job_t *target_job = NULL;
    
    if (target_job_id == 0) {
        // Find most recent background/stopped job
        int max_job_id = 0;
        job_t *current = job_list;
        while (current) {
            if ((current->state == JOB_RUNNING || current->state == JOB_STOPPED) && 
                current->job_id > max_job_id) {
                max_job_id = current->job_id;
                target_job = current;
            }
            current = current->next;
        }
    } else {
        target_job = find_job_by_id(target_job_id);
    }
    
    if (!target_job || target_job->state == JOB_DONE) {
        printf("No such job\n");
        return;
    }
    
    printf("%s\n", target_job->command);
    
    // If job is stopped, send SIGCONT
    if (target_job->state == JOB_STOPPED) {
#ifndef _WIN32
        kill(target_job->pid, SIGCONT);
#endif
    }
    
    // Set as current foreground process
    current_fg_pid = target_job->pid;
    current_fg_pgid = target_job->pid; // Assuming process group ID equals PID
    target_job->state = JOB_RUNNING;
    
    // Wait for the job to complete or stop
    int status;
    pid_t waited_pid;
    
    while ((waited_pid = waitpid(target_job->pid, &status, WUNTRACED)) > 0) {
        if (WIFSTOPPED(status)) {
            target_job->state = JOB_STOPPED;
            printf("[%d] Stopped %s\n", target_job->job_id, target_job->command);
            break;
        } else if (WIFEXITED(status) || WIFSIGNALED(status)) {
            remove_job(target_job->pid);
            break;
        }
    }
    
    current_fg_pid = 0;
    current_fg_pgid = 0;
}

// E.4: bg command implementation
void bg_command(char *args[]) {
    int target_job_id = 0;
    
    if (args[1] != NULL) {
        if (args[2] != NULL) {
            fprintf(stderr, "bg: too many arguments\n");
            return;
        }
        
        char *endptr;
        long job_long = strtol(args[1], &endptr, 10);
        if (*endptr != '\0' || job_long <= 0) {
            fprintf(stderr, "bg: invalid job number\n");
            return;
        }
        target_job_id = (int)job_long;
    }
    
    update_job_status();
    
    job_t *target_job = NULL;
    
    if (target_job_id == 0) {
        // Find most recent stopped job
        int max_job_id = 0;
        job_t *current = job_list;
        while (current) {
            if (current->state == JOB_STOPPED && current->job_id > max_job_id) {
                max_job_id = current->job_id;
                target_job = current;
            }
            current = current->next;
        }
    } else {
        target_job = find_job_by_id(target_job_id);
    }
    
    if (!target_job || target_job->state == JOB_DONE) {
        printf("No such job\n");
        return;
    }
    
    if (target_job->state == JOB_RUNNING) {
        printf("Job already running\n");
        return;
    }
    
    // Resume the job
    target_job->state = JOB_RUNNING;
#ifndef _WIN32
    kill(target_job->pid, SIGCONT);
#endif
    printf("[%d] %s &\n", target_job->job_id, target_job->command);
}

// Signal handlers for E.3
#ifndef _WIN32

// SIGINT handler (Ctrl-C)
void handle_sigint(int sig) {
    (void)sig; // Suppress unused parameter warning
    
    if (current_fg_pgid > 0) {
        kill(-current_fg_pgid, SIGINT);
    }
    
    // Don't terminate the shell itself
    printf("\n");
    fflush(stdout);
}

// SIGTSTP handler (Ctrl-Z)  
void handle_sigtstp(int sig) {
    (void)sig; // Suppress unused parameter warning
    
    if (current_fg_pid > 0) {
        // Send SIGTSTP to foreground process group
        kill(-current_fg_pgid, SIGTSTP);
        
        // Find the job and mark it as stopped
        job_t *job = find_job_by_pid(current_fg_pid);
        if (job) {
            job->state = JOB_STOPPED;
            printf("\n[%d] Stopped %s\n", job->job_id, job->command);
        } else {
            // If not found in job list, print basic message
            printf("\n[%d] Stopped\n", current_fg_pid);
        }
        
        current_fg_pid = 0;
        current_fg_pgid = 0;
    } else {
        printf("\n");
    }
    
    fflush(stdout);
}

// Setup signal handlers for E.3
void setup_signal_handlers() {
    struct sigaction sa_int, sa_tstp;
    
    // Setup SIGINT handler
    sa_int.sa_handler = handle_sigint;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = SA_RESTART;
    sigaction(SIGINT, &sa_int, NULL);
    
    // Setup SIGTSTP handler  
    sa_tstp.sa_handler = handle_sigtstp;
    sigemptyset(&sa_tstp.sa_mask);
    sa_tstp.sa_flags = SA_RESTART;
    sigaction(SIGTSTP, &sa_tstp, NULL);
}

// Check for EOF condition (Ctrl-D) for E.3
int handle_eof() {
    printf("logout\n");
    fflush(stdout);
    
#ifndef _WIN32
    // Send SIGKILL to all child processes in exotic job list
    job_t *current = job_list;
    while (current) {
        if (current->state == JOB_RUNNING || current->state == JOB_STOPPED) {
            kill(current->pid, SIGKILL);
        }
        current = current->next;
    }
    
    // Also kill all background jobs from background.c
    kill_all_background_jobs();
    
    // Kill any remaining foreground process
    if (current_fg_pid > 0) {
        kill(-current_fg_pgid, SIGKILL);
    }
#endif
    
    exit(0);
    return 1; // Never reached
}

#else
// Windows stubs for signal handling
void setup_signal_handlers() {
    // Signal handling not implemented on Windows
}

int handle_eof() {
    printf("logout\n");
    fflush(stdout);
    
    // On Windows, we can't easily send SIGKILL, but we still clean up
    // Note: Child processes may continue running after shell exit
    exit(0);
    return 1; // Never reached
}
#endif

// Helper functions

static job_t* find_job_by_id(int job_id) {
    job_t *current = job_list;
    while (current) {
        if (current->job_id == job_id) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

static job_t* find_job_by_pid(pid_t pid) {
    job_t *current = job_list;
    while (current) {
        if (current->pid == pid) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

static void add_job(pid_t pid, const char* command, job_state_t state) {
    job_t *new_job = malloc(sizeof(job_t));
    if (!new_job) {
        fprintf(stderr, "add_job: memory allocation failed\n");
        return;
    }
    
    new_job->pid = pid;
    new_job->job_id = next_job_id++;
    strncpy(new_job->command, command, sizeof(new_job->command) - 1);
    new_job->command[sizeof(new_job->command) - 1] = '\0';
    new_job->state = state;
    new_job->next = job_list;
    job_list = new_job;
}

static void remove_job(pid_t pid) {
    job_t **current = &job_list;
    while (*current) {
        if ((*current)->pid == pid) {
            job_t *to_remove = *current;
            *current = (*current)->next;
            free(to_remove);
            return;
        }
        current = &((*current)->next);
    }
}

static void update_job_status() {
    job_t *current = job_list;
    while (current) {
        if (current->state == JOB_RUNNING || current->state == JOB_STOPPED) {
#ifndef _WIN32
            int status;
            pid_t result = waitpid(current->pid, &status, WNOHANG | WUNTRACED);
            
            if (result == current->pid) {
                if (WIFEXITED(status) || WIFSIGNALED(status)) {
                    current->state = JOB_DONE;
                } else if (WIFSTOPPED(status)) {
                    current->state = JOB_STOPPED;
                }
            } else if (result == -1 && errno == ECHILD) {
                current->state = JOB_DONE;
            }
#endif
        }
        current = current->next;
    }
    
    // Remove completed jobs
    job_t **current_ptr = &job_list;
    while (*current_ptr) {
        if ((*current_ptr)->state == JOB_DONE) {
            job_t *to_remove = *current_ptr;
            *current_ptr = (*current_ptr)->next;
            free(to_remove);
        } else {
            current_ptr = &((*current_ptr)->next);
        }
    }
}

static int job_compare(const void *a, const void *b) {
    const job_t *job_a = *(const job_t **)a;
    const job_t *job_b = *(const job_t **)b;
    return strcmp(job_a->command, job_b->command);
}

// Functions to integrate with existing background job system
void add_exotic_job(pid_t pid, const char* command) {
    add_job(pid, command, JOB_RUNNING);
}

void set_foreground_process(pid_t pid, pid_t pgid) {
    current_fg_pid = pid;
    current_fg_pgid = pgid;
}

void clear_foreground_process() {
    current_fg_pid = 0;
    current_fg_pgid = 0;
}
