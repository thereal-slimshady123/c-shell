#include "../include/header.h"
#include "../include/function.h"

// Helper: Find the next pipe or end
static int find_next_pipe(char **args, int start) {
    for (int i = start; args[i] != NULL; i++) {
        if (strcmp(args[i], "|") == 0) return i;
    }
    return -1;
}

// Main piping function
int run_piped_commands(char **args) {
    // Parse commands and redirections
    int cmd_starts[64], cmd_count = 0;
    int argc = 0;
    while (args[argc] != NULL) argc++;

    // Identify start indices of each command in the pipeline
    cmd_starts[cmd_count++] = 0;
    for (int i = 0; i < argc; i++) {
        if (strcmp(args[i], "|") == 0) {
            args[i] = NULL; // Split commands
            cmd_starts[cmd_count++] = i + 1;
        }
    }

    int pipefd[64][2]; // pipefd[i][0]=read, pipefd[i][1]=write
    for (int i = 0; i < cmd_count - 1; i++) {
        if (pipe(pipefd[i]) < 0) {
            perror("pipe");
            return -1;
        }
    }

    pid_t pids[64];
    for (int i = 0; i < cmd_count; i++) {
        pids[i] = fork();
        if (pids[i] < 0) {
            perror("fork");
            // Continue to next command
            continue;
        }
        if (pids[i] == 0) {
            // Input redirection for first command
            if (i == 0) {
                for (int j = cmd_starts[i]; args[j] != NULL; j++) {
                    if (strcmp(args[j], "<") == 0 && args[j+1]) {
                        int fd_in = open(args[j+1], O_RDONLY);
                        if (fd_in < 0) { 
                            if (errno == ENOENT) {
                                fprintf(stderr, "No such file or directory!\n");
                            } else {
                                perror("open input");
                            }
                            exit(1); 
                        }
                        dup2(fd_in, STDIN_FILENO);
                        close(fd_in);
                        args[j] = NULL;
                    }
                }
            }
            // Output redirection for last command
            if (i == cmd_count - 1) {
                for (int j = cmd_starts[i]; args[j] != NULL; j++) {
                    if (strcmp(args[j], ">") == 0 && args[j+1]) {
                        int fd_out = open(args[j+1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
                        if (fd_out < 0) { perror("open output"); exit(1); }
                        dup2(fd_out, STDOUT_FILENO);
                        close(fd_out);
                        args[j] = NULL;
                    } else if (strcmp(args[j], ">>") == 0 && args[j+1]) {
                        int fd_out = open(args[j+1], O_WRONLY | O_CREAT | O_APPEND, 0644);
                        if (fd_out < 0) { perror("open output"); exit(1); }
                        dup2(fd_out, STDOUT_FILENO);
                        close(fd_out);
                        args[j] = NULL;
                    }
                }
            }
            // Pipe setup
            if (i > 0) {
                dup2(pipefd[i-1][0], STDIN_FILENO);
            }
            if (i < cmd_count - 1) {
                dup2(pipefd[i][1], STDOUT_FILENO);
            }
            // Close all pipe fds in child
            for (int k = 0; k < cmd_count - 1; k++) {
                close(pipefd[k][0]);
                close(pipefd[k][1]);
            }
            // Execute command
            char *cmd = args[cmd_starts[i]];
            
            // Check if it's a built-in command
            if (strcmp(cmd, "reveal") == 0) {
                reveal_command(&args[cmd_starts[i]]);
                exit(0);
            } else if (strcmp(cmd, "log") == 0) {
                log_function(&args[cmd_starts[i]]);
                exit(0);
            } else if (strcmp(cmd, "hop") == 0) {
                hop_command(&args[cmd_starts[i]]);
                exit(0);
            } else {
                // It's an external command
                execvp(args[cmd_starts[i]], &args[cmd_starts[i]]);
                fprintf(stderr, "Command not found\n");
                exit(1);
            }
        }
    }
    // Parent closes all pipe fds
    for (int k = 0; k < cmd_count - 1; k++) {
        close(pipefd[k][0]);
        close(pipefd[k][1]);
    }
    // Wait for all children
    int status;
    for (int i = 0; i < cmd_count; i++) {
        waitpid(pids[i], &status, 0);
    }
    return 0;
}