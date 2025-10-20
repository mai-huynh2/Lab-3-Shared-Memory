#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>

static void die(const char *msg) {
    perror(msg);
    exit(EXIT_FAILURE);
}

int main(void) {
    int shmid = shmget(IPC_PRIVATE, 2 * sizeof(int), 0600 | IPC_CREAT);
    if (shmid < 0) die("shmget");

    int *ShmPTR = (int *)shmat(shmid, NULL, 0);
    if (ShmPTR == (void *)-1) die("shmat");

    enum { BANK = 0, TURN = 1 };
    ShmPTR[BANK] = 0;
    ShmPTR[TURN] = 0;

    srand((unsigned)time(NULL) ^ getpid());

    pid_t pid = fork();
    if (pid < 0) die("fork");

    if (pid == 0) {
        srand((unsigned)time(NULL) ^ getpid());

        for (int i = 0; i < 25; i++) {
            sleep(rand() % 6);

            while (ShmPTR[TURN] != 1) { }

            int account = ShmPTR[BANK];
            int balance = rand() % 51;
            printf("Poor Student needs $%d\n", balance);

            if (balance <= account) {
                account -= balance;
                printf("Poor Student: Withdraws $%d / Balance = $%d\n", balance, account);
            } else {
                printf("Poor Student: Not Enough Cash ($%d)\n", account);
            }

            ShmPTR[BANK] = account;
            ShmPTR[TURN] = 0;
            fflush(stdout);
        }
        _exit(0);
    }

    for (int i = 0; i < 25; i++) {
        sleep(rand() % 6);

        while (ShmPTR[TURN] != 0) { }

        int account = ShmPTR[BANK];

        if (account <= 100) {
            int balance = rand() % 101;
            if (balance % 2 == 0) {
                account += balance;
                printf("Dear old Dad: Deposits $%d / Balance = $%d\n", balance, account);
            } else {
                printf("Dear old Dad: Doesn't have any money to give\n");
            }
        } else {
            printf("Dear old Dad: Thinks Student has enough Cash ($%d)\n", account);
        }

        ShmPTR[BANK] = account;
        ShmPTR[TURN] = 1;
        fflush(stdout);
    }

    wait(NULL);

    shmdt(ShmPTR);
    shmctl(shmid, IPC_RMID, NULL);

    return 0;
}
