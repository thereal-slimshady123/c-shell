#include "../include/function.h"
#include "../include/header.h"

#ifndef PATH_BUF_SZ
#define PATH_BUF_SZ 4096
#endif

static int is_hidden(const char *name) {
    return name[0] == '.';
}

static int name_cmp(const void *a, const void *b) {
    const char *sa = *(const char **)a;
    const char *sb = *(const char **)b;
    return strcmp(sa, sb);
}

void reveal_command(char *args[]) {
    if (args == NULL) return;

    int show_all = 0;
    int line_by_line = 0;
    int arg_idx = 1;
    int last_dir_set = 0;

    while (args[arg_idx] != NULL && args[arg_idx][0] == '-' && args[arg_idx][1] != '\0') {
        if (strcmp(args[arg_idx], "-") == 0) break;
        const char *p = args[arg_idx] + 1;
        int valid_flag = 1;
        for (; *p; ++p) {
            if (*p == 'a') show_all = 1;
            else if (*p == 'l') line_by_line = 1;
            else {
                valid_flag = 0;
                break;
            }
        }
        if (!valid_flag) {
            fprintf(stderr, "reveal: Invalid flag '%s'\n", args[arg_idx]);
            return;
        }
        arg_idx++;
    }

    const char *target = NULL;
    char temp_path[PATH_BUF_SZ];

    int remaining = 0;
    for (int i = arg_idx; args[i] != NULL; ++i) remaining++;

    if (remaining > 1) {
        fprintf(stderr, "reveal: Invalid Syntax!\n");
        return;
    }

    if (remaining == 0) {
        if (getcwd(temp_path, sizeof(temp_path)) == NULL) {
            perror("reveal: getcwd");
            return;
        }
        target = temp_path;
    } else {
        const char *arg = args[arg_idx];
        if (strcmp(arg, "~") == 0) {
    const char *home = getenv("SHELL_HOME");   // custom home first
    if (home == NULL) home = getenv("HOME");   // then normal HOME

#ifndef _WIN32
    if (home == NULL) {
        struct passwd *pw = getpwuid(getuid());
        if (pw != NULL) {
            home = pw->pw_dir; // fallback to system passwd entry
        }
    }
#else
    if (home == NULL) home = getenv("USERPROFILE");
#endif

    if (home == NULL) {
        fprintf(stderr, "No such directory!\n");
        return;
    }
target = home;
    } else if (strcmp(arg, ".") == 0) {
        if (getcwd(temp_path, sizeof(temp_path)) == NULL) {
            perror("reveal: getcwd");
            return;
        }
        target = temp_path;
        } else if (strcmp(arg, "..") == 0) {
            // Use a safer approach for parent directory resolution
            if (getcwd(temp_path, sizeof(temp_path)) == NULL) {
                fprintf(stderr, "No such directory!\n");
                return;
            }
            // Manually construct parent path to avoid realpath issues
            char *last_slash = strrchr(temp_path, '/');
            if (!last_slash) last_slash = strrchr(temp_path, '\\'); // Windows support
            if (last_slash && last_slash != temp_path) {
                *last_slash = '\0'; // Remove last component
            } else {
                // We're at root, stay at root
                strcpy(temp_path, "/");
#ifdef _WIN32
                // On Windows, handle drive root differently
                if (strlen(temp_path) >= 3 && temp_path[1] == ':') {
                    temp_path[2] = '\\';
                    temp_path[3] = '\0';
                }
#endif
            }
            target = temp_path;
        } else if (strcmp(arg, "-") == 0) {
            if (prev_dir[0] == '\0') {
                fprintf(stderr, "No such directory!\n");
                return;
            }
            target = prev_dir;
        } else {
            target = arg;
        }
    }

    DIR *d = opendir(target);
    if (!d) {
        if (errno == ENOENT) {
            fprintf(stderr, "No such directory!\n");
        } else {
            perror("reveal: opendir");
        }
        return;
    }

    struct dirent *entry;
    char **names = NULL;
    size_t count = 0, cap = 0;
    while ((entry = readdir(d)) != NULL) {
        if (!show_all && is_hidden(entry->d_name)) continue;
        if (count + 1 > cap) {
            size_t newcap = cap == 0 ? 64 : cap * 2;
            char **tmp = realloc(names, newcap * sizeof(char*));
            if (!tmp) {
                for (size_t j = 0; j < count; ++j) free(names[j]);
                free(names);
                closedir(d);
                fprintf(stderr, "reveal: memory allocation failed\n");
                return;
            }
            names = tmp;
            cap = newcap;
        }
        char *dup = malloc(strlen(entry->d_name) + 1);
        if (!dup) {
            for (size_t j = 0; j < count; ++j) free(names[j]);
            free(names);
            closedir(d);
            fprintf(stderr, "reveal: memory allocation failed\n");
            return;
        }
        strcpy(dup, entry->d_name);
        names[count] = dup;
        count++;
    }
    closedir(d);

    if (count > 1 && names != NULL) {
        qsort(names, count, sizeof(char*), name_cmp);
    }

    if (line_by_line) {
        for (size_t i = 0; i < count; ++i) {
            printf("%s\n", names[i]);
            fflush(stdout);
        }
    } else {
        for (size_t i = 0; i < count; ++i) {
            printf("%s", names[i]);
            fflush(stdout);
            if (i + 1 < count) printf(" ");
        }
        if (count > 0) printf("\n");
    }

    for (size_t i = 0; i < count; ++i) free(names[i]);
    free(names);
}