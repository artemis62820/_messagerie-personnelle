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




#define NB_CLIENTS_MAX 10
sem_t sem;

struct info_client{
    char login[10];
    int socket;
};

struct info_client annuaire[NB_CLIENTS_MAX];
pthread_mutex_t mymutex = PTHREAD_MUTEX_INITIALIZER;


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


void init()
{
    pthread_mutex_lock(&mymutex);
    for (int i = 0; i < NB_CLIENTS_MAX; i++)
    {
        annuaire[i].socket = -1;
        memset(annuaire[i].login, 0, sizeof(annuaire[i].login));
        
    }

    pthread_mutex_unlock(&mymutex);
    
}


int login_exits(char* login)
{
    pthread_mutex_lock(&mymutex);

    for (int i = 0; i < NB_CLIENTS_MAX; i++)
    {
        if(annuaire[i].socket >= 0 && strcmp(annuaire[i].login, login) == 0 )
        {
            pthread_mutex_unlock(&mymutex);
            return 0;
        }

            }

        pthread_mutex_unlock(&mymutex);
        return 1;
    
}


void broadcast_message(int index, char* message)
{
    pthread_mutex_lock(&mymutex);
    for (int i = 0; i < NB_CLIENTS_MAX; i++)
    {
        if(annuaire[i].socket >= 0 && i != index)
        {
            send(annuaire[i].socket, message, strlen(message) + 1, 0);

        }
        
    }
    pthread_mutex_unlock(&mymutex);
    
}


int authenticate_client(int s)
{
    char buffer_read[256];
    if(recv(s, buffer_read, 256, 0) <= 0)
    {
        printf("erreur reception identifiant\n");
        exit(EXIT_FAILURE);
    }

    login_exits(buffer_read);
    pthread_mutex_lock(&mymutex);
    for (int i = 0; i < NB_CLIENTS_MAX; i++)
        {
            if (annuaire[i].socket == -1 )
            {
                sprintf(annuaire[i].login, "%s", buffer_read);
                annuaire[i].socket = s;
                pthread_mutex_unlock(&mymutex);
                return i;
            }
            
        }

         pthread_mutex_unlock(&mymutex);


}


// void* communication_with_client(void* arg)
// {
//     int socket = *(int*) arg;
//     free(arg);
//     int index = authenticate_client(socket);
//     char buffer_serveur[256];

//     while(recv(socket, buffer_serveur, 256, 0))
//     {
//         broadcast_message(index, buffer_serveur);
//     }
// }

void* communication_with_client(void* arg)
{
    int socket = *(int*)arg;
    free(arg); // car malloc dans main

    int index = authenticate_client(socket);
    if (index == -1)
    {
        sem_post(&sem);
        pthread_exit(NULL);
    }

    char buffer_serveur[256];
    while (recv(socket, buffer_serveur, 256, 0) > 0)
    {
        broadcast_message(index, buffer_serveur);
    }

    // Déconnexion
    pthread_mutex_lock(&mymutex);
    annuaire[index].socket = -1;
    memset(annuaire[index].login, 0, sizeof(annuaire[index].login));
    pthread_mutex_unlock(&mymutex);
    close(socket);
    sem_post(&sem);
    pthread_exit(NULL);
}



int main()
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    char* host = "localhost";
    int port = 5000;
    struct sockaddr_in* addresse_serveur = adresse(host, port, SOCK_STREAM);
    socklen_t taille = sizeof(struct sockaddr_in);
    sem_init(&sem, 0, NB_CLIENTS_MAX);

    if(bind(fd, (struct sockaddr*)addresse_serveur, taille) < 0)
    {
        printf("erreur bind\n");
        exit(EXIT_FAILURE);
    } 

    if(listen(fd, 10) < 0)
    {
        printf("erreur écoute\n");
    }

    printf("écoute.....\n");

    while(1)
    {
        struct sockaddr_in addr;
        socklen_t size = sizeof(struct sockaddr_in);
        int* s_client = malloc(sizeof(int));
        int real_sock;

         sem_wait(&sem);

        if((real_sock = accept(fd, (struct sockaddr*)&addr, &size)) < 0)
        {
            printf("erreur connexion au serveur\n");
            sem_post(&sem);
            continue;
            //exit(EXIT_FAILURE);
        }
        *s_client = real_sock;
        printf("connexion établie\n");

        pthread_t thread;

        pthread_create(&thread, NULL, communication_with_client, s_client);
        pthread_detach(thread);


    }
}