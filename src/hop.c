#include "../include/header.h"
#include "../include/function.h"

#ifndef PATH_BUF_SZ
#if defined(PATH_MAX)
#define PATH_BUF_SZ PATH_MAX
#else
#define PATH_BUF_SZ 4096
#endif
#endif

char prev_dir[PATH_BUF_SZ] = "";

static void update_prev_dir(const char *dir) {
    strncpy(prev_dir, dir, PATH_BUF_SZ - 1);
    prev_dir[PATH_BUF_SZ - 1] = '\0';
}

void hop_command(char *args[]) {
    if (args == NULL) return;
    const char *home = getenv("SHELL_HOME");
    if (home == NULL) home = getenv("HOME");

#ifndef _WIN32
    if (home == NULL) {
        struct passwd *pw = getpwuid(getuid());
        if (pw) home = pw->pw_dir;
    }
#else
    if (home == NULL) home = getenv("USERPROFILE");
#endif

    char start_dir[PATH_BUF_SZ];
    if (getcwd(start_dir, sizeof(start_dir)) == NULL) {
        perror("hop: getcwd");
        return;
    }

    int success = 0; // track if we actually changed dirs
    int has_dash = 0; // track if there's a "-" argument
    int hopminus = 0;
    int arg_count = 0; // count total arguments
    
    // Check if there's a "-" argument in the command and count total args
    if (args[1] != NULL) {
        for (int i = 1; args[i] != NULL; ++i) {
            arg_count++;
            if (strcmp(args[i], "-") == 0) {
                has_dash = 1;
            }
        }
    }

    if (args[1] == NULL) {
        if (home == NULL) {
            fprintf(stderr, "hop: No home directory found\n");
            return;
        }
        if (chdir(home) == 0) {
            success = 1;
            update_prev_dir(start_dir);
        }
    } else {
        for (int i = 1; args[i] != NULL; ++i) {
            char current_dir[PATH_BUF_SZ];
            if (getcwd(current_dir, sizeof(current_dir)) == NULL) {
                perror("hop: getcwd");
                continue;
            }
            
            if (strcmp(args[i], "~") == 0) {
                if (home == NULL) {
                    fprintf(stderr, "hop: No home directory found\n");
                    continue;
                }
                if (chdir(home) == 0) {
                    success = 1;
                    // Update prev_dir for ~ only if there's a dash in the command
                    if (has_dash) {
                        update_prev_dir(current_dir);
                    }
                }
                continue;
            }

            if (strcmp(args[i], ".") == 0) {
                // ignore, no change
                continue;
            }

            if (strcmp(args[i], "..") == 0) {
                if (chdir("..") == 0) {
                    success = 1;
                    // Update prev_dir after each ".." ONLY if there's a dash in the command
                    if (has_dash) {
                        update_prev_dir(current_dir);
                    }
                } else {
                    perror("hop");
                }
                continue;
            }
    
            if (strcmp(args[i], "-") == 0) {
                if (prev_dir[0] == '\0' && hopminus==0) {
                    fprintf(stderr, "No such directory!\n");
                    update_prev_dir(current_dir);
                    hopminus=1;
                    continue;
                }

                // Save the target directory before changing
                char temp_prev[PATH_BUF_SZ];
                strncpy(temp_prev, prev_dir, PATH_BUF_SZ - 1);
                temp_prev[PATH_BUF_SZ - 1] = '\0';
                
                if (chdir(temp_prev) == 0) {
                    success = 1;
                    // Only update prev_dir if dash is used standalone (single argument)
                    if (arg_count == 1) {
                        update_prev_dir(current_dir);
                    }
                    // If used in compound command, prev_dir remains unchanged
                } else {
                    fprintf(stderr, "hop: cannot change to '%s': %s\n", temp_prev, strerror(errno));
                }
                continue;
            }

            if (chdir(args[i]) == 0) {
                success = 1;
                // Update prev_dir for regular directories only if there's a dash in the command
                if (has_dash) {
                    update_prev_dir(current_dir);
                }
            } else {
                if (errno == ENOENT) {
                    fprintf(stderr, "No such directory!\n");
                } else {
                    fprintf(stderr, "hop: cannot change to '%s': %s\n", args[i], strerror(errno));
                }
            }
        }
    }

    // Update prev_dir at the end only if we succeeded and there's no dash in the command
    if (success && !has_dash && args[1] != NULL) {
        update_prev_dir(start_dir);
    }
}
