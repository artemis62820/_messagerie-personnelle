#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <setjmp.h>
#include <unistd.h>
#include <fcntl.h>


#define SIZE 256

sigjmp_buf contexte;


void gestionnaire(int)
{
    siglongjmp(contexte, 1);
}




int main(int argc, char* argv[])
{

if(argc < 3)
    {
        printf("programme a besoin de 3\n");
        exit(EXIT_FAILURE);
    }

    struct sigaction action;
    action.sa_handler = &gestionnaire;
    action.sa_flags = 0;
    sigemptyset(&action.sa_mask);

    sigaction(SIGINT, &action, NULL);


    char* login = argv[1];
    char* id_tube= argv[2];
    int key_shared = atoi(argv[3]);
    int fd;

    char buffer_read[SIZE];
    char buffer_send[SIZE];

    if(sigsetjmp(contexte, 1) != 0)
    {
        sprintf(buffer_send, "%s a quitté la discussion\n", login);
        fd = open(id_tube, O_WRONLY);
        write(fd, buffer_send, SIZE);
        exit(EXIT_SUCCESS);
    }

    printf("\n--- Bienvenue %s ---\n", login);
printf("Tapez un message (ou 'exit' pour quitter, Ctrl+C fonctionne aussi).\n");
    
     while (1) {
        char buffer_read[SIZE];
        char buffer_send[SIZE];
        int fd;

        printf("Tapez votre message: ");
        if (fgets(buffer_read, SIZE, stdin) == NULL) {
            perror("Erreur de lecture");
            continue;
        }

        buffer_read[strcspn(buffer_read, "\n")] = 0;  // enlever \n
        sprintf(buffer_send, "%s: %s", login, buffer_read);

        if ((fd = open(id_tube, O_WRONLY)) != -1) {
            write(fd, buffer_send, SIZE);
            close(fd);
        } else {
            perror("Erreur d'ouverture du FIFO");
        }

        if (strcmp(buffer_read, "exit") == 0)
            break;
    }

}