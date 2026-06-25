#include "../include/header.h"
#include "../include/function.h"


//AI code starts here

// Helper: skip whitespace
void skip_ws(const char *input, int *pos) {
    while (input[*pos] && isspace((unsigned char)input[*pos])) (*pos)++;
}

// Parse name: r"[^|&><;]+" or quoted string
int validate_name(const char *input, int *pos) {
    skip_ws(input, pos);
    int start = *pos;
    
    // Handle quoted strings
    if (input[*pos] == '"' || input[*pos] == '\'') {
        char quote = input[*pos];
        (*pos)++; // Skip opening quote
        
        // Find closing quote
        while (input[*pos] && input[*pos] != quote) {
            if (input[*pos] == '\\' && input[*pos + 1]) {
                (*pos) += 2; // Skip escaped character
            } else {
                (*pos)++;
            }
        }
        
        if (input[*pos] == quote) {
            (*pos)++; // Skip closing quote
            return 1;
        } else {
            // Unmatched quote - invalid
            return 0;
        }
    }
    
    // Handle unquoted names
    while (input[*pos] && !strchr("|&><; \t\r\n", input[*pos])) (*pos)++;
    return *pos > start;
}

// Parse input: < name | <name
int validate_input(const char *input, int *pos) {
    skip_ws(input, pos);
    if (input[*pos] != '<') return 0;
    (*pos)++;
    return validate_name(input, pos);
}

// Parse output: > name | >name | >> name | >>name
int validate_output(const char *input, int *pos) {
    skip_ws(input, pos);
    if (input[*pos] == '>') {
        (*pos)++;
        if (input[*pos] == '>') (*pos)++;
        return validate_name(input, pos);
    }
    return 0;
}

// Parse atomic: name (name | input | output)*
int validate_atomic(const char *input, int *pos) {
    if (!validate_name(input, pos)) return 0;
    while (1) {
        int old_pos = *pos;
        if (validate_name(input, pos)) {
            continue;
        }
        *pos = old_pos;
        if (validate_input(input, pos)) {
            continue;
        }
        *pos = old_pos;
        if (validate_output(input, pos)) {
            continue;
        }
        *pos = old_pos;
        break;
    }
    return 1;
}

// Parse cmd_group: atomic (| atomic)*
int validate_cmd_group(const char *input, int *pos) {
    if (!validate_atomic(input, pos)) return 0;
    while (1) {
        int save = *pos;
        skip_ws(input, &save);
        if (input[save] == '|') {
            save++;
            *pos = save;
            if (!validate_atomic(input, pos)) return 0;
        } else {
            break;
        }
    }
    return 1;
}

// Parse shell_cmd: cmd_group ((& | ;) cmd_group)* &?
int validate_shell_cmd(const char *input, int *pos) {
    if (!validate_cmd_group(input, pos)) {
        return 0;
    }

    while (1) {
        int temp_pos = *pos;
        skip_ws(input, &temp_pos);

        if (input[temp_pos] == '&' || input[temp_pos] == ';') {
            char op = input[temp_pos];
            temp_pos++;
            /* If operator is trailing and it's '&' allowed only as final optional, otherwise invalid */
            int after_op = temp_pos;
            if (!validate_cmd_group(input, &after_op)) {
                /* allow trailing '&' if it is last non-space char */
                skip_ws(input, &temp_pos);
                if (op == '&') {
                    /* ensure rest is only whitespace and optional single '&' */
                    skip_ws(input, &temp_pos);
                    if (input[temp_pos] == '\0') {
                        *pos = temp_pos;
                        break;
                    }
                }
                return 0;
            }
            *pos = after_op;
            continue;
        }
        break;
    }

    /* Optional single trailing '&' */
    skip_ws(input, pos);
    if (input[*pos] == '&') {
        (*pos)++;
    }
    skip_ws(input, pos);
    return input[*pos] == '\0';
}

// Main validation function
int is_valid_command(const char *input) {
    int pos = 0;
    return validate_shell_cmd(input, &pos);
}

//AI code ends here