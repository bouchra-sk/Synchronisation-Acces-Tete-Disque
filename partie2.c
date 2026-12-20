
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>
#include <semaphore.h>

#define MONTEE   1
#define DESCENTE 0

/* ---------- variables globales partagees ---------- */

int n;                  /* nombre de pistes */
int nb_threads;         /* nombre de threads */
int Q;                  /* nombre max d'acces consecutifs sur une meme piste */

int k = 0;              /* piste ou se trouve la tete */
int libre = 1;          /* 1 : tete libre, 0 : tete occupee */
int direction;          /* MONTEE ou DESCENTE */
int compteur = 0;       /* acces consecutifs accordes sur la piste k */

int *attente;           /* nombre de threads en attente par piste */
int *pistes;            /* piste demandee par chaque thread */

sem_t *sem_piste;       /* un semaphore par piste */

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

/* ---------- recherche d'un thread en attente dans le sens dir ----------
   (appelee avec le mutex verrouille)
   permet_k = 0 : la piste k est ignoree (limite Q atteinte)
   retourne la piste trouvee ou -1 */

int chercher(int dir, int permet_k)
{
    int s;

    if (permet_k && attente[k] > 0)
        return k;

    if (dir == MONTEE)
    {
        for (s = k + 1; s < n; s++)
            if (attente[s] > 0)
                return s;
    }
    else
    {
        for (s = k - 1; s >= 0; s--)
            if (attente[s] > 0)
                return s;
    }

    return -1;
}

/* ---------- demande d'acces a la piste p ---------- */

void acceder(int p)
{
    pthread_mutex_lock(&mutex);

    if (libre)
    {
        /* tete libre : servi immediatement */
        libre = 0;
        k = p;
        compteur = 1;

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

/* ---------- liberation de la tete et choix du suivant (SCAN) ---------- */

void liberer(void)
{
    int s;
    int dir_initiale;
    int permet_k;

    pthread_mutex_lock(&mutex);

    dir_initiale = direction;
    permet_k = (compteur < Q);

    /* 1) recherche dans la direction courante */
    s = chercher(direction, permet_k);

    /* 2) rien : on inverse la direction et on cherche dans l'autre sens */
    if (s < 0)
    {
        direction = (direction == MONTEE) ? DESCENTE : MONTEE;
        s = chercher(direction, permet_k);
    }

    /* 3) seule la piste k attend encore (limite Q atteinte) : on la sert quand meme */
    if (s < 0 && attente[k] > 0)
    {
        s = k;
        compteur = 0;
    }

    if (s < 0)
    {
        /* 4) personne n'attend : tete libre, direction inchangee */
        direction = dir_initiale;
        libre = 1;
    }
    else
    {
        attente[s]--;

        if (s == k)
            compteur++;
        else
        {
            k = s;
            compteur = 1;
        }

        /* libre reste a 0 : la tete passe directement au suivant */
        sem_post(&sem_piste[s]);
    }

    pthread_mutex_unlock(&mutex);
}

/* ---------- code d'un thread ---------- */

void* Thread_Disque(void* x)
{
    int num = (int)(long)x;
    int p = pistes[num - 1];

    printf("Le thread %d demande la piste %d\n", num, p);

    acceder(p);

    printf("---------Le thread %d accede a la piste %d (direction %s)\n",
           num, p, direction == MONTEE ? "MONTEE" : "DESCENTE");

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

    /* Saisie de Q */
    printf("Donner Q (nombre max d'acces consecutifs sur une piste) : ");
    scanf("%d", &Q);

    if (n <= 0 || nb_threads <= 0 || Q <= 0)
    {
        printf("Erreur : les nombres doivent etre positifs.\n");
        return 1;
    }

    /* Direction initiale aleatoire */
    srand(time(NULL));
    direction = rand() % 2;
    printf("Direction initiale : %s\n",
           direction == MONTEE ? "MONTEE" : "DESCENTE");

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
