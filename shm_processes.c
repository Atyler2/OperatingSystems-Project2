#include  <stdio.h>
#include  <stdlib.h>
#include  <sys/types.h>
#include  <sys/ipc.h>
#include  <sys/shm.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <semaphore.h>
#include <time.h>

typedef struct {
  int BankAccount;
  sem_t mutex;
}Shared;

static int ShmID;
static Shared *S;
static pid_t *kids;
static int nkids = 0;

void Dad(void);
void Mom(void);
void Student(void);

void cleanup(int sig){
  for (int i=0; i < nkids; i++)
    kill(kids[i], SIGTERM);
  while (wait(NULL) > 0);
  sem_destroy(&S -> mutex);
  shmdt((void *) S);
  shmctl(ShmID, IPC_RMID, NULL);
  _exit(0);
}

static void spawn(void (*role)(void)){
  pid_t pid = fork();
  if (pid < 0){
    perror("fork");
    cleanup(0);
  }
  if (pid == 0){
    signal(SIGINT, SIG_DFL);
    signal(SIGTERM, SIG_DFL);
    role();
  }
  kids[nkids++] = pid;
}

int  main(int  argc, char *argv[])
{
     int parents = 1, students = 1;
     if (argc == 3) {
        parents = atoi(argv[1]);
        students = atoi(argv[2]);
     }else if (argc != 1){
      printf("Use: %s [#parents(1|2) #students]\n", argv[0]);
      exit(1);
     }
     if ((parents != 1 && parents !=2) || students < 1){
      printf("parents must be 1 or 2, students >= 1\n");
      exit(1);
     }
     ShmID = shmget(IPC_PRIVATE, sizeof(Shared), IPC_CREAT | 0666);
     if (ShmID < 0) {printf ("*** shmget error ***\n"); exit(1);}

     S = (Shared *) shmat(ShmID, NULL, 0);
     if (S == (Shared *) -1) { printf("*** shmat error***\n"); exit(1);}

     S->BankAccount = 0;
     sem_init(&S->mutex, 1, 1);


     kids = malloc((parents + students) * sizeof(pid_t));
     signal(SIGINT, cleanup);
     signal(SIGTERM, cleanup);

     spawn(Dad);
     if (parents == 2)
      spawn(Mom);
    for (int i = 0; i < students; i++)
      spawn(Student);

    while (1) pause();
    }

void Dad(void){
  int localBalance = 0;
  srand(time(NULL) ^ getpid());
  while(1) {
    sleep(rand() % 6);
    printf("Dear Old Dad: Attempting to Check Balance\n");
    if (rand() % 2 == 0) {
      if (localBalance < 100){
        sem_wait(&S->mutex);
        localBalance = S->BankAccount;
        int amount = rand() % 101;
        if (rand() % 2 == 0) {
          localBalance += amount;
          printf("Dear old Dad: Deposits $%d / Balance = $%d\n", amount, localBalance);
          S->BankAccount = localBalance;
        }
        else {
          printf("Dear old Dad: Doesn't have any money to give\n");

        }
        sem_post(&S->mutex);
      }
      else{
        prinf("Dear old Dad: Thinks Student has enough Cash ($%d)\n", localBalance);

      }
    }
        else{
          printf("Dear Old Dad: Last Checking Balance = $%d\n", localBalance);
        }
        }
      }
  

void Mom(void){
  int localBalance = 0;
  srand(time(NULL) ^ getpid());
  while (1){
    sleep(rand() % 11);
    printf("Loveable Mom: Attempting to Check Balance\n");
    if (localBalance <= 100){
      sem_wait(&S -> mutex);
      localBalance = S->BankAccount;
      int amount = rand() % 126;
      localBalance += amount;
     printf("Lovable Mom: Deposits $%d / Balance = $%d\n", amount, localBalance);
      S->BankAccount = localBalance;
      sem_post(&S->mutex);
    }
  }
}
void Student(void){
  int localBalance = 0;
  srand(time(NULL) ^ getpid());
  while(1) {
    sleep(rand() % 6);
    printf("Poor Student: Attempting to Check Balance\n");
    if (rand() % 2 == 0) {
      sem_wait(&S->mutex);
      localBalance = S->BankAccount;
      int need = rand() % 50 + 1;
      printf("Poor Student needs $%d\n", need);
      if (need <= localBalance){
        localBalance -= need;
        printf("Poor Student: Withdraws $%d / Balance = $%d\n", need, localBalance);
        S->BankAccount = localBalance;
      }
      else{
        printf("Poor Student: Not Enough Cash ($%d)\n", localBalance);
      }
      sem_post(&S->mutex);
    }
    else{
      printf("Poor Student: Last Checking Balance = $%d\n", localBalance);
    }
  }
}