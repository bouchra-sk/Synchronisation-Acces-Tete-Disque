
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>

/* ---------- variables globales partagees ---------- */

int n;                  /* nombre de pistes */
int nb_threads;         /* nombre de threads */

int k = 0;              /* piste ou se trouve la tete */
int libre = 1;          /* 1 : tete libre, 0 : tete occupee */

int *attente;           /* nombre de threads en attente par piste */
int *pistes;            /* piste demandee par chaque thread */

sem_t *sem_piste;       /* un semaphore par piste */

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

/* ---------- demande d'acces a la piste p ---------- */

void acceder(int p)
{
    pthread_mutex_lock(&mutex);

    if (libre)
    {
        /* tete libre : servi immediatement */
        libre = 0;
        k = p;

        pthread_mutex_unlock(&mutex);
    }
    else
    {
        /* tete occupee : attente sur la piste p */
        attente[p]++;

        pthread_mutex_unlock(&mutex);

        sem_wait(&sem_piste[p]);
    }
}

/* ---------- liberation de la tete et choix du suivant ---------- */

void liberer(void)
{
    int s, trouve = 0;

    pthread_mutex_lock(&mutex);

    /* 1) meme piste k */
    if (attente[k] > 0)
    {
        attente[k]--;
        trouve = 1;
        sem_post(&sem_piste[k]);
    }

    /* 2) pistes superieures : k+1 -> n-1 */
    for (s = k + 1; s < n && !trouve; s++)
    {
        if (attente[s] > 0)
        {
            attente[s]--;
            k = s;
            trouve = 1;
            sem_post(&sem_piste[s]);
        }
    }

    /* 3) pistes inferieures : k-1 -> 0 */
    for (s = k - 1; s >= 0 && !trouve; s--)
    {
        if (attente[s] > 0)
        {
            attente[s]--;
            k = s;
            trouve = 1;
            sem_post(&sem_piste[s]);
        }
    }

    /* 4) personne n'attend */
    if (!trouve)
        libre = 1;

    pthread_mutex_unlock(&mutex);
}

/* ---------- code d'un thread ---------- */

void* Thread_Disque(void* x)
{
    int num = (int)(long)x;
    int p = pistes[num - 1];

    printf("Le thread %d demande la piste %d\n", num, p);

    acceder(p);

    printf("---------Le thread %d accede a la piste %d\n", num, p);

    usleep(200000);

    printf("Le thread %d a termine sur la piste %d\n", num, p);

    liberer();

    return NULL;
}

/* ---------- programme principal ---------- */

int main(void)
{
    int i;
    int cree = 0;

    pthread_t *th;

    /* Saisie du nombre de pistes */
    printf("Donner le nombre de pistes du disque : ");
    scanf("%d", &n);

    /* Saisie du nombre de threads */
    printf("Donner le nombre de threads : ");
    scanf("%d", &nb_threads);

    if (n <= 0 || nb_threads <= 0)
    {
        printf("Erreur : les nombres doivent etre positifs.\n");
        return 1;
    }

    /* Allocation dynamique des tableaux */
    attente = calloc(n, sizeof(int));
    pistes = malloc(nb_threads * sizeof(int));
    sem_piste = malloc(n * sizeof(sem_t));
    th = malloc(nb_threads * sizeof(pthread_t));

    if (attente == NULL || pistes == NULL ||
        sem_piste == NULL || th == NULL)
    {
        printf("Erreur d'allocation memoire.\n");
        return 1;
    }

    /* Initialisation des semaphores */
    for (i = 0; i < n; i++)
    {
        sem_init(&sem_piste[i], 0, 0);
    }

    /* Saisie de la piste demandee par chaque thread */
    for (i = 0; i < nb_threads; i++)
    {
        do
        {
            printf("Donner la piste demandee par le thread %d (0 a %d) : ",
                   i + 1, n - 1);

            scanf("%d", &pistes[i]);

            if (pistes[i] < 0 || pistes[i] >= n)
                printf("Piste invalide ! Recommencer.\n");

        } while (pistes[i] < 0 || pistes[i] >= n);
    }

    /* Creation des threads */
    for (i = 0; i < nb_threads; i++)
    {
        printf("Creation du thread num %d (piste %d)\n\n",
               i + 1, pistes[i]);

        if (pthread_create(&th[i], NULL, Thread_Disque,
                           (void*)(long)(i + 1)) != 0)
        {
            perror("Erreur creation thread");
            break;
        }

        cree++;
    }

    /* Attendre la terminaison des threads */
    for (i = 0; i < cree; i++)
    {
        pthread_join(th[i], NULL);
    }

    printf("Fin du pere\n");

    /* Liberation des ressources */
    for (i = 0; i < n; i++)
        sem_destroy(&sem_piste[i]);

    pthread_mutex_destroy(&mutex);

    free(attente);
    free(pistes);
    free(sem_piste);
    free(th);

    return 0;
}
