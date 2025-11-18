# Résumé 

Ce document présente un allocateur mémoire minimaliste implémenté en C,
inspiré des mécanismes internes de `malloc` et `free`. Le projet explore
la gestion d'une zone mémoire contiguë, la gestion des métadonnées, la
coalescence de blocs et plusieurs stratégies d'ajustement (*first-fit*,
*best-fit*, *worst-fit*).

# Introduction

Cet allocateur mémoire reproduit de façon simplifiée le fonctionnement
de l'allocation dynamique. Il gère une zone mémoire unique, divisée en
blocs libres et occupés, alignés à 16 octets. Le but est d'observer
concrètement les opérations internes habituellement cachées derrière les
appels standards à `malloc` et `free`.

# Principes de fonctionnement

L'allocateur réserve une zone mémoire contenant :

-   un en-tête (taille totale, pointeur premier bloc libre, stratégie
    d'ajustement) ;

-   une liste chaînée de blocs libres ;

-   une liste chaînée de blocs occupés.

Les stratégies d'ajustement disponibles sont :

-   **first-fit** : premier bloc assez grand ;

-   **best-fit** : bloc ayant la taille minimale adaptée ;

-   **worst-fit** : bloc le plus grand.

# Gestion des métadonnées

Chaque bloc libre ou occupé contient des métadonnées :

-   la taille du bloc ;

-   des pointeurs de chaînage ;

Lors d'une allocation, l'allocateur :

1.  recherche un bloc adapté (selon la stratégie choisie) ;

2.  découpe le bloc si nécessaire ;

3.  marque le bloc comme occupé.

Lors de la libération, le bloc est réinséré dans la liste des blocs
libres, puis l'allocateur tente automatiquement une **coalescence** avec
les blocs libres adjacents afin de réduire la fragmentation.

Exemple d'organisation mémoire  :



# Structure du code source

    .
    ├── mem.h              # Déclarations principales
    ├── mem.c              # Allocateur + gestion mémoire
    ├── mem_fit.c          # Stratégies d'ajustement
    ├── test_init.c        # Tests unitaires
    └── README.tex         # Ce document

Les fonctions principales sont :

-   `mem_init` : initialise la mémoire ;

-   `mem_alloc` : alloue un bloc ;

-   `mem_free` : libère un bloc et tente la fusion ;

-   `mem_show` : affiche l'état interne ;

-   `mem_fit_first / best / worst`.

# Tests et validation

Les tests couvrent :

-   l'initialisation de la mémoire ;

-   les allocations et libérations successives ;

-   les cas limites (taille 0, taille trop grande) ;

-   l'alignement 16 octets ;

-   la coalescence ;

-   la comparaison des stratégies d'ajustement ;

-   l'affichage mémoire via `mem_show`.

Tous les tests valident un comportement conforme aux exigences.

# Conclusion

Ce travail pratique met en évidence la complexité réelle d'un allocateur
mémoire. Il illustre le rôle fondamental des métadonnées, de
l'alignement et de la fusion des blocs. Les différentes stratégies
d'ajustement permettent de comprendre comment les choix d'implémentation
impactent la fragmentation et les performances.
