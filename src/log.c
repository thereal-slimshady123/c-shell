#include "../include/header.h"
#include "../include/function.h"

// #ifndef PATH_BUF_SZ
// #if defined(PATH_MAX)
// #define PATH_BUF_SZ PATH_MAX
// #else
// #define PATH_BUF_SZ 4096
// #endif
// #endif

// static char prev_dir[PATH_BUF_SZ] = "";

// static void update_prev_dir(const char *dir) {
//     strncpy(prev_dir, dir, PATH_BUF_SZ - 1);
//     prev_dir[PATH_BUF_SZ - 1] = '\0';
// }

// void hop_command(char *args[]) {
//     if (args == NULL) return;
//     const char *home = getenv("SHELL_HOME");
//     if (home == NULL) home = getenv("HOME");

// #ifndef _WIN32
//     if (home == NULL) {
//         struct passwd *pw = getpwuid(getuid());
//         if (pw) home = pw->pw_dir;
//     }
// #else
//     if (home == NULL) home = getenv("USERPROFILE");
// #endif

//     char start_dir[PATH_BUF_SZ];
//     if (getcwd(start_dir, sizeof(start_dir)) == NULL) {
//         perror("hop: getcwd");
//         return;
//     }

//     int success = 0; // track if we actually changed dirs

//     if (args[1] == NULL) {
//         if (home == NULL) {
//             fprintf(stderr, "hop: No home directory found\n");
//             return;
//         }
//         if (chdir(home) == 0) success = 1;
//     } else {
//         for (int i = 1; args[i] != NULL; ++i) {
//             if (strcmp(args[i], "~") == 0) {
//                 if (home == NULL) {
//                     fprintf(stderr, "hop: No home directory found\n");
//                     continue;
//                 }
//                 if (chdir(home) == 0) success = 1;
//                 continue;
//             }

//             if (strcmp(args[i], ".") == 0) {
//                 // ignore, no change
//                 continue;
//             }

//             if (strcmp(args[i], "..") == 0) {
//                 if (chdir("..") == 0) success = 1;
//                 else perror("hop");
//                 continue;
//             }

//             if (strcmp(args[i], "-") == 0) {
//                 if (prev_dir[0] == '\0') {
//                     fprintf(stderr, "hop: OLDPWD not set\n");
//                     continue;
//                 }
//                 if (chdir(prev_dir) == 0) success = 1;
//                 else fprintf(stderr, "hop: cannot change to '%s': %s\n", prev_dir, strerror(errno));
//                 continue;
//             }

//             if (chdir(args[i]) == 0) {
//                 success = 1;
//             } else {
//                 if (errno == ENOENT) {
//                     fprintf(stderr, "No such directory!\n");
//                 } else {
//                     fprintf(stderr, "hop: cannot change to '%s': %s\n", args[i], strerror(errno));
//                 }
//             }
//         }
//     }

//     // finally update prev_dir only once if we succeeded
//     if (success) {
//         update_prev_dir(start_dir);
//     }
// }

// static int is_hidden(const char *name) {
//     return name[0] == '.';
// }

// static int name_cmp(const void *a, const void *b) {
//     const char *sa = *(const char **)a;
//     const char *sb = *(const char **)b;
//     return strcmp(sa, sb);
// }

// void reveal_command(char *args[]) {
//     if (args == NULL) return;

//     int show_all = 0;
//     int line_by_line = 0;
//     int arg_idx = 1;

//     while (args[arg_idx] != NULL && args[arg_idx][0] == '-' && args[arg_idx][1] != '\0') {
//         if (strcmp(args[arg_idx], "-") == 0) break;
//         const char *p = args[arg_idx] + 1;
//         int valid_flag = 1;
//         for (; *p; ++p) {
//             if (*p == 'a') show_all = 1;
//             else if (*p == 'l') line_by_line = 1;
//             else {
//                 valid_flag = 0;
//                 break;
//             }
//         }
//         if (!valid_flag) {
//             fprintf(stderr, "reveal: Invalid flag '%s'\n", args[arg_idx]);
//             return;
//         }
//         arg_idx++;
//     }

//     const char *target = NULL;
//     char temp_path[PATH_BUF_SZ];

//     int remaining = 0;
//     for (int i = arg_idx; args[i] != NULL; ++i) remaining++;

//     if (remaining > 1) {
//         fprintf(stderr, "reveal: Invalid Syntax!\n");
//         return;
//     }

//     if (remaining == 0) {
//         if (getcwd(temp_path, sizeof(temp_path)) == NULL) {
//             perror("reveal: getcwd");
//             return;
//         }
//         target = temp_path;
//     } else {
//         const char *arg = args[arg_idx];
//         if (strcmp(arg, "~") == 0) {
// #ifdef _WIN32
//             target = getenv("USERPROFILE");
// #else
//             target = getenv("HOME");
//             if (target == NULL) {
//                 struct passwd *pw = getpwuid(getuid());
//                 if (pw != NULL) {
//                     target = pw->pw_dir;
//                 }
//             }
// #endif
//             if (target == NULL) {
//                 fprintf(stderr, "No such directory!\n");
//                 return;
//             }
//         } else if (strcmp(arg, ".") == 0) {
//             if (getcwd(temp_path, sizeof(temp_path)) == NULL) {
//                 perror("reveal: getcwd");
//                 return;
//             }
//             target = temp_path;
//         } else if (strcmp(arg, "..") == 0) {
//             // Use a safer approach for parent directory resolution
//             if (getcwd(temp_path, sizeof(temp_path)) == NULL) {
//                 fprintf(stderr, "No such directory!\n");
//                 return;
//             }
//             // Manually construct parent path to avoid realpath issues
//             char *last_slash = strrchr(temp_path, '/');
//             if (!last_slash) last_slash = strrchr(temp_path, '\\'); // Windows support
//             if (last_slash && last_slash != temp_path) {
//                 *last_slash = '\0'; // Remove last component
//             } else {
//                 // We're at root, stay at root
//                 strcpy(temp_path, "/");
// #ifdef _WIN32
//                 // On Windows, handle drive root differently
//                 if (strlen(temp_path) >= 3 && temp_path[1] == ':') {
//                     temp_path[2] = '\\';
//                     temp_path[3] = '\0';
//                 }
// #endif
//             }
//             target = temp_path;
//         } else if (strcmp(arg, "-") == 0) {
//             if (prev_dir[0] == '\0') {
//                 fprintf(stderr, "No such directory!\n");
//                 return;
//             }
//             target = prev_dir;
//         } else {
//             target = arg;
//         }
//     }

//     DIR *d = opendir(target);
//     if (!d) {
//         if (errno == ENOENT) {
//             fprintf(stderr, "No such directory!\n");
//         } else {
//             perror("reveal: opendir");
//         }
//         return;
//     }

//     struct dirent *entry;
//     char **names = NULL;
//     size_t count = 0, cap = 0;
//     while ((entry = readdir(d)) != NULL) {
//         if (!show_all && is_hidden(entry->d_name)) continue;
//         if (count + 1 > cap) {
//             size_t newcap = cap == 0 ? 64 : cap * 2;
//             char **tmp = realloc(names, newcap * sizeof(char*));
//             if (!tmp) {
//                 for (size_t j = 0; j < count; ++j) free(names[j]);
//                 free(names);
//                 closedir(d);
//                 fprintf(stderr, "reveal: memory allocation failed\n");
//                 return;
//             }
//             names = tmp;
//             cap = newcap;
//         }
//         char *dup = malloc(strlen(entry->d_name) + 1);
//         if (!dup) {
//             for (size_t j = 0; j < count; ++j) free(names[j]);
//             free(names);
//             closedir(d);
//             fprintf(stderr, "reveal: memory allocation failed\n");
//             return;
//         }
//         strcpy(dup, entry->d_name);
//         names[count] = dup;
//         count++;
//     }
//     closedir(d);

//     if (count > 1 && names != NULL) {
//         qsort(names, count, sizeof(char*), name_cmp);
//     }

//     if (line_by_line) {
//         for (size_t i = 0; i < count; ++i) {
//             printf("%s\n", names[i]);
//         }
//     } else {
//         for (size_t i = 0; i < count; ++i) {
//             printf("%s", names[i]);
//             if (i + 1 < count) printf(" ");
//         }
//         if (count > 0) printf("\n");
//     }

//     for (size_t i = 0; i < count; ++i) free(names[i]);
//     free(names);
//}

#define MAX_LOG_SIZE 15
#define MAX_CMD_LENGTH 1024
static char command_log[MAX_LOG_SIZE][MAX_CMD_LENGTH];
static int log_count = 0;
static int log_start = 0;

static void load_command_history() {
    FILE *file = fopen(".shell_history", "r");
    if (file == NULL) {
        return;
    }
    char line[MAX_CMD_LENGTH];
    log_count = 0;
    log_start = 0;
    while (fgets(line, sizeof(line), file) != NULL && log_count < MAX_LOG_SIZE) {
        line[strcspn(line, "\n")] = '\0';
        strcpy(command_log[log_count], line);
        log_count++;
    }
    fclose(file);
}

static void save_command_history() {
    FILE *file = fopen(".shell_history", "a");
    if (file == NULL) {
        return;
    }
    for (int i = 0; i < log_count; i++) {
        int index = (log_start + i) % MAX_LOG_SIZE;
        fprintf(file, "%s\n", command_log[index]);
    }
    fclose(file);
}

void add_to_history(const char *command) {
    if (command == NULL || strlen(command) == 0) {
        return;
    }
    
    if (strlen(command) >= MAX_CMD_LENGTH) {
        return; 
    }
    
    char cmd_copy[MAX_CMD_LENGTH];
    strncpy(cmd_copy, command, MAX_CMD_LENGTH - 1);
    cmd_copy[MAX_CMD_LENGTH - 1] = '\0';
    
    char *token = strtok(cmd_copy, " \t\n");
    if (token != NULL && strcmp(token, "log") == 0) {
        return;
    }
    
    if (log_count > 0) {
        int last_index = (log_start + log_count - 1) % MAX_LOG_SIZE;
        if (strcmp(command_log[last_index], command) == 0) {
            return; 
        }
    }
    
    if (log_count < MAX_LOG_SIZE) {
        strncpy(command_log[log_count], command, MAX_CMD_LENGTH - 1);
        command_log[log_count][MAX_CMD_LENGTH - 1] = '\0';
        log_count++;
    } else {
        strncpy(command_log[log_start], command, MAX_CMD_LENGTH - 1);
        command_log[log_start][MAX_CMD_LENGTH - 1] = '\0';
        log_start = (log_start + 1) % MAX_LOG_SIZE;
    }
    
    save_command_history();
}

void log_function(char *args[]) {
    static int history_loaded = 0;
    if (!history_loaded) {
        load_command_history();
        history_loaded = 1;
    }
    
    if (args == NULL || args[1] == NULL) {
        for (int i = 0; i < log_count; i++) {
            int index = (log_start + i) % MAX_LOG_SIZE;
            if (i > 0) {
                printf("\r\n");
            }
            printf("%s", command_log[index]);
            fflush(stdout);
        }
        if (log_count > 0) {
            printf("\n");
        }
        return;
    }
    if (strcmp(args[1], "purge") == 0) {
        log_count = 0;
        log_start = 0;
        save_command_history();
        return;
    }
    
    if (strcmp(args[1], "execute") == 0) {
        if (args[2] == NULL) {
            fprintf(stderr, "log: execute requires an index\n");
            return;
        }
        int index = atoi(args[2]);
        if (index < 1 || index > log_count) {
            fprintf(stderr, "log: invalid index\n");
            return;
        }
        
        int actual_index = (log_start + log_count - index) % MAX_LOG_SIZE;
        
        // Get the command to execute
        char *cmd_to_execute = command_log[actual_index];
        
        // Parse the command into tokens for builtin commands
        char cmd_copy[MAX_CMD_LENGTH];
        strncpy(cmd_copy, cmd_to_execute, sizeof(cmd_copy) - 1);
        cmd_copy[sizeof(cmd_copy) - 1] = '\0';
        
        char *exec_args[64];
        int exec_argc = 0;
        char *p = cmd_copy;
        while (*p != '\0' && exec_argc < 63) {
            while (isspace((unsigned char)*p)) ++p;
            if (*p == '\0') break;
            char *start = p;
            if (*p == '"' || *p == '\'') {
                char quote = *p++;
                start = p;
                while (*p && *p != quote) {
                    if (*p == '\\' && p[1]) p += 2; else ++p;
                }
                if (*p == quote) {
                    *p++ = '\0';
                }
                exec_args[exec_argc++] = start;
            } else {
                start = p;
                while (*p && !isspace((unsigned char)*p)) {
                    ++p;
                }
                if (*p) {
                    *p++ = '\0';
                }
                exec_args[exec_argc++] = start;
            }
        }
        exec_args[exec_argc] = NULL;
        
        if (exec_argc > 0) {
            // Check if this command should run in background
            int is_background = has_background_operator(exec_args, exec_argc);
            
            // Handle background execution for built-in commands
            if (is_background && (strcmp(exec_args[0], "hop") == 0 || strcmp(exec_args[0], "reveal") == 0)) {
                if (execute_builtin_background(exec_args, exec_argc, cmd_to_execute) != 0) {
                    fprintf(stderr, "Failed to execute background built-in command\n");
                }
                return;
            }
            
            // Execute builtin commands directly (foreground)
            if (strcmp(exec_args[0], "hop") == 0) {
                hop_command(exec_args);
            } else if (strcmp(exec_args[0], "reveal") == 0) {
                reveal_command(exec_args);
            } else {
                // External command execution with full redirection support
                char *input_file  = NULL;
                char *output_file = NULL;
                int append_flag   = 0;
                int parse_error   = 0;

                // Parse redirections from exec_args
                for (int i = 0; i < exec_argc; i++) {
                    if (!exec_args[i]) continue;

                    if (strcmp(exec_args[i], "<") == 0) {
                        if (i + 1 >= exec_argc || !exec_args[i + 1]) {
                            fprintf(stderr, "Invalid Syntax: missing file for input redirection.\n");
                            parse_error = 1;
                            break;
                        }
                        input_file = exec_args[i + 1];
                        exec_args[i] = NULL;
                        exec_args[i + 1] = NULL;
                        i++; // skip the filename we just nulled
                        continue;
                    }

                    if (strcmp(exec_args[i], ">") == 0 || strcmp(exec_args[i], ">>") == 0) {
                        if (i + 1 >= exec_argc || !exec_args[i + 1]) {
                            fprintf(stderr, "Invalid Syntax: missing file for output redirection.\n");
                            parse_error = 1;
                            break;
                        }
                        output_file = exec_args[i + 1];
                        append_flag = (exec_args[i][1] == '>'); // ">>" => append
                        exec_args[i] = NULL;
                        exec_args[i + 1] = NULL;
                        i++; // skip the filename we just nulled
                        continue;
                    }
                }

                if (parse_error) {
                    return; // Skip execution on parse error
                }

                // Compact exec_args so execvp() doesn't see NULLs in the middle
                int k = 0;
                for (int i = 0; i < exec_argc; i++) {
                    if (exec_args[i]) exec_args[k++] = exec_args[i];
                }
                exec_args[k] = NULL;

                // If background operator is present, run in background
                if (is_background) {
                    if (execute_background_command(exec_args, exec_argc, cmd_to_execute) != 0) {
                        fprintf(stderr, "Failed to execute background command\n");
                    }
                    return;
                }

                pid_t rc = fork();
                if (rc < 0) {
                    perror("fork failed");
                } else if (rc == 0) {
                    // Child process: apply redirections
                    if (input_file) {
                        int fd_in = open(input_file, O_RDONLY);
                        if (fd_in < 0) {
                            perror("open input file");
                            exit(1);
                        }
                        dup2(fd_in, STDIN_FILENO);
                        close(fd_in);
                    }

                    if (output_file) {
                        int flags = O_WRONLY | O_CREAT | (append_flag ? O_APPEND : O_TRUNC);
                        int fd_out = open(output_file, flags, 0644);
                        if (fd_out < 0) {
                            perror("open output file");
                            exit(1);
                        }
                        dup2(fd_out, STDOUT_FILENO);
                        close(fd_out);
                    }

                    if (execvp(exec_args[0], exec_args) < 0) {
                        perror("exec failed");
                        exit(1);
                    }
                } else {
                    // Parent process: wait for child
                    int status;
                    pid_t waited = waitpid(rc, &status, 0);
                    if (waited < 0) {
                        perror("waitpid failed");
                    }
                }
            }
        }
        // Do not store the executed command in history per requirement
        return;
    }
    
    fprintf(stderr, "log: invalid syntax\n");
}