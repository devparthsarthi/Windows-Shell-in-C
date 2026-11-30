
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define LSH_TOK_DELIM " \t\r\n\a"

int lsh_cd(char **args);
int lsh_help(char **args);
int lsh_exit(char **args);
int lsh_launch(const char *line);
int lsh_execute(char **args, const char *line);
char *lsh_read_line(void);
char **lsh_split_line(char *line);
void lsh_loop(void);
void lsh_error(DWORD error);
char *lsh_get_comspec(void);
char *lsh_get_directory(void);

char *builtin_str[] = {
    "cd",
    "help",
    "exit"
};

int (*builtin_func[])(char **) = {
    &lsh_cd,
    &lsh_help,
    &lsh_exit
};

int lsh_num_builtins(void)
{
    return sizeof(builtin_str) / sizeof(builtin_str[0]);
}

void lsh_error(DWORD error)
{
    LPSTR message = NULL;

    FormatMessageA(
        FORMAT_MESSAGE_ALLOCATE_BUFFER |
        FORMAT_MESSAGE_FROM_SYSTEM |
        FORMAT_MESSAGE_IGNORE_INSERTS,
        NULL,
        error,
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        (LPSTR)&message,
        0,
        NULL
    );

    if (message != NULL) {
        fprintf(stderr, "lsh: %s", message);
        LocalFree(message);
    }
    else {
        fprintf(stderr, "lsh: Windows error %lu\n", error);
    }
}

char *lsh_get_directory(void)
{
    DWORD size = GetCurrentDirectoryA(0, NULL);

    if (size == 0) {
        return NULL;
    }

    char *directory = malloc(size);

    if (directory == NULL) {
        return NULL;
    }

    if (GetCurrentDirectoryA(size, directory) == 0) {
        free(directory);
        return NULL;
    }

    return directory;
}

char *lsh_get_comspec(void)
{
    DWORD size = GetEnvironmentVariableA("COMSPEC", NULL, 0);

    if (size == 0) {
        char *fallback = malloc(32);

        if (fallback != NULL) {
            strcpy(fallback, "C:\\Windows\\System32\\cmd.exe");
        }

        return fallback;
    }

    char *comspec = malloc(size);

    if (comspec == NULL) {
        return NULL;
    }

    if (GetEnvironmentVariableA("COMSPEC", comspec, size) == 0) {
        free(comspec);
        return NULL;
    }

    return comspec;
}

int lsh_cd(char **args)
{
    if (args[1] == NULL) {
        char *directory = lsh_get_directory();

        if (directory == NULL) {
            lsh_error(GetLastError());
            return 1;
        }

        printf("%s\n", directory);
        free(directory);
        return 1;
    }

    if (!SetCurrentDirectoryA(args[1])) {
        lsh_error(GetLastError());
    }

    return 1;
}

int lsh_help(char **args)
{
    printf("\nWindows Shell\n\n");

    printf("Built-in commands:\n");
    printf("  cd [directory]   Change directory\n");
    printf("  help             Display help\n");
    printf("  exit             Exit shell\n\n");

    printf("Supported Windows commands:\n");
    printf("  dir, cls, echo, copy, move, del, type\n\n");

    printf("Shell features:\n");
    printf("  |                Pipes\n");
    printf("  >                Output redirection\n");
    printf("  >>               Append output\n");
    printf("  <                Input redirection\n");
    printf("  &                Command chaining\n");
    printf("  start            Launch programs separately\n\n");

    printf("External executables are supported.\n");

    return 1;
}

int lsh_exit(char **args)
{
    return 0;
}

int lsh_launch(const char *line)
{
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;

    char *comspec = lsh_get_comspec();

    if (comspec == NULL) {
        fprintf(stderr, "lsh: unable to locate command interpreter\n");
        return 1;
    }

    size_t command_size =
        strlen(comspec) + strlen(line) + 32;

    char *command = malloc(command_size);

    if (command == NULL) {
        free(comspec);
        fprintf(stderr, "lsh: allocation error\n");
        return 1;
    }

    int written = snprintf(
        command,
        command_size,
        "\"%s\" /D /S /C \"%s\"",
        comspec,
        line
    );

    if (written < 0 || (size_t)written >= command_size) {
        fprintf(stderr, "lsh: command is too long\n");
        free(command);
        free(comspec);
        return 1;
    }

    ZeroMemory(&si, sizeof(si));
    ZeroMemory(&pi, sizeof(pi));

    si.cb = sizeof(si);

    BOOL created = CreateProcessA(
        comspec,
        command,
        NULL,
        NULL,
        TRUE,
        0,
        NULL,
        NULL,
        &si,
        &pi
    );

    if (!created) {
        DWORD error = GetLastError();
        lsh_error(error);

        free(command);
        free(comspec);

        return 1;
    }

    DWORD wait_result = WaitForSingleObject(
        pi.hProcess,
        INFINITE
    );

    if (wait_result == WAIT_OBJECT_0) {
        DWORD exit_code;

        if (GetExitCodeProcess(pi.hProcess, &exit_code)) {
            if (exit_code != 0) {
                printf("Process exited with code: %lu\n", exit_code);
            }
        }
        else {
            lsh_error(GetLastError());
        }
    }
    else {
        lsh_error(GetLastError());
    }

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);

    free(command);
    free(comspec);

    return 1;
}

int lsh_execute(char **args, const char *line)
{
    if (args[0] == NULL) {
        return 1;
    }

    for (int i = 0; i < lsh_num_builtins(); i++) {
        if (_stricmp(args[0], builtin_str[i]) == 0) {
            return builtin_func[i](args);
        }
    }

    return lsh_launch(line);
}

char *lsh_read_line(void)
{
    size_t bufsize = 128;
    size_t position = 0;

    char *buffer = malloc(bufsize);

    if (buffer == NULL) {
        fprintf(stderr, "lsh: allocation error\n");
        exit(EXIT_FAILURE);
    }

    int c;

    while (1) {
        c = getchar();

        if (c == EOF) {
            if (position == 0) {
                free(buffer);
                return NULL;
            }

            break;
        }

        if (c == '\n') {
            break;
        }

        if (position + 1 >= bufsize) {
            if (bufsize > (size_t)-1 / 2) {
                free(buffer);
                fprintf(stderr, "lsh: input too long\n");
                exit(EXIT_FAILURE);
            }

            size_t new_size = bufsize * 2;

            char *temp = realloc(buffer, new_size);

            if (temp == NULL) {
                free(buffer);
                fprintf(stderr, "lsh: allocation error\n");
                exit(EXIT_FAILURE);
            }

            buffer = temp;
            bufsize = new_size;
        }

        buffer[position++] = (char)c;
    }

    buffer[position] = '\0';

    return buffer;
}

char **lsh_split_line(char *line)
{
    size_t length = strlen(line);
    size_t bufsize = length + 2;
    size_t position = 0;

    char **tokens = malloc(bufsize * sizeof(char *));

    if (tokens == NULL) {
        fprintf(stderr, "lsh: allocation error\n");
        exit(EXIT_FAILURE);
    }

    char *read = line;
    char *write = line;

    while (*read) {
        while (*read && strchr(LSH_TOK_DELIM, *read)) {
            read++;
        }

        if (!*read) {
            break;
        }

        tokens[position++] = write;

        int in_quotes = 0;

        while (*read) {
            if (*read == '"') {
                in_quotes = !in_quotes;
                read++;
            }
            else if (!in_quotes &&
                     strchr(LSH_TOK_DELIM, *read)) {
                break;
            }
            else {
                *write++ = *read++;
            }
        }

        if (in_quotes) {
            fprintf(stderr, "lsh: unmatched quotation mark\n");
            free(tokens);
            return NULL;
        }

        while (*read && strchr(LSH_TOK_DELIM, *read)) {
            read++;
        }

        *write++ = '\0';
    }

    tokens[position] = NULL;

    return tokens;
}

void lsh_loop(void)
{
    while (1) {
        char *directory = lsh_get_directory();

        if (directory != NULL) {
            printf("%s> ", directory);
            free(directory);
        }
        else {
            printf("> ");
        }

        fflush(stdout);

        char *line = lsh_read_line();

        if (line == NULL) {
            printf("\n");
            break;
        }

        char *original_line = _strdup(line);

        if (original_line == NULL) {
            free(line);
            fprintf(stderr, "lsh: allocation error\n");
            break;
        }

        char **args = lsh_split_line(line);

        if (args == NULL) {
            free(original_line);
            free(line);
            continue;
        }

        int status = lsh_execute(args, original_line);

        free(args);
        free(original_line);
        free(line);

        if (!status) {
            break;
        }
    }
}

int main(void)
{
    SetConsoleOutputCP(CP_UTF8);

    lsh_loop();

    return EXIT_SUCCESS;
}