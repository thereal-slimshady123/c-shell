#include "../include/header.h"
#include "../include/function.h"

#ifndef _WIN32
#include <signal.h>
#endif

// Background job management
#define MAX_BACKGROUND_JOBS 100

typedef struct {
    pid_t pid;
    int job_number;
    char command[1024];
    int active;
} background_job_t;

static background_job_t bg_jobs[MAX_BACKGROUND_JOBS];
static int next_job_number = 1;

// Function to add a background job
void add_background_job(pid_t pid, const char* command) {
    for (int i = 0; i < MAX_BACKGROUND_JOBS; i++) {
        if (!bg_jobs[i].active) {
            bg_jobs[i].pid = pid;
            bg_jobs[i].job_number = next_job_number++;
            strncpy(bg_jobs[i].command, command, sizeof(bg_jobs[i].command) - 1);
            bg_jobs[i].command[sizeof(bg_jobs[i].command) - 1] = '\0';
            bg_jobs[i].active = 1;
            
            printf("[%d] %d\n", bg_jobs[i].job_number, (int)pid);
            fflush(stdout);
            
            // Also add to exotic job system
            add_exotic_job(pid, command);
            
            return;
        }
    }
    fprintf(stderr, "Maximum background jobs reached\n");
}

// Function to check for completed background processes
void check_background_jobs() {
    for (int i = 0; i < MAX_BACKGROUND_JOBS; i++) {
        if (bg_jobs[i].active) {
            int status;
            #ifdef _WIN32
                        pid_t result = bg_jobs[i].pid; // On Windows, waitpid and WNOHANG are not available; you may need alternative logic
            #else
                        pid_t result = waitpid(bg_jobs[i].pid, &status, WNOHANG);
            #endif
            
            if (result == bg_jobs[i].pid) {
                // Process has completed
                if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
                    printf("%s with pid %d exited normally\n", 
                           bg_jobs[i].command, bg_jobs[i].pid);
                } else {
                    printf("%s with pid %d exited abnormally\n", 
                           bg_jobs[i].command, bg_jobs[i].pid);
                }
                fflush(stdout);
                bg_jobs[i].active = 0; // Mark as inactive
            } else if (result == -1 && errno == ECHILD) {
                // Process doesn't exist anymore
                bg_jobs[i].active = 0;
            }
        }
    }
}

// Function to check if command has background operator
int has_background_operator(char **args, int argc) {
    if (argc > 0 && args[argc - 1] != NULL) {
        int len = strlen(args[argc - 1]);
        if (len > 0 && args[argc - 1][len - 1] == '&') {
            return 1;
        }
    }
    return 0;
}

// Function to remove background operator from command
void remove_background_operator(char **args, int argc) {
    if (argc > 0 && args[argc - 1] != NULL) {
        int len = strlen(args[argc - 1]);
        if (len > 1 && args[argc - 1][len - 1] == '&') {
            args[argc - 1][len - 1] = '\0'; // Remove the &
            // Remove trailing whitespace
            len--;
            while (len > 0 && isspace((unsigned char)args[argc - 1][len - 1])) {
                args[argc - 1][len - 1] = '\0';
                len--;
            }
            // If the argument becomes empty, set it to NULL
            if (len == 0) {
                args[argc - 1] = NULL;
            }
        } else if (len == 1 && args[argc - 1][0] == '&') {
            // The & is a separate argument
            args[argc - 1] = NULL;
        }
    }
}

// Function to execute command in background
int execute_background_command(char **args, int argc, const char* original_command) {
    // Remove the background operator
    remove_background_operator(args, argc);
    
    // Extract just the command name for reporting
    char command_name[256];
    if (args[0] != NULL) {
        strncpy(command_name, args[0], sizeof(command_name) - 1);
        command_name[sizeof(command_name) - 1] = '\0';
    } else {
        strcpy(command_name, "unknown");
    }
    
    pid_t pid = fork();
    
    if (pid < 0) {
        perror("fork failed");
        return -1;
    } else if (pid == 0) {
        // Child process
        
        // Background processes should not have access to terminal input/output
        // Redirect stdin, stdout, and stderr to /dev/null
        int null_in = open("/dev/null", O_RDONLY);
        if (null_in >= 0) {
            dup2(null_in, STDIN_FILENO);
            close(null_in);
        }
        
        int null_out = open("/dev/null", O_WRONLY);
        if (null_out >= 0) {
            dup2(null_out, STDOUT_FILENO);
            dup2(null_out, STDERR_FILENO);
            close(null_out);
        }
        
        // Set process group to avoid receiving terminal signals
        setpgid(0, 0);
        
        // Execute the command
        if (execvp(args[0], args) < 0) {
            perror("exec failed");
            exit(1);
        }
    } else {
        // Parent process
        // Add job to background job list
        add_background_job(pid, command_name);
        return 0; // Success
    }
    return -1;
}

// Function to kill all active background jobs (for Ctrl+D)
void kill_all_background_jobs() {
#ifndef _WIN32
    for (int i = 0; i < MAX_BACKGROUND_JOBS; i++) {
        if (bg_jobs[i].active) {
            kill(bg_jobs[i].pid, SIGKILL);
            bg_jobs[i].active = 0;
        }
    }
#endif
}

// Function to execute built-in commands in background
int execute_builtin_background(char **args, int argc, const char* original_command) {
    // Remove the background operator
    remove_background_operator(args, argc);
    
    // Extract just the command name for reporting
    char command_name[256];
    if (args[0] != NULL) {
        strncpy(command_name, args[0], sizeof(command_name) - 1);
        command_name[sizeof(command_name) - 1] = '\0';
    } else {
        strcpy(command_name, "unknown");
    }
    
    pid_t pid = fork();
    
    if (pid < 0) {
        perror("fork failed");
        return -1;
    } else if (pid == 0) {
        // Child process
        
        // Background processes should not have access to terminal input/output
        // Redirect stdin, stdout, and stderr to /dev/null
        int null_in = open("/dev/null", O_RDONLY);
        if (null_in >= 0) {
            dup2(null_in, STDIN_FILENO);
            close(null_in);
        }
        
        int null_out = open("/dev/null", O_WRONLY);
        if (null_out >= 0) {
            dup2(null_out, STDOUT_FILENO);
            dup2(null_out, STDERR_FILENO);
            close(null_out);
        }
        
        // Set process group to avoid receiving terminal signals
        setpgid(0, 0);
        
        // Execute the built-in command
        if (strcmp(args[0], "hop") == 0) {
            hop_command(args);
        } else if (strcmp(args[0], "reveal") == 0) {
            reveal_command(args);
        } else if (strcmp(args[0], "log") == 0) {
            log_function(args);
        }
        
        exit(0); // Built-in commands should exit successfully
    } else {
        // Parent process
        // Add job to background job list
        add_background_job(pid, command_name);
        return 0; // Success
    }
    return -1;
}
