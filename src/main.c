#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include <dirent.h>
#include "tokeinzer.h"

typedef struct rsh_command {
    char **args;
} RshCommand;

int rsh_cd(char **args);

int rsh_help(char **args);

int rsh_echo(char **args);

int rsh_type(char **args);

int rsh_pwd(char **args);

int rsh_exit(char **args);

int rsh_spaghetti(char **args);

char *builtin_str[] = {
    "cd",
    "help",
    "echo",
    "type",
    "pwd",
    "exit",
    "spaghetti"
};

int (*builtin_func[])(char **) = {
    &rsh_cd,
    &rsh_help,
    &rsh_echo,
    &rsh_type,
    &rsh_pwd,
    &rsh_exit,
    &rsh_spaghetti,
};

static int len_rsh_builtins() {
    return sizeof(builtin_str) / sizeof(char *);
}

int rsh_cd(char **args) {
    if (args[1] == NULL) {
        fprintf(stderr, "rsh: expected argument: cd ");
    } else {
        char *target_dir = args[1];
        if (strcmp(args[1], "~") == 0) {
            target_dir = getenv("HOME");
        }

        if (chdir(target_dir) != 0) {
            printf("cd: %s: No such file or directory\n", args[1]);
        }
    }
    return 1;
}

int rsh_help(char **args) {
    printf("Usage: rsh [options]\n");
    printf("Options:\n");
    for (int i = 0; i < len_rsh_builtins(); i++) {
        printf("   %s\n", builtin_str[i]);
    }

    printf("Use man for executing other programs\n");

    return 1;
}

int rsh_echo(char **args) {
    for (int i = 1; args[i] != NULL; i++) {
        printf("%s ", args[i]);
    }
    printf("\n");

    return 1;
}

static bool is_executable_in_directory(char *folder, const char *executable_name) {
    DIR *dir = opendir(folder);
    struct dirent *entry;
    char full_path[PATH_MAX];
    int n;
    if (dir == NULL) {
        return false;
    }

    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }


        n = snprintf(full_path, sizeof full_path, "%s/%s", folder, entry->d_name);
        if (n < 0) {
            fprintf(stderr, "rsh: path too long %s\n", full_path);
            continue;
        }
        if (strcmp(entry->d_name, executable_name) == 0 && entry->d_type == DT_REG && access(full_path, X_OK) == 0) {
            return true;
        }
    }

    return false;
}

static char *find_folder_of_executable(const char *executable_name) {
    const char *path = getenv("PATH");

    if (path == NULL) {
        perror("getenv error: PATH is not set");
        return NULL;
    }

    char *pathCopy = malloc((strlen(path) + 1) * sizeof(char));
    strcpy(pathCopy, path);
    char *folder = strtok(pathCopy, ":");
    do {
        if (is_executable_in_directory(folder, executable_name)) {
            char *ret = malloc((strlen(folder) + 1) * sizeof(char));
            strcpy(ret, folder);
            return ret;
        }
        folder = strtok(NULL, ":");
    } while (folder != NULL);

    free(pathCopy);

    return NULL;
}

int rsh_type(char **args) {
    for (int i = 0; i < len_rsh_builtins(); i++) {
        if (strcmp(args[1], builtin_str[i]) == 0) {
            printf("%s is a shell builtin\n", args[1]);
            return 1;
        }
    }
    char *executable_directory = find_folder_of_executable(args[1]);


    if (executable_directory) {
        printf("%s is %s/%s\n", args[1], executable_directory, args[1]);
        free(executable_directory);
        return 1;
    }

    printf("%s: not found\n", args[1]);
    return 1;
}

int rsh_pwd(char **args) {
    char cwd[PATH_MAX];

    getcwd(cwd, sizeof(cwd));

    printf("%s\n", cwd);
    return 1;
}

int rsh_spaghetti(char **args) {
    printf("Spaghetti:\n");
    return 1;
}

int rsh_exit(char **args) {
    return 0;
}

static char *rsh_read_line() {
    char *line = NULL;
    size_t size = 0;

    if (getline(&line, &size, stdin) == -1) {
        if (feof(stdin)) {
            exit(EXIT_SUCCESS);
        }

        perror("getline error");
        exit(EXIT_FAILURE);
    }

    return line;
}

#define BUFSIZE 64
#define TOKEN_DELIM "\t\n\r\a "

static char **rsh_split_line(char *line) {
    int bufsize = BUFSIZE, position = 0;
    char **tokens = malloc(bufsize * sizeof(char *));
    if (!tokens) {
        perror("malloc error");
        exit(EXIT_FAILURE);
    }


    char *token = strtok(line, TOKEN_DELIM);
    while (token != NULL) {
        tokens[position] = token;
        position++;

        if (position >= bufsize) {
            bufsize += BUFSIZE;
            tokens = realloc(tokens, bufsize * sizeof(char *));
            if (!tokens) {
                perror("realloc error");
                exit(EXIT_FAILURE);
            }
        }

        token = strtok(NULL, TOKEN_DELIM);
    }

    tokens[position] = NULL;

    return tokens;
}

static int rsh_execute(char **args) {
    int status;

    const pid_t pid = fork();

    if (pid < 0) {
        perror("rsh: fork");
        return 1;
    }

    if (pid == 0) {
        if (execvp(args[0], args)) {
            exit(EXIT_FAILURE);
        }
    }

    do {
        if (waitpid(pid, &status, WUNTRACED) == -1) {
            break;
        }
    } while (!WIFEXITED(status) && !WIFSIGNALED(status));


    return status;
}


static int rs_evaluate_input(char **args) {
    if (args == NULL) {
        return 1;
    }

    if (args[0] == NULL) {
        return 1;
    }


    for (int i = 0; i < len_rsh_builtins(); i++) {
        if (strcmp(args[0], builtin_str[i]) == 0) {
            return (*builtin_func[i])(args);
        }
    }

    int status = rsh_execute(args);

    if (status) {
        printf("%s: command not found\n", args[0]);
    }
    return 1;
}


static void rsh_loop() {
    int status;

    do {
        printf("$ ");
        fflush(stdout);

        char *line = rsh_read_line();
        char **args = rsh_parse_input_state(line);
        status = rs_evaluate_input(args);
        free(line);
        if (args != NULL) {
            for (int i = 0; args[i] != NULL; i++) free(args[i]);
            free(args);
        }
    } while (status);
}


int main() {
    setbuf(stdout, NULL);
    rsh_loop();
}
