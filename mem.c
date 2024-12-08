#include "mem.h"
#include "common.h"

#include <assert.h>
#include <stddef.h>
#include <string.h>
#include <stdint.h>

/* Définition de l'alignement recherché */
#ifdef __BIGGEST_ALIGNMENT__
#define ALIGNMENT __BIGGEST_ALIGNMENT__
#else
#define ALIGNMENT 16
#endif

/* structure placée au début de la zone de l'allocateur */
struct allocator_header
{
    struct fb *first;        // Pointeur vers le premier bloc libre
    size_t memory_size;      // Taille totale de la mémoire
    mem_fit_function_t *fit; // Fonction pour l'ajustement des blocs libres
};

/* Structure pour les blocs libres */
struct fb
{
    size_t size;     // Taille totale du bloc (métadonnées incluses)
    struct fb *next; // Pointeur vers le prochain bloc libre
};

/* Structure pour les blocs occupés */
struct op
{
    size_t size;     // Taille totale du bloc (métadonnées incluses)
    struct op *next; // Pointeur vers le prochain bloc occupé
};

/* Variables globales */
static void *memory_addr;               // Adresse de base de la mémoire
static struct op *occupied_list = NULL; // Liste des blocs occupés

/* Récupère l'adresse mémoire système */
static inline void *get_system_memory_addr()
{
    return memory_addr;
}

/* Récupère l'entête de l'allocateur */
static inline struct allocator_header *get_header()
{
    return (struct allocator_header *)get_system_memory_addr();
}

/* Récupère la taille totale de la mémoire système */
static inline size_t get_system_memory_size()
{
    return get_header()->memory_size;
}

/* mem_init: Initialisation de la mémoire */
void mem_init(void *mem, size_t taille)
{
    memory_addr = mem;                       // Enregistre l'adresse de base
    assert(mem == get_system_memory_addr()); // Vérification que l'adresse est correcte

    struct allocator_header *header = get_header();
    header->memory_size = taille; // Enregistre la taille totale de la mémoire
    header->fit = mem_fit_first;  // Définit la fonction d'ajustement par défaut

    void *free_block_addr = (void *)(header + 1);                      // Adresse du premier bloc libre
    size_t free_block_size = taille - sizeof(struct allocator_header); // Taille de la mémoire libre
    free_block_size -= free_block_size % ALIGNMENT;                    // Ajuste pour respecter l'alignement

    struct fb *first_block = (struct fb *)free_block_addr;
    first_block->size = free_block_size;
    first_block->next = NULL; // Pas de blocs libres supplémentaires au départ

    occupied_list = NULL;        // Initialise la liste des blocs occupés comme vide
    header->first = first_block; // Enregistre le premier bloc libre

    mem_fit(&mem_fit_first);
}

/* mem_show: Affiche l'état de la mémoire */
void mem_show(void (*print)(void *, size_t, int))
{
    struct allocator_header *header = get_header();
    struct fb *block_fb = header->first; // Premier bloc libre
    struct op *block_op = occupied_list; // Premier bloc occupé

    // Afficher les blocs libres
    while (block_fb != NULL)
    {
        void *user_addr = (void *)((char *)block_fb + sizeof(size_t));
        size_t user_size = block_fb->size - sizeof(struct fb); // Taille sans métadonnées
        print(user_addr, user_size, 1);                        // 1 indique que le bloc est libre
        block_fb = block_fb->next;
    }

    // Afficher les blocs occupés
    while (block_op != NULL)
    {
        void *user_addr = (void *)((char *)block_op + sizeof(size_t));
        size_t user_size = block_op->size - sizeof(size_t); // Taille sans métadonnées
        print(user_addr, user_size, 0);                     // 0 indique que le bloc est occupé
        block_op = block_op->next;
    }
}

/* mem_fit: Définit la fonction de recherche d'ajustement */
void mem_fit(mem_fit_function_t *f)
{
    get_header()->fit = f;
}

/* mem_alloc: Alloue un bloc de mémoire */
void *mem_alloc(size_t taille)
{
    //  zero-sized allocation
    if (taille == 0)
    {
        return NULL; // No memory allocated for zero-size requests
    }
    // Ajuster la taille demandée pour respecter l'alignement
    size_t aligned_size = (taille + ALIGNMENT - 1) & ~(ALIGNMENT - 1);
    size_t total_size = aligned_size + sizeof(struct fb); // Taille totale avec métadonnées

    struct fb *prev = NULL;                                                  // Pointeur vers le bloc libre précédent
    struct fb *iter = get_header()->first;                                   // Recherche un bloc adapté
    struct fb *current = get_header()->fit(get_header()->first, total_size); // Trouver un bloc adapté à l'aide de la fonction d'ajustement
    if (current == NULL)
    {
        return NULL; // Aucun bloc libre disponible
    }
    while (iter && iter != current)
    {
        prev = iter;
        iter = iter->next;
    }

    // Vérifier si le bloc peut être divisé
    if (current->size >= total_size + sizeof(struct fb))
    {
        struct fb *new_free_block = (struct fb *)((char *)current + total_size);
        new_free_block->size = current->size - total_size;
        new_free_block->next = current->next;

        current->size = total_size;

        if (prev)
        {
            prev->next = new_free_block;
        }
        else
        {
            get_header()->first = new_free_block;
        }
    }
    else
    { // Sinon, retirer complètement le bloc de la liste
        if (prev)
        {
            prev->next = current->next;
        }
        else
        {
            get_header()->first = current->next;
        }
    }

    // Ajouter le bloc à la liste des blocs occupés
    struct op *new_op_block = (struct op *)current;
    new_op_block->size = current->size;
    new_op_block->next = occupied_list;
    occupied_list = new_op_block;

    // Retourner l'adresse utilisable après les métadonnées
    void *user_address = (void *)((uintptr_t)current + sizeof(size_t));
    uintptr_t aligned_address = ((uintptr_t)user_address + (ALIGNMENT - 1)) & ~(ALIGNMENT - 1);

    return (void *)aligned_address;
}

/* mem_free: Libère un bloc de mémoire */
void mem_free(void *mem)
{
    if (mem == NULL)
        return;

    // Récupérer le bloc correspondant, y compris les métadonnées
    struct fb *block_to_free = (struct fb *)((char *)mem - sizeof(size_t));
    struct allocator_header *header = get_header();

    // Supprimer le bloc de la liste des blocs occupés
    struct op *prev_op = NULL;
    struct op *current_op = occupied_list;

    while (current_op && (void *)current_op != (void *)block_to_free)
    {
        prev_op = current_op;
        current_op = current_op->next;
    }

    if (current_op)
    {
        if (prev_op)
        {
            prev_op->next = current_op->next;
        }
        else
        {
            occupied_list = current_op->next;
        }
    }
    else
    {
        // Si le bloc à libérer n'est pas trouvé, afficher une erreur
        fprintf(stderr, "Erreur: Tentative de libération d'une zone non allouée\n");
        return;
    }

    // Convertir le bloc en bloc libre
    block_to_free->next = NULL;

    // Ajouter le bloc à la liste des blocs libres en maintenant l'ordre par adresse
    struct fb *prev = NULL;
    struct fb *current = header->first;

    while (current && current < block_to_free)
    {
        prev = current;
        current = current->next;
    }

    block_to_free->next = current;

    if (prev)
    {
        prev->next = block_to_free;
    }
    else
    {
        header->first = block_to_free;
    }

    // Fusionner les blocs libres adjacents
    if (current && (void *)block_to_free + block_to_free->size == (void *)current)
    {
        block_to_free->size += current->size;
        block_to_free->next = current->next;
    }

    if (prev && (void *)prev + prev->size == (void *)block_to_free)
    {
        prev->size += block_to_free->size;
        prev->next = block_to_free->next;
    }
}

/* Fonction d'ajustement first-fit */
struct fb *mem_fit_first(struct fb *list, size_t size)
{
    struct fb *current = list;
    while (current != NULL)
    {
        if (current->size >= size)
        {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

/* Fonctions pour les stratégies avancées */
struct fb *mem_fit_best(struct fb *list, size_t size)
{
    struct fb *current = list;
    struct fb *best_block = NULL;

    while (current != NULL)
    {
        // Si le bloc actuel est assez grand
        if (current->size >= size)
        {
            // Si c'est le premier bloc trouvé ou un bloc plus petit que celui déjà retenu
            if (best_block == NULL || current->size < best_block->size)
            {
                best_block = current;
            }
        }
        current = current->next;
    }

    return best_block;
}

struct fb *mem_fit_worst(struct fb *list, size_t size)
{
    struct fb *current = list;
    struct fb *worst_block = NULL;

    while (current != NULL)
    {
        // Si le bloc actuel est assez grand
        if (current->size >= size)
        {
            // Si c'est le premier bloc trouvé ou un bloc plus grand que celui déjà retenu
            if (worst_block == NULL || current->size > worst_block->size)
            {
                worst_block = current;
            }
        }
        current = current->next;
    }

    return worst_block;
}
