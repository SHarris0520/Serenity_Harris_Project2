#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <semaphore.h>
#include <time.h>
#include <signal.h>

#define SEM_NAME "/bank_account_mutex"

int *BankAccount;
sem_t *mutex;

void cleanup(int sig) {
    sem_close(mutex);
    sem_unlink(SEM_NAME);
    munmap(BankAccount, sizeof(int));
    exit(0);
}

void DearOldDad() {
    int localBalance = 0;
    srand(time(NULL) ^ getpid());

    while (1) {
        sleep(rand() % 6); // Sleep 0 - 5 seconds
        printf("Dear Old Dad: Attempting to Check Balance\n");
        fflush(stdout);

        int r = rand();
        if (r % 2 == 0) {
            if (localBalance < 100) {
                // Deposit Money
                sem_wait(mutex);
                localBalance = *BankAccount;
                int amount = rand() % 101; // 0 - 100
                if (amount % 2 == 0) {
                    localBalance += amount;
                    printf("Dear old Dad: Deposits $%d / Balance = $%d\n", amount, localBalance);
                    *BankAccount = localBalance;
                } else {
                    printf("Dear old Dad: Doesn't have any money to give\n");
                }
                fflush(stdout);
                sem_post(mutex);
            } else {
                printf("Dear old Dad: Thinks Student has enough Cash ($%d)\n", localBalance);
                fflush(stdout);
            }
        } else {
            sem_wait(mutex);
            localBalance = *BankAccount;
            sem_post(mutex);
            printf("Dear Old Dad: Last Checking Balance = $%d\n", localBalance);
            fflush(stdout);
        }
    }
}

void LovableMom() {
    int localBalance = 0;
    srand(time(NULL) ^ getpid());

    while (1) {
        sleep(rand() % 11); // Sleep 0 - 10 seconds
        printf("Loveable Mom: Attempting to Check Balance\n");
        fflush(stdout);

        sem_wait(mutex);
        localBalance = *BankAccount;
        if (localBalance <= 100) {
            int amount = rand() % 126; // 0 - 125
            localBalance += amount;
            printf("Lovable Mom: Deposits $%d / Balance = $%d\n", amount, localBalance);
            *BankAccount = localBalance;
            fflush(stdout);
        }
        sem_post(mutex);
    }
}

void PoorStudent(int id) {
    int localBalance = 0;
    srand(time(NULL) ^ (getpid() + id));

    while (1) {
        sleep(rand() % 6); // Sleep 0 - 5 seconds
        printf("Poor Student: Attempting to Check Balance\n");
        fflush(stdout);

        int r = rand();
        if (r % 2 == 0) {
            // Withdraw Money
            sem_wait(mutex);
            localBalance = *BankAccount;
            int need = rand() % 51; // 0 - 50
            printf("Poor Student needs $%d\n", need);

            if (need <= localBalance) {
                localBalance -= need;
                printf("Poor Student: Withdraws $%d / Balance = $%d\n", need, localBalance);
            } else {
                printf("Poor Student: Not Enough Cash ($%d)\n", localBalance);
            }
            *BankAccount = localBalance;
            fflush(stdout);
            sem_post(mutex);
        } else {
            sem_wait(mutex);
            localBalance = *BankAccount;
            sem_post(mutex);
            printf("Poor Student: Last Checking Balance = $%d\n", localBalance);
            fflush(stdout);
        }
    }
}

int main(int argc, char **argv) {
    int num_parents = 1;  // 1 = Dad only, 2 = Dad + Mom
    int num_students = 1; // Default = 1 Poor Student

    if (argc == 3) {
        num_parents = atoi(argv[1]);
        num_students = atoi(argv[2]);
    }

    signal(SIGINT, cleanup);
    signal(SIGTERM, cleanup);

    // Create shared memory for BankAccount (initialized to 0)
    BankAccount = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (BankAccount == MAP_FAILED) {
        perror("mmap failed");
        exit(1);
    }
    *BankAccount = 0;

    // Unlink any leftover semaphore from prior runs, then create fresh mutex
    sem_unlink(SEM_NAME);
    mutex = sem_open(SEM_NAME, O_CREAT, 0644, 1);
    if (mutex == SEM_FAILED) {
        perror("sem_open failed");
        exit(1);
    }

    // Fork Lovable Mom if num_parents == 2
    if (num_parents >= 2) {
        pid_t mom_pid = fork();
        if (mom_pid == 0) {
            LovableMom();
            exit(0);
        }
    }

    // Fork N Poor Student child processes
    for (int i = 0; i < num_students; i++) {
        pid_t student_pid = fork();
        if (student_pid == 0) {
            PoorStudent(i + 1);
            exit(0);
        }
    }

    // Original parent process acts as Dear Old Dad
    DearOldDad();

    return 0;
}