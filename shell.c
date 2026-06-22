#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <signal.h>
#include <string.h>
#include <sys/wait.h>
#include <fcntl.h>
#define START_SIZE 20

void *creDy(size_t size);
void *reDy(void *Dy, size_t size);
char *reciveTheCommand(size_t size);
void commandTokenaizing(char *command, int commandlength);
void executeCommand(char **tokens, char *file, int tokenCounts, int pipeIn, int pipeOut);
void terminateMatrix(char **matrix, int count, char mode);
int redFileOpen(char *fileName);
void pipeCreator(char **matrix, char *file, int tokenCount, int pipeMode);
void crePipe(int *fds);

int main(void)
{
    char *command = reciveTheCommand(START_SIZE);
    commandTokenaizing(command, strlen(command));
    free(command);
}

void *creDy(size_t size)
{
    void *arr = malloc(size);
    if (arr == NULL)
    {
        perror("malloc");
        exit(1);
    }
    return arr;
}

void *reDy(void *Dy, size_t size)
{
    void *newDy = realloc(Dy, size);
    if (newDy == NULL)
    {
        perror("realloc");
        free(Dy);
        exit(1);
    }
    return newDy;
}

char *reciveTheCommand(size_t startSize)
{
    int readedValues = 0;
    char charcter;
    char *buf = (char *)creDy(startSize);

    while ((charcter = getchar()) != EOF && charcter != '\n')
    {
        if ((readedValues + 1) >= startSize - 1)
        {
            startSize *= 2;
            buf = reDy(buf, startSize);
        }
        buf[readedValues++] = charcter;
    }

    buf[readedValues] = '\0';
    return buf;
}

void commandTokenaizing(char *command, int commandLength)
{

    int tokenCount = 0;
    char **matrix = creDy(sizeof(char *));
    char *file = NULL;
    char pipeMode = 0;

    for (int i = 0; i < commandLength;)
    {
        if (command[i] == ' ')
        {
            i++;
            continue;
        }

        if (command[i] == '>')
        {
            i++;
            while (command[i] == ' ')
            {
                i++;
            }

            int wordSize = 4;
            file = creDy(wordSize);
            int j = 0;

            file[j++] = (char)tokenCount;
            while (command[i] != ' ' && command[i] != '\0' && command[i] != '\n')
            {
                if (j + 1 >= wordSize)
                {
                    wordSize *= 2;
                    file = reDy(file, wordSize);
                }
                file[j++] = command[i++];
            }
            file[j] = '\0';
            break;
        }

        if (command[i] == '|')
        {
            pipeMode++;
        }

        int wordSize = 4;
        char *word = creDy(wordSize);
        int j = 0;

        while (command[i] != ' ' && command[i] != '\0' && command[i] != '\n' && command[i] != '>')
        {
            if (j + 1 >= wordSize)
            {
                wordSize *= 2;
                word = reDy(word, wordSize);
            }
            word[j++] = command[i++];
        }

        word[j] = '\0';
        matrix = reDy(matrix, sizeof(char *) * (tokenCount + 1));
        matrix[tokenCount++] = word;
    }

    if (pipeMode < 1)
    {
        matrix = reDy(matrix, sizeof(char *) * (tokenCount + 1));
        matrix[tokenCount] = NULL;
        executeCommand(matrix, file, tokenCount, -1, -1);
    }
    else
    {
        pipeCreator(matrix, file, tokenCount, pipeMode);
    }

    if (file)
    {
        free(file);
    }
}

void terminateMatrix(char **matrix, int count, char mode)
{
    for (int i = 0; i < count; ++i)
    {
        if (matrix[i])
        {
            free(matrix[i]);
        }
    }
    if (mode == 1)
    {
        if (matrix)
        {
            free(matrix);
        }
    }
}

void executeCommand(char **tokens, char *file, int tokenCounts, int pipeIn, int pipeOut)
{
    pid_t pid;
    if (pipeIn == -1 && pipeOut > -1)
    {
        pid = fork();
        if (pid < 0)
        {
            perror("fork");
            close(pipeOut);
            terminateMatrix(tokens, tokenCounts, 1);
            exit(1);
        }
        else if (pid == 0)
        {
            dup2(pipeOut, STDOUT_FILENO);
            close(pipeOut);
            execvp(tokens[0], tokens);
            perror("execvp");
            terminateMatrix(tokens, tokenCounts, 1);
            exit(1);
        }
        else
        {
            close(pipeOut);
            int signal;
            wait(NULL);
            if (tokens)
            {
                terminateMatrix(tokens, tokenCounts, 1);
            }
        }
    }
    else if (pipeIn > -1 && pipeOut > -1)
    {
        pid = fork();
        if (pid < 0)
        {
            close(pipeOut);
            close(pipeIn);
            perror("fork");
            terminateMatrix(tokens, tokenCounts, 1);
            exit(1);
        }
        else if (pid == 0)
        {
            dup2(pipeIn, STDIN_FILENO);
            dup2(pipeOut, STDOUT_FILENO);
            close(pipeIn);
            close(pipeOut);
            execvp(tokens[0], tokens);
            perror("execvp");
            terminateMatrix(tokens, tokenCounts, 1);
            exit(1);
        }
        else
        {
            close(pipeIn);
            close(pipeOut);
            wait(NULL);
            terminateMatrix(tokens, tokenCounts, 1);
        }
    }
    else if (pipeIn > -1 && pipeOut == -1)
    {
        if (file == NULL)
        {
            pid = fork();
            if (pid < 0)
            {
                perror("fork");
                terminateMatrix(tokens, tokenCounts, 1);
                exit(1);
            }
            else if (pid == 0)
            {
                dup2(pipeIn, STDIN_FILENO);
                close(pipeIn);
                execvp(tokens[0], tokens);
                perror("execvp");
                terminateMatrix(tokens, tokenCounts, 1);
                exit(1);
            }
            else
            {
                close(pipeIn);
                wait(NULL);
                terminateMatrix(tokens, tokenCounts, 1);
            }
        }
        else
        {
            int fd = redFileOpen((file + 1));
            pid = fork();
            if (pid < 0)
            {
                perror("fork");
                close(pipeIn);
                close(fd);
                terminateMatrix(tokens, tokenCounts, 1);
                exit(1);
            }
            else if (pid == 0)
            {
                dup2(pipeIn, STDIN_FILENO);
                dup2(fd, STDOUT_FILENO);
                close(pipeIn);
                close(fd);
                execvp(tokens[0], tokens);
                perror("execvp");
                if (tokens)
                {
                    terminateMatrix(tokens, tokenCounts, 1);
                }
                exit(1);
            }
            else
            {
                close(fd);
                wait(NULL);
                terminateMatrix(tokens, tokenCounts, 1);
            }
        }
    }
    else
    {

        if (file == NULL)
        {
            pid = fork();
            if (pid < 0)
            {
                perror("fork");
                terminateMatrix(tokens, tokenCounts, 1);
                exit(1);
            }
            else if (pid == 0)
            {
                execvp(tokens[0], tokens);
                perror("execvp");
                terminateMatrix(tokens, tokenCounts, 1);
                exit(1);
            }
            else
            {
                wait(NULL);
                terminateMatrix(tokens, tokenCounts, 1);
            }
        }
        else
        {
            int fd = redFileOpen((file + 1));
            pid = fork();
            if (pid < 0)
            {
                perror("fork");
                close(fd);
                terminateMatrix(tokens, tokenCounts, 1);
                exit(1);
            }
            else if (pid == 0)
            {
                dup2(fd, STDOUT_FILENO);
                close(fd);
                execvp(tokens[0], tokens);
                perror("execvp");
                terminateMatrix(tokens, tokenCounts, 1);
                exit(1);
            }
            else
            {
                close(fd);
                wait(NULL);
                terminateMatrix(tokens, tokenCounts, 1);
            }
        }
    }
}

int redFileOpen(char *fileName)
{
    int fd = open(fileName, O_CREAT | O_WRONLY | O_TRUNC, 0664);
    if (fd == -1)
    {
        perror("open");
        exit(1);
    }
    return fd;
}

void pipeCreator(char **matrix, char *file, int tokenCount, int pipeCount)
{
    int **pipes = creDy(sizeof(int *) * pipeCount);
    char **command = creDy(sizeof(char *) * (tokenCount - pipeCount + 1));
    char j = 0;
    char newTokenCount = 0;

    for (int i = 0; i < pipeCount; i++)
    {
        pipes[i] = creDy(sizeof(int) * 2);
        crePipe(pipes[i]);
    }

    for (int i = 0; i < tokenCount; i++)
    {
        if (matrix[i][0] != '|')
        {
            command[newTokenCount] = creDy(strlen(matrix[i]) + 1);
            strcpy(command[newTokenCount], matrix[i]);
            newTokenCount++;
        }
        if (matrix[i][0] == '|')
        {

            if (j == 0)
            {

                command[newTokenCount] = NULL;
                executeCommand(command, NULL, newTokenCount, -1, pipes[j][1]);
                newTokenCount = 0;
                j++;
                continue;
            }
            command[newTokenCount] = NULL;
            executeCommand(command, NULL, newTokenCount, pipes[j - 1][0], pipes[j][1]);
            newTokenCount = 0;
            j++;
        }
        if (j == pipeCount && i + 1 == tokenCount)
        {
            if (file == NULL)
            {
                command[newTokenCount] = NULL;
                executeCommand(command, NULL, newTokenCount, pipes[j - 1][0], -1);
                newTokenCount = 0;
            }
            else
            {
                command[newTokenCount] = NULL;
                executeCommand(command, file, newTokenCount, pipes[j - 1][0], -1);
                newTokenCount = 0;
            }
        }
    }
}

void crePipe(int *fds)
{

    if (pipe(fds) == -1)
    {

        perror("pipe");
        exit(1);
    }
}
