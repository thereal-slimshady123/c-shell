#include "../include/header.h"
#include "../include/function.h"
#include <errno.h>
#include <signal.h>
#ifndef _WIN32
#include <sys/wait.h>
#endif

// #ifdef _WIN32
// #include <windows.h>
// #else
// #include <pwd.h>
// #include <sys/wait.h>
// #include <unistd.h>
// #include <fcntl.h>
// #endif

// void hop_command(char *args[]);
// void reveal_command(char *args[]);
// void log_function(char *args[]);
// void add_to_history(const char *command);
// int is_valid_command(const char *input);
// int run_piped_commands(char **args);

// get_username is defined here to fix the linker error
static void get_username(char *buf, size_t len) {
    if (len == 0) return;
    buf[0] = '\0';
#ifdef _WIN32
    DWORD sz = (DWORD)len;
    if (GetUserNameA(buf, &sz) && sz > 0) {
        return;
    }
    const char *env = getenv("USERNAME");
    if (env) {
        strncpy(buf, env, len);
        buf[len-1] = '\0';
        return;
    }
#else
    const char *env = getenv("USER");
    if (!env) env = getenv("USERNAME");
    if (env) {
        strncpy(buf, env, len);
        buf[len-1] = '\0';
        return;
    }
    struct passwd *pw = getpwuid(getuid());
    if (pw && pw->pw_name) {
        strncpy(buf, pw->pw_name, len);
        buf[len-1] = '\0';
        return;
    }
    char *login = getlogin();
    if (login) {
        strncpy(buf, login, len);
        buf[len-1] = '\0';
        return;
    }
#endif
    strncpy(buf, "user", len);
    buf[len-1] = '\0';
}

int main()
{
    char username[256];
    char hostname[256];
    char cwd[1024];
    get_username(username, sizeof(username));

#ifdef _WIN32
    DWORD size = sizeof(hostname);
    if (!GetComputerNameA(hostname, &size)) {
        strcpy(hostname, "system");
    }
#else
    if (gethostname(hostname, sizeof(hostname)) != 0) {
        strcpy(hostname, "system");
    }
#endif

    char home[1024];
    if (getcwd(home, sizeof(home)) == NULL) {
        strcpy(home, ".");
    }
    size_t home_len = strlen(home);
#ifndef _WIN32
    setenv("SHELL_HOME", home, 1);
#else
    _putenv_s("SHELL_HOME", home);
#endif

    // Setup signal handlers for job control
    setup_signal_handlers();

    while (1)
    {
        if (getcwd(cwd, sizeof(cwd)) == NULL)
        {
            strcpy(cwd, ".");
        }
        
        if (home_len > 0 && (strncmp(cwd, home, home_len) == 0) &&
            (cwd[home_len] == '\0' || cwd[home_len] == '/' || cwd[home_len] == '\\')) {
            if (cwd[home_len] == '\0') {
                printf("<%s@%s:~> ", username, hostname);
            } else {
                printf("<%s@%s:~%s> ", username, hostname, cwd + home_len);
            }
        } else {
            printf("<%s@%s:%s> ", username, hostname, cwd);
        }
        fflush(stdout);
        
        char input[1024];
        
        if (!fgets(input, sizeof(input), stdin)) {
            // EOF detected (Ctrl-D)
            handle_eof();
        }
        input[strcspn(input, "\n")] = 0;
        
        // Check for completed background processes before parsing input
        check_background_jobs();
        
        if (strlen(input) == 0) {
            continue;
        }

        if (strcmp(input, "exit") == 0) {
            break;
        }

        if (!is_valid_command(input)) {
            printf("Invalid Syntax!\n");
            continue;
        }

        // Count semicolons for sequential execution
        int semicolon_count = 0;
        for (int i = 0; input[i] != '\0'; i++) {
            if (input[i] == ';') {
                semicolon_count++;
            }
        }
        
        int semicolon_flag = (semicolon_count > 0) ? 1 : 0;
        
        // Make a safe copy of input BEFORE parsing it (parsing modifies the original)
        char input_copy[1024];
        strncpy(input_copy, input, sizeof(input_copy) - 1);
        input_copy[sizeof(input_copy) - 1] = '\0';
        
        // Handle sequential execution with semicolons
        if (semicolon_flag) {
            char *commands[64]; // Array to store individual commands
            int cmd_count = 0;
            
            // Split input by semicolons
            char input_temp[1024];
            strcpy(input_temp, input);
            char *token = strtok(input_temp, ";");
            while (token != NULL && cmd_count < 63) {
                // Remove leading/trailing whitespace
                while (isspace((unsigned char)*token)) token++;
                if (strlen(token) > 0) {
                    commands[cmd_count] = malloc(strlen(token) + 1);
                    strcpy(commands[cmd_count], token);
                    cmd_count++;
                }
                token = strtok(NULL, ";");
            }
            
            // Execute each command sequentially
            for (int exec_count = 0; exec_count < cmd_count; exec_count++) {
                char *current_cmd = commands[exec_count];
                
                // Skip empty commands
                if (strlen(current_cmd) == 0) continue;
                
                // Parse current command into args
                char *args[64];
                int argc = 0;
                char *p = current_cmd;
                
                // Check if this is an echo command
                char *temp_p = current_cmd;
                while (isspace((unsigned char)*temp_p)) temp_p++;
                int is_echo = (strncmp(temp_p, "echo", 4) == 0 && 
                              (temp_p[4] == '\0' || isspace((unsigned char)temp_p[4])));
                
                while (*p != '\0' && argc < (int)(sizeof(args)/sizeof(args[0]) - 1)) {
                    while (isspace((unsigned char)*p)) ++p;
                    if (*p == '\0') break;
                    char *start = p;
                    if (*p == '"' || *p == '\'') {
                        char quote = *p;
                if (is_echo && argc > 0) {
                    // For echo command arguments, preserve quotes
                    start = p;
                    ++p;
                    while (*p && *p != quote) {
                        if (*p == '\\' && p[1]) p += 2; else ++p;
                    }
                    if (*p == quote) {
                        ++p; // Move past closing quote but don't null it
                    }
                    // Find end of this argument
                    while (*p && !isspace((unsigned char)*p)) ++p;
                    if (*p) {
                        *p++ = '\0';
                    }
                    args[argc++] = start;
                        } else {
                            // For non-echo or command name, strip quotes
                            ++p;
                            start = p;
                            while (*p && *p != quote) {
                                if (*p == '\\' && p[1]) p += 2; else ++p;
                            }
                            if (*p == quote) {
                                *p++ = '\0';
                            }
                            args[argc++] = start;
                        }
                    } else {
                        start = p;
                        while (*p && !isspace((unsigned char)*p)) {
                            ++p;
                        }
                        if (*p) {
                            *p++ = '\0';
                        }
                        args[argc++] = start;
                    }
                }
                args[argc] = NULL;
                
                if (argc == 0) continue;
                
                // Execute the command (simplified version - no pipes or redirections for semicolon commands)
                // Check for background execution first
                int is_background = has_background_operator(args, argc);
                
                if (is_background && (strcmp(args[0], "hop") == 0 || strcmp(args[0], "reveal") == 0 || strcmp(args[0], "log") == 0)) {
                    // Execute built-in command in background
                    if (execute_builtin_background(args, argc, current_cmd) != 0) {
                        fprintf(stderr, "Failed to execute background built-in command\n");
                    }
                } else if (strcmp(args[0], "hop") == 0) {
                    hop_command(args);
                } else if (strcmp(args[0], "reveal") == 0) {
                    reveal_command(args);
                } else if (strcmp(args[0], "log") == 0) {
                    log_function(args);
                } else {
                    // Check for background execution in this command
                    int is_background = has_background_operator(args, argc);
                    
                    if (is_background) {
                        // Execute in background
                        if (execute_background_command(args, argc, current_cmd) != 0) {
                            fprintf(stderr, "Failed to execute background command\n");
                        }
                    } else {
                        // External command - foreground
                        int rc = fork();
                        if (rc < 0) {
                            perror("fork failed");
                            continue;
                        } else if (rc == 0) {
                            if (execvp(args[0], args) < 0) {
                                fprintf(stderr, "Command not found\n");
                                exit(1);
                            }
                        } else {
                            wait(NULL);
                        }
                    }
                }
            }
            
            // Free allocated memory
            for (int i = 0; i < cmd_count; i++) {
                free(commands[i]);
            }
            
            // Add original input to history
            add_to_history(input_copy);
            continue; // Skip the regular command processing
        }

        char *args[64];
        int argc = 0;
        char *p = input;
        
        // First pass: check if this is an echo command
        char *temp_p = input;
        while (isspace((unsigned char)*temp_p)) temp_p++;
        int is_echo = (strncmp(temp_p, "echo", 4) == 0 && 
                      (temp_p[4] == '\0' || isspace((unsigned char)temp_p[4])));
        
        while (*p != '\0' && argc < (int)(sizeof(args)/sizeof(args[0]) - 1)) {
            while (isspace((unsigned char)*p)) ++p;
            if (*p == '\0') break;
            char *start = p;
            if (*p == '"' || *p == '\'') {
                char quote = *p;
                if (is_echo && argc > 0) {
                    // For echo command arguments, preserve quotes
                    start = p;
                    ++p;
                    while (*p && *p != quote) {
                        if (*p == '\\' && p[1]) p += 2; else ++p;
                    }
                    if (*p == quote) {
                        ++p; // Move past closing quote but don't null it
                    }
                    // Find end of this argument
                    while (*p && !isspace((unsigned char)*p)) ++p;
                    if (*p) {
                        *p++ = '\0';
                    }
                    args[argc++] = start;
                } else {
                    // For non-echo or command name, strip quotes
                    ++p;
                    start = p;
                    while (*p && *p != quote) {
                        if (*p == '\\' && p[1]) p += 2; else ++p;
                    }
                    if (*p == quote) {
                        *p++ = '\0';
                    }
                    args[argc++] = start;
                }
            } else {
                start = p;
                while (*p && !isspace((unsigned char)*p)) {
                    ++p;
                }
                if (*p) {
                    *p++ = '\0';
                }
                args[argc++] = start;
            }
        }
        args[argc] = NULL;

        if (argc == 0) continue;

        // Check for pipes first - if found, handle the entire pipeline
        int has_pipe = 0;
        for (int i = 0; i < argc; i++) {
            if (strcmp(args[i], "|") == 0) {
                has_pipe = 1;
                break;
            }
        }
        
        if (has_pipe) {
            // Check if the entire pipeline should run in background
            int is_background = has_background_operator(args, argc);
            
            if (is_background) {
                // Remove the & from the last argument for pipe processing
                remove_background_operator(args, argc);
                
                // Fork to run the entire pipeline in background
                pid_t pipeline_pid = fork();
                if (pipeline_pid < 0) {
                    perror("fork failed for background pipeline");
                } else if (pipeline_pid == 0) {
                    // Child: run the pipeline
                    // Background processes should not have access to terminal input/output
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
                    setpgid(0, 0);
                    run_piped_commands(args);
                    exit(0);
                } else {
                    // Parent: add to background jobs
                    add_background_job(pipeline_pid, "pipeline");
                }
            } else {
                // Run pipeline in foreground
                run_piped_commands(args);
            }
            add_to_history(input_copy);
            continue; // Skip the rest of the command processing
        }

        // Check for background execution for all commands (including built-ins)
        int is_background = has_background_operator(args, argc);
        
        if (is_background && (strcmp(args[0], "hop") == 0 || strcmp(args[0], "reveal") == 0 || strcmp(args[0], "log") == 0)) {
            // Execute built-in command in background
            if (execute_builtin_background(args, argc, input_copy) == 0) {
                add_to_history(input_copy);
            } else {
                fprintf(stderr, "Failed to execute background built-in command\n");
            }
            continue;
        }
        else if (strcmp(args[0], "hop") == 0) {
            hop_command(args);
            add_to_history(input_copy);
        } 
        else if (strcmp(args[0], "reveal") == 0) {
            // keep your existing reveal redirection handling
            int stdout_backup = -1;
            for(int i=0;args[i]!=NULL;i++)
            {
                if(strcmp(args[i],">")==0)
                {
                    if(args[i+1]==NULL)
                    {
                        fprintf(stderr, "Invalid Syntax: missing file for output redirection.\n");
                        break;
                    }
                    stdout_backup = dup(STDOUT_FILENO);
                    if (stdout_backup < 0) {
                        perror("dup failed");
                        break;
                    }
                    int fd_out = open(args[i+1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
                    if (fd_out < 0) {
                        perror("open output file");
                        close(stdout_backup);
                        break;
                    }
                    dup2(fd_out, STDOUT_FILENO);
                    close(fd_out);
                    args[i] = NULL;
                    break;
                }
                else if(strcmp(args[i],">>")==0)
                {
                    if(args[i+1]==NULL)
                    {
                        fprintf(stderr, "Invalid Syntax: missing file for output redirection.\n");
                        break;
                    }
                    stdout_backup = dup(STDOUT_FILENO);
                    if (stdout_backup < 0) {
                        perror("dup failed");
                        break;
                    }
                    int fd_out = open(args[i+1], O_WRONLY | O_CREAT | O_APPEND, 0644);
                    if (fd_out < 0) {
                        perror("open output file");
                        close(stdout_backup);
                        break;
                    }
                    dup2(fd_out, STDOUT_FILENO);
                    close(fd_out);
                    args[i] = NULL;
                    break;
                }
            }
            reveal_command(args);
            if (stdout_backup != -1) {
                dup2(stdout_backup, STDOUT_FILENO);
                close(stdout_backup);
            }
            
            add_to_history(input_copy);
        } 
        else if (strcmp(args[0], "log") == 0) {
            // keep your existing log redirection handling
            int stdout_backup = -1;  
            for(int i=0;args[i]!=NULL;i++)
            {
                if(strcmp(args[i], ">")==0)
                {
                    if(args[i+1]==NULL)
                    {
                        fprintf(stderr, "Invalid Syntax: missing file for output redirection.\n");
                        break;
                    }
                    stdout_backup = dup(STDOUT_FILENO);
                    if (stdout_backup < 0) {
                        perror("dup failed");
                        break;
                    }
                    int fd_out = open(args[i+1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
                    if (fd_out < 0) {
                        perror("open output file");
                        close(stdout_backup);
                        break;
                    }
                    dup2(fd_out, STDOUT_FILENO);
                    close(fd_out);
                    args[i] = NULL;
                    break;
                }
                else if(strcmp(args[i], ">>")==0)
                {
                    if(args[i+1]==NULL)
                    {
                        fprintf(stderr, "Invalid Syntax: missing file for output redirection.\n");
                        break;
                    }
                    stdout_backup = dup(STDOUT_FILENO);
                    if (stdout_backup < 0) {
                        perror("dup failed");
                        break;
                    }
                    int fd_out = open(args[i+1], O_WRONLY | O_CREAT | O_APPEND, 0644);
                    if (fd_out < 0) {
                        perror("open output file");
                        close(stdout_backup);
                        break;
                    }
                    dup2(fd_out, STDOUT_FILENO);
                    close(fd_out);
                    args[i] = NULL;
                    break;
                }
            }
            log_function(args);
            if (stdout_backup != -1) {
                dup2(stdout_backup, STDOUT_FILENO);
                close(stdout_backup);
            }
            add_to_history(input_copy);
        }
        else if (strcmp(args[0], "activities") == 0) {
            activities_command(args);
            add_to_history(input_copy);
        }
        else if (strcmp(args[0], "ping") == 0) {
            ping_command(args);
            add_to_history(input_copy);
        }
        else if (strcmp(args[0], "fg") == 0) {
            fg_command(args);
            add_to_history(input_copy);
        }
        else if (strcmp(args[0], "bg") == 0) {
            bg_command(args);
            add_to_history(input_copy);
        }
        else
        {
            // Check for background execution first
            int is_background = has_background_operator(args, argc);
            
            if (is_background) {
                // Execute in background
                if (execute_background_command(args, argc, input_copy) == 0) {
                    add_to_history(input_copy);
                } else {
                    fprintf(stderr, "Failed to execute background command\n");
                }
                continue;
            }
            
            // ----- FIXED EXTERNAL COMMAND HANDLING -----
            char *input_file  = NULL;
            char *output_file = NULL;
            int append_flag   = 0;
            int parse_error   = 0;

            // IMPORTANT: iterate to argc, not until args[i] == NULL
            for (int i = 0; i < argc; i++) {
                if (!args[i]) continue;

                if (strcmp(args[i], "<") == 0) {
                    if (i + 1 >= argc || !args[i + 1]) {
                        fprintf(stderr, "Invalid Syntax: missing file for input redirection.\n");
                        parse_error = 1;
                        break;
                    }
                    input_file = args[i + 1];
                    args[i] = NULL;
                    args[i + 1] = NULL;
                    i++; // skip the filename we just nulled
                    continue;
                }

                if (strcmp(args[i], ">") == 0 || strcmp(args[i], ">>") == 0) {
                    if (i + 1 >= argc || !args[i + 1]) {
                        fprintf(stderr, "Invalid Syntax: missing file for output redirection.\n");
                        parse_error = 1;
                        break;
                    }
                    output_file = args[i + 1];
                    append_flag = (args[i][1] == '>'); // ">>" => append
                    args[i] = NULL;
                    args[i + 1] = NULL;
                    i++; // skip the filename we just nulled
                    continue;
                }
            }

            if (parse_error) {
                add_to_history(input_copy);
                continue; // back to prompt
            }

            // Compact args so execvp() doesn't see NULLs in the middle
            int k = 0;
            for (int i = 0; i < argc; i++) {
                if (args[i]) args[k++] = args[i];
            }
            args[k] = NULL;

            int rc = fork();
            if (rc < 0) {
                perror("fork failed");
                continue;
            } else if (rc == 0) {
                // Child: create new process group for proper signal handling
                setpgid(0, 0);
                
                // Apply redirections
                if (input_file) {
                    int fd_in = open(input_file, O_RDONLY);
                    if (fd_in < 0) {
                        if (errno == ENOENT) {
                            fprintf(stderr, "No such file or directory!\n");
                        } else {
                            perror("open input file");
                        }
                        _exit(1);
                    }
                    dup2(fd_in, STDIN_FILENO);
                    close(fd_in);
                }

                if (output_file) {
                    int flags = O_WRONLY | O_CREAT | (append_flag ? O_APPEND : O_TRUNC);
                    int fd_out = open(output_file, flags, 0644);
                    if (fd_out < 0) {
                        perror("open output file");
                        _exit(1);
                    }
                    dup2(fd_out, STDOUT_FILENO);
                    close(fd_out);
                }

                if (execvp(args[0], args) < 0) {
                    fprintf(stderr, "Command not found\n");
                    _exit(1);
                }
            } else {
                // Parent
                // Set process group for the child
                setpgid(rc, rc);
                
                // Set this as the current foreground process
                set_foreground_process(rc, rc);
                
                // Add to job list for tracking
                add_exotic_job(rc, args[0]);
                
                // Wait for foreground process with proper signal handling
                int status;
                pid_t waited_pid;
                while ((waited_pid = waitpid(rc, &status, WUNTRACED)) > 0) {
                    if (WIFSTOPPED(status)) {
                        // Process was stopped (Ctrl+Z) - signal handler will print message
                        break;
                    } else if (WIFEXITED(status) || WIFSIGNALED(status)) {
                        // Process exited normally or was killed
                        break;
                    }
                }
                
                if (waited_pid < 0 && errno != EINTR) {
                    perror("waitpid failed");
                }
                
                // Clear foreground process when done
                clear_foreground_process();
                add_to_history(input_copy);
            }
        }

    }
    return 0;
}
