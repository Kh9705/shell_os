#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#include <sys/wait.h>
#include <fcntl.h>

#define MAX_ARGS 64
#define DELIM " \t\r\n"


char *read_line(void){

    char *line= NULL;
    size_t buffer_size=0;

    getline(&line,&buffer_size,stdin);

    return line;

}
char **parse_line(char *line)
{
    int buf_size= MAX_ARGS;
    int position=0;
    char **tokens= malloc(buf_size* sizeof(char *));
    char *token;

    token= strtok(line,DELIM);

    while(token!=NULL)
    {
        tokens[position]= token;
        position++;
        token= strtok(NULL,DELIM);
    }

    tokens[position]=NULL;

    return tokens;

}

int has_pipe(char *line)
{
    return strchr(line,'|')!=NULL;
}


void launch_pipe(char *line) {
    char *cmd1_str = strtok(line, "|");
    char *cmd2_str = strtok(NULL, "|");

    char **cmd1 = parse_line(cmd1_str);
    char **cmd2 = parse_line(cmd2_str);

    printf("Command 1 first token: %s\n", cmd1[0]);
    printf("Command 2 first token: %s\n", cmd2[0]);

    int pipefd[2];
    pipe(pipefd);

    pid_t pid1 = fork();

    if (pid1 == 0) {
        // ---- CHILD 1 yaha (ls banega) ----
        dup2(pipefd[1], STDOUT_FILENO);

        close(pipefd[0]);
        close(pipefd[1]);

        execvp(cmd1[0], cmd1);
        perror("shell");
        exit(1);
    }

    pid_t pid2 = fork();

    if (pid2 == 0) {
        // ---- CHILD 2 yaha (wc banega) ----
        dup2(pipefd[0], STDIN_FILENO);

        close(pipefd[0]);
        close(pipefd[1]);

        execvp(cmd2[0], cmd2);
        perror("shell");
        exit(1);
    }

    close(pipefd[0]);
    close(pipefd[1]);

    waitpid(pid1, NULL, 0);
    waitpid(pid2, NULL, 0);
}



int launch_process(char **args)
{
    pid_t pid;
    int status;


    pid= fork();
    if (pid == 0) {
    
    for (int i = 0; args[i] != NULL; i++) {
    if (strcmp(args[i], ">") == 0) {
        int fd = open(args[i+1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
        dup2(fd, STDOUT_FILENO);
        close(fd);

        args[i] = NULL;
        break;
    }

    if (strcmp(args[i], "<") == 0) {
        int fd = open(args[i+1], O_RDONLY);
        dup2(fd, STDIN_FILENO);
        close(fd);

        args[i] = NULL;
        break;
    }
}

    execvp(args[0], args);
    perror("shell");
    exit(1);
}
    else if(pid<0)
    {
        perror("Shell");
    }

    else
    {
        waitpid(pid,&status,0);
    }
    return 1;

}
int handle_builtin(char **args) {
    if (args[0] == NULL) {
        return 1; // khali line, kuch mat karo
    }

    if (strcmp(args[0], "exit") == 0) {
        exit(0);
    }

    if (strcmp(args[0], "cd") == 0) {
        if (args[1] == NULL) {
            fprintf(stderr, "shell: cd needs an argument\n");
        } else {
            if (chdir(args[1]) != 0) {
                perror("shell");
            }
        }
        return 1;
    }

    return -1; // -1 matlab ye built-in nahi hai, normal command hai
}
int main(void) {
    char *line;
    char **args;

    while (1) {
        printf("myshell> ");
        fflush(stdout);



        line = read_line();

        if (has_pipe(line)) {
            launch_pipe(line);
            continue; // is baar loop ka baaki part skip karo
        }
        args = parse_line(line);

        int result = handle_builtin(args);
        if (result == -1) {
            launch_process(args);
        }

        free(line);
        free(args);
    }

    return 0;
}