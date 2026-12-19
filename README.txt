# Gestion des accès concurrents à un disque dur

## Présentation du projet

Ce projet est réalisé dans le cadre du module **Systèmes d'exploitation**, en Master 1 Systèmes d'Information et Intelligence Artificielle (SII).

Il consiste à modéliser et à implémenter en langage C la gestion des accès concurrents à un disque dur partagé par plusieurs threads.

Le disque dur comporte plusieurs pistes et possède une seule tête de lecture/écriture. Chaque thread souhaite accéder à une piste précise. Le problème consiste à synchroniser les accès afin d'éviter que plusieurs threads utilisent simultanément la tête du disque.

L'implémentation utilise les mécanismes de synchronisation POSIX :
- Les threads (`pthread`) ;
- Les mutex (`pthread_mutex`) ;
- Les sémaphores (`sem_t`).

## Partie 1 : Gestion des accès selon la priorité des pistes

Dans cette première partie, plusieurs threads demandent l'accès à différentes pistes du disque.

La gestion des accès suit les règles suivantes :

1. Si la tête est libre, le thread accède immédiatement à la piste demandée.
2. Si la tête est occupée, le thread attend sur la piste correspondante.
3. Lorsqu'un thread termine son opération, il sélectionne le prochain thread à réveiller selon l'ordre suivant :
   - Priorité à un thread en attente sur la même piste.
   - Sinon, recherche sur les pistes supérieures, de `k + 1` à `n - 1`.
   - Sinon, recherche sur les pistes inférieures, de `k - 1` à `0`.
   - Si aucun thread n'attend, la tête devient libre.

L'objectif est d'assurer un accès exclusif à la tête du disque tout en respectant l'ordre de sélection demandé.

## Partie 2 : Gestion des accès avec la politique de l'ascenseur (SCAN)

Dans cette deuxième partie, la politique de gestion est améliorée en utilisant l'algorithme de l'ascenseur, appelé **SCAN**.

Contrairement à la première partie, la tête du disque conserve une direction de déplacement :
- `MONTEE` : recherche des threads sur la piste actuelle puis sur les pistes supérieures.
- `DESCENTE` : recherche des threads sur la piste actuelle puis sur les pistes inférieures.

La direction initiale est choisie aléatoirement.

Lorsqu'un thread termine son accès :
1. La sélection des prochains threads respecte la direction courante.
2. Si aucun thread n'attend dans cette direction, la direction est inversée.
3. Si aucun thread n'attend sur aucune piste, la tête devient libre et conserve sa direction.

Une limite supplémentaire est introduite avec le paramètre `Q` : au maximum, `Q` accès consécutifs peuvent être accordés sur une même piste. Au-delà de cette limite, la sélection passe à une autre piste dans le sens courant, même si des threads attendent encore sur la piste actuelle.

Cette politique permet d'éviter qu'une seule piste monopolise continuellement la tête du disque.

## Technologies et mécanismes utilisés

- **Langage :** C
- **Bibliothèque :** POSIX Threads (`pthread`)
- **Synchronisation :** Mutex et sémaphores
- **Environnement :** Linux / environnement compatible POSIX

## Compilation et exécution

Pour compiler les programmes avec GCC :

```bash
gcc partie1.c -o partie1 -pthread
gcc partie2.c -o partie2 -pthread
```

Pour exécuter :

```bash
./partie1
./partie2
```

## Objectifs pédagogiques

- Comprendre la synchronisation entre threads.
- Manipuler les mutex et les sémaphores en langage C.
- Protéger les variables globales partagées.
- Gérer l'accès concurrent à une ressource unique.
- Comparer deux politiques de sélection des pistes : une politique basée sur la priorité des pistes et la politique SCAN.

---

**Projet réalisé dans le cadre du module Systèmes d'exploitation — Master 1 SII.**