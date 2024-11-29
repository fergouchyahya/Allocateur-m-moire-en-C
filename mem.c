/* On inclut l'interface publique */
#include "mem.h"
/* ainsi que les détails d'implémentation locaux */
#include "common.h"

#include <assert.h>
#include <stddef.h>
#include <string.h>

/* Définition de l'alignement recherché
 * Avec gcc, on peut utiliser __BIGGEST_ALIGNMENT__
 * sinon, on utilise 16 qui conviendra aux plateformes qu'on cible
 */
#ifdef __BIGGEST_ALIGNMENT__
#define ALIGNMENT __BIGGEST_ALIGNMENT__
#else
#define ALIGNMENT 16
#endif

/* structure placée au début de la zone de l'allocateur

   Elle contient toutes les variables globales nécessaires au
   fonctionnement de l'allocateur

   Elle peut bien évidemment être complétée
*/
struct allocator_header
{
    size_t memory_size;
    mem_fit_function_t *fit;
};

/* La seule variable globale autorisée
 * On trouve à cette adresse le début de la zone à gérer
 * (et une structure 'struct allocator_header)
 */
static void *memory_addr;

static inline void *get_system_memory_addr()
{
    return memory_addr;
}

static inline struct allocator_header *get_header()
{
    struct allocator_header *h;
    h = get_system_memory_addr();
    return h;
}

static inline size_t get_system_memory_size()
{
    return get_header()->memory_size;
}

struct fb
{
    // Taille, entête compris
    size_t size;
    struct fb *next;
    /* ... */
};

void mem_init(void *mem, size_t taille)
{
    memory_addr = mem;                       // on enregistre l'adresse de base de la mémoire
    assert(mem == get_system_memory_addr()); // verification que l'adresse est bien enregistrer
    // inintialisation du allocateur header
    struct allocator_header *header = get_header();
    header->memory_size = taille;
    header->fit = mem_fit_first;
    assert(taille == get_memory_size());                               // verification que la taille est bien enregistrer
    void *free_block_addr = (void *)(header + 1);                      // calcul de la première adresse
    size_t free_block_size = taille - sizeof(struct allocator_header); // calcul de la taille disponible pour l'allocation
    free_block_size -= free_block_size % ALIGNMENT;                    // verification de l'allignement
    struct fb *first_block = free_block_addr;
    first_block->size = free_block_size;
    first_block->next = NULL; // initiallementpas de block vide
    assert((void *)first_block == (void *)(header + 1));
    assert(first_block->size <= get_system_memory_size() - sizeof(struct allocator_header));
    mem_fit(&mem_fit_first);
}

void mem_show(void (*print)(void *, size_t, int))
{
    struct allocator_header *header = get_header();                         // recupération du début de la mémoire
    struct fb *current = (struct fb *)((void *)header + 1);                 // calcul du début du block dispo
    void *memory_end = (void *)((char *)memory_addr + header->memory_size); // taille totale de la mémoire gérable
                                                                            // Iterate over all blocks (both free and occupied)
    while ((void *)current < memory_end)
    {
        // voir si le block est dispo ou occuper
        int is_free = current->next != NULL;

        // on fait un print avec la taille
        print((void *)current, current->size, is_free);

        // on passe à la nouvelle zone
        current = (struct fb *)((char *)current + current->size);
    }
}

void mem_fit(mem_fit_function_t *f)
{
    /* ... */
}

void *mem_alloc(size_t taille)
{
    /* ... */
    __attribute__((
        unused)) /* juste pour que gcc compile ce squelette avec -Werror */
    struct fb *fb = get_header()->fit(/*...*/ NULL, /*...*/ 0);
    /* ... */
    return NULL;
}

void mem_free(void *mem)
{
}

struct fb *mem_fit_first(struct fb *list, size_t size)
{
    return NULL;
}

/* Fonction à faire dans un second temps
 * - utilisée par realloc() dans malloc_stub.c
 * - nécessaire pour remplacer l'allocateur de la libc
 * - donc nécessaire pour 'make test_ls'
 * Lire malloc_stub.c pour comprendre son utilisation
 * (ou en discuter avec l'enseignant)
 */
size_t mem_get_size(void *zone)
{
    /* zone est une adresse qui a été retournée par mem_alloc() */

    /* la valeur retournée doit être la taille maximale que
     * l'utilisateur peut utiliser dans cette zone */
    return 0;
}

/* Fonctions facultatives
 * autres stratégies d'allocation
 */
struct fb *mem_fit_best(struct fb *list, size_t size)
{
    return NULL;
}

struct fb *mem_fit_worst(struct fb *list, size_t size)
{
    return NULL;
}
