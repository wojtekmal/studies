#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "err.h"


int main(int argc, char* argv[])
{
    int n_children = 5;
    if (argc > 2)
        fatal("Expected zero or one arguments, got: %d.", argc - 1);
    if (argc == 2)
        n_children = atoi(argv[1]);

    printf("My pid is %d, my parent's pid is %d.\n", getpid(), getppid());

    if (n_children > 0) {
        printf("Still have to create %d children.\n", n_children);

        pid_t pid;
        ASSERT_SYS_OK(pid = fork());

        if (pid == 0) {
            char buffer[10]; // 10 cyfr na pewno starczy.
            int ret = snprintf(buffer, sizeof(buffer), "%d", n_children - 1);
            if (ret < 0 || ret > (int)sizeof(buffer)) fatal("snprintf failed.\n");

            ASSERT_SYS_OK(execl("./line", "./line", buffer, NULL));
        }

        sleep(0.1 * n_children);

        int stat_val;
        pid_t child_pid;

        ASSERT_SYS_OK(child_pid = wait(&stat_val));

        if (WIFEXITED(stat_val)) {
            printf("Child %d exited with code %d.\n", child_pid, WEXITSTATUS(stat_val));
        } else {
            printf("Child %d died because I didn't catch a signal with code: %d.\n", WTERMSIG(stat_val));
        }
    }

    printf("My pid is %d, exiting.\n", getpid());

    return 0;
}
