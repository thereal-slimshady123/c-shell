#ifndef SHELL_FUNCTION_H
#define SHELL_FUNCTION_H

#include "header.h"

// Only declare input validation for parsing.c
int is_valid_command(const char *input);
void reveal_command(char *args[]);

// Background execution functions
void add_background_job(pid_t pid, const char* command);
void check_background_jobs(void);
int has_background_operator(char **args, int argc);
void remove_background_operator(char **args, int argc);
int execute_background_command(char **args, int argc, const char* original_command);
int execute_builtin_background(char **args, int argc, const char* original_command);
void kill_all_background_jobs(void);

// Built-in command declarations
void hop_command(char *args[]);
void log_function(char *args[]);
void add_to_history(const char *command);
int run_piped_commands(char **args);

// Shared global variables
#ifndef PATH_BUF_SZ
#define PATH_BUF_SZ 4096
#endif
extern char prev_dir[PATH_BUF_SZ];

// Exotic shell intrinsics (Part E)
void activities_command(char *args[]);
void ping_command(char *args[]);
void fg_command(char *args[]);
void bg_command(char *args[]);
void setup_signal_handlers(void);
int handle_eof(void);
void add_exotic_job(pid_t pid, const char* command);
void set_foreground_process(pid_t pid, pid_t pgid);
void clear_foreground_process(void);

// Exotic shell intrinsics (Part E)
void activities_command(char *args[]);
void ping_command(char *args[]);
void fg_command(char *args[]);
void bg_command(char *args[]);
void setup_signal_handlers(void);
int handle_eof(void);
void add_exotic_job(pid_t pid, const char* command);
void set_foreground_process(pid_t pid, pid_t pgid);
void clear_foreground_process(void);

#endif // SHELL_FUNCTION_H
