#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>

#define MAX_LINE 1024
#define MAX_ARGS 100

char **paths = NULL;
int path_count = 0;

void error_message() {
    char error_message[30] = "An error has occurred\n";
    write(STDERR_FILENO, error_message, strlen(error_message));
}

char **parse_line(char *line, const char *delim) {
    char **tokens = malloc(MAX_ARGS * sizeof(char *));
    char *token = strtok(line, delim);
    int i = 0;
  
    while (token != NULL) {
        tokens[i++] = token;
        token = strtok(NULL, delim);
    }
    tokens[i] = NULL;
    return tokens;
}

void execute_command(char **args) {
    if (args[0] == NULL) return;

    if (strcmp(args[0], "exit") == 0) {
        if (args[1] != NULL) {
            error_message(); 
            return;
        }
        exit(0);
    } 
    else if (strcmp(args[0], "cd") == 0) {
        if (args[1] == NULL || args[2] != NULL) {
            error_message();
            return;
        }
        if (chdir(args[1]) != 0) {
            error_message();
        }
        return; 
    } 
    else if (strcmp(args[0], "path") == 0) {
        for (int i = 0; i < path_count; i++) {
            free(paths[i]);
        }
        free(paths);
        
        path_count = 0;
        for (int i = 1; args[i] != NULL; i++) {
            path_count++;
        }
        
        paths = malloc(path_count * sizeof(char *));
        for (int i = 0; i < path_count; i++) {
            paths[i] = strdup(args[i + 1]); 
        }
        return; 
    }
    
    int redirect_index = -1;
    char *outfile = NULL;
    int has_error = 0;

    for (int i = 0; args[i] != NULL; i++) {
        if (strcmp(args[i], ">") == 0) {
            if (redirect_index != -1) { has_error = 1; break; }
            redirect_index = i;
            if (args[i + 1] == NULL || args[i + 2] != NULL) { has_error = 1; break; }
            outfile = args[i + 1];
            args[i] = NULL; 
            break;
        }
    }

    if (has_error) {
        error_message();
        return;
    }

    char cmd_path[256];
    for (int i = 0; i < path_count; i++) {
        snprintf(cmd_path, sizeof(cmd_path), "%s/%s", paths[i], args[0]);
        if (access(cmd_path, X_OK) == 0) {
            if (outfile != NULL) {
                int fd = open(outfile, O_WRONLY | O_CREAT | O_TRUNC, 0666);
                if (fd < 0) { error_message(); exit(1); }
                dup2(fd, STDOUT_FILENO);
                close(fd);
            }
            execv(cmd_path, args);
            error_message();
            exit(1);
        }
    }
    error_message();
}

void process_line(char *line) {
    char *line_copy = strdup(line);
    char **commands = parse_line(line_copy, "&");

    for (int i = 0; commands[i] != NULL; i++) {
        char *cmd_token = commands[i];
        int gt_count = 0;
        for (char *p = cmd_token; *p; p++) if (*p == '>') gt_count++;
        
        if (gt_count > 1) { error_message(); continue; }
        
        char *temp_cmd = malloc(strlen(cmd_token) + 3); 
        int j = 0;
        for (int k = 0; cmd_token[k] != '\0'; k++) {
            if (cmd_token[k] == '>') {
                temp_cmd[j++] = ' '; temp_cmd[j++] = '>'; temp_cmd[j++] = ' '; 
            } else {
                temp_cmd[j++] = cmd_token[k];
            }
        }
        temp_cmd[j] = '\0';
        
        char **args = parse_line(temp_cmd, " \t\r\n");
        if (args[0] == NULL) {
            free(args); free(temp_cmd); continue;
        }

        if (strcmp(args[0], "cd") == 0 || strcmp(args[0], "exit") == 0 || strcmp(args[0], "path") == 0) {
            execute_command(args);
        } else {
            pid_t pid = fork();
            if (pid == 0) {
                execute_command(args);
                exit(0);
            }
        }
        free(args);
        free(temp_cmd);
    }
    while (wait(NULL) > 0);
    free(commands);
    free(line_copy);
}

int main(int argc, char *argv[]) {
    paths = malloc(sizeof(char *));
    paths[0] = strdup("/bin");
    path_count = 1;

    FILE *input = stdin;
    if (argc == 2) {
        input = fopen(argv[1], "r");
        if (input == NULL) { error_message(); exit(1); }
    } else if (argc > 2) {
        error_message(); exit(1);
    }

    char line[MAX_LINE];
    while (1) {
        if (input == stdin) printf("wish> ");
        if (fgets(line, MAX_LINE, input) == NULL) break;
        process_line(line);
    }
    return 0;
}