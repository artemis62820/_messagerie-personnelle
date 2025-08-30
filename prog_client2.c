#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <setjmp.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/types.h>
#include <pthread.h>
#include <semaphore.h>
#include <sys/shm.h>
#include <sys/ipc.h>
#include <time.h>
#include <sys/stat.h>

#define SIZE 128

sem_t mysem;

typedef struct {
    int socket;
    char* id_tube;
} argsThread;







struct sockaddr_in* adresse(char* host, int port, int socktype)
{
    struct sockaddr_in* res = (struct sockaddr_in*) malloc (sizeof(struct sockaddr_in));
    memset(res, 0, sizeof(struct sockaddr_in));

    res->sin_family = AF_INET;
    res->sin_port = htons(port);

    struct addrinfo hints;
    memset(&hints, 0, sizeof(struct addrinfo));
    hints.ai_family = AF_INET;
    hints.ai_socktype = socktype;

    struct addrinfo* result;

    if(getaddrinfo(host, NULL, &hints, &result) != 0)
    {
        printf("erreur de récupération\n");
    }

    struct sockaddr_in* ipv4 = (struct sockaddr_in*) result->ai_addr;

    res->sin_addr = ipv4->sin_addr;

    freeaddrinfo(result);

    return res;
}


void* listen_server(void* arg)
{
    int socket = *(int*) arg;

    while(1)
    {
        sleep(4);
        if (sem_wait(&mysem) == -1) { perror("sem_wait"); exit(EXIT_FAILURE); }
        printf("ecoute serveur\n");
        char buffer_read1[256];
        recv(socket, buffer_read1, sizeof(buffer_read1), 0);
        printf("%s\n", buffer_read1);
        sem_post(&mysem);
    }
     pthread_exit(NULL);
}


void* listen_writer(void* arg)
{
    argsThread* param = (argsThread*) arg;

    while(1)
    {
        int fd;
        if (sem_wait(&mysem) == -1) { perror("sem_wait"); exit(EXIT_FAILURE); }
        char buffer_read2[256];
        if ((fd = open(param->id_tube, O_RDONLY)) == -1) {
            perror("Erreur ouverture tube");
            pthread_exit(NULL);
        }
        read(fd, buffer_read2, sizeof(buffer_read2));
        send(param->socket, buffer_read2, 256, 0);
        printf("%s\n", buffer_read2);
        sem_post(&mysem);
    }
     pthread_exit(NULL);

}


int connect_server(char* host, int port)
{
    int fd1_client = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in* adresse_serveur = adresse(host, port, SOCK_STREAM);
    socklen_t taille = sizeof(struct sockaddr_in);


    if((connect(fd1_client, (struct sockaddr*) adresse_serveur, taille)) < 0)
    {
        printf("erreur connexion serveur\n");
        exit(EXIT_FAILURE);
    }

    printf("connexion établie\n");

    return fd1_client;
}

void choose_login(int s, char login[10])
{

     while(1)
     {
        int reponse;
        if(send(s, login,10, 0) == -1)
    {
        printf("erreur envoie identifiant\n");
        exit(EXIT_FAILURE);
    }
    
    if(recv(s, &reponse, sizeof(int), 0) == -1)
    {
        printf("erreur réception\n");
        exit(EXIT_FAILURE);
    }

    if(reponse == 0)
    {
        printf("existe déjà veuillez choisir un autre\n");
    }else if(reponse == 1)
    {
        break;
    }

     }

}



int main()
{

    srand(time(NULL));
    argsThread* args = malloc(sizeof(argsThread));
    int key = rand() % 1000;
     pthread_t thread1, thread2;
    char* host = "localhost";
    char log[10];
    int port = 5000;
    sem_init(&mysem, 0, 1);

    int sock = connect_server(host, port);
    args->socket = sock;
    printf("veuillez choisir un identifiant\n");
    scanf("%s", log);

    mkfifo("FIFO_login", 0600);
    args->id_tube = "FIFO_login";
    int shmid;

    if((shmid = shmget(key, SIZE, 0600 | IPC_CREAT)) == -1)
    {
        printf("erreur de création segment\n");
        exit(EXIT_FAILURE);
    }

    sem_t* sem = (sem_t*) shmat(shmid, NULL, 0);

    sem_init(sem, 1, 1);

    if(fork() == 0)
    {
        printf("fils exécute\n");
        char buffer[256];
        sprintf(buffer, "gnome-terminal -- bash -c \"./writer %s %s %d\"", log, args->id_tube, key);
        system(buffer);
    }else{
        sleep(5);

        printf("père exécute\n");

         pthread_create(&thread1, NULL, listen_server, &sock);
         pthread_create(&thread2, NULL, listen_writer, (void*)args);
         

    }

    pthread_join(thread1, NULL);
    pthread_join(thread2, NULL);

    sem_destroy(&mysem);

   




    


}