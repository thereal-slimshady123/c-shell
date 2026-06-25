// Standard library includes for all source files
#ifndef SHELL_HEADER_H
#define SHELL_HEADER_H
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#ifdef __unix__
#include <pwd.h>
#include <unistd.h>
#endif
#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#define getcwd _getcwd
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#endif
#include <errno.h>
#include <limits.h>
#include <dirent.h>
#include <fcntl.h>

// Token types for shell grammar (rename to avoid collision with Windows types)
typedef enum {
	TOKEN_WORD,
	TOKEN_PIPE,
	TOKEN_AND,
	TOKEN_SEMI,
	TOKEN_INPUT,
	TOKEN_OUTPUT,
	TOKEN_OUTPUT_APPEND,
	TOKEN_EOF
} ShellTokenType;

typedef struct {
	ShellTokenType type;
	char value[1024];
} ShellToken;

typedef struct {
	const char *input;
	size_t pos;
	ShellToken current;
} Tokenizer;

typedef enum {
	NODE_ATOMIC,
	NODE_PIPE,
	NODE_CMDGROUP,
	NODE_SEQ,
	NODE_BG
} NodeType;

typedef struct ASTNode {
	NodeType type;
	char *cmd;
	char *input_file;
	char *output_file;
	int append;
	struct ASTNode *left;
	struct ASTNode *right;
	struct ASTNode *next;
} ASTNode;

#endif // SHELL_HEADER_H