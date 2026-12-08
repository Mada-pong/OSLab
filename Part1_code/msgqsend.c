#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>

#define PERMS 0644
#define INT_MAX 200
#define SEND_LIMIT 50
#define END_MESSAGE -1

struct my_msgintbuf {
   long mtype;
   int number; 
};

int main(void) {
   struct my_msgintbuf intbuf;
   int msqid;
   int len;
   key_t key;
   system("touch msgq.txt");

   if ((key = ftok("msgq.txt", 'B')) == -1) {
      perror("ftok");
      exit(1);
   }

   if ((msqid = msgget(key, PERMS | IPC_CREAT)) == -1) {
      perror("msgget");
      exit(1);
   }

   intbuf.mtype = 1;

   for (int i = 0; i < SEND_LIMIT; i++) {
      int min = 0;
      int max = INT_MAX;

      int x = rand() % (max - min + 1) + min;

      intbuf.number = x;
      
      if (msgsnd(msqid, &intbuf, sizeof(intbuf.number), 0) == -1) {
         perror("msgsnd");
         exit(1);
      }
   }

   intbuf.number = END_MESSAGE;
   if (msgsnd(msqid, &intbuf, sizeof(END_MESSAGE), 0) == -1) {
      perror("msgsnd");
      exit(1);
   }

   printf("message queue: done sending messages.\n");
   return 0;
}
