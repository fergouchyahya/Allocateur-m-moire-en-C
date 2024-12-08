#include "common.h"
#include "mem.h"
#include <assert.h>
#include <stdio.h>
#include <stdint.h> // Nécessaire pour uintptr_t

#define ALIGNMENT 16
static void custom_print_block(void *adr, size_t size, int free)
{
    printf("Bloc %s: Adresse=%p, Taille=%zu\n", free ? "libre" : "occupé", adr, size);
}
void test_mem_init()
{
    size_t taille = 1024;
    char memory[taille];
    printf("Test: Initialisation mémoire (%zu octets)\n", taille);

    mem_init(memory, taille);
    printf("Mémoire initialisée avec succès.\n");

    void *block = mem_alloc(128);
    assert(block != NULL);
    printf("Bloc de 128 octets alloué avec succès.\n");

    mem_free(block);
    printf("Bloc libéré avec succès.\n");

    printf("test_mem_init OK\n");
}

void test_simple_alloc()
{
    size_t taille = 1024;
    char memory[taille];
    printf("Test: Allocation simple (%zu octets)\n", taille);

    mem_init(memory, taille);
    printf("Mémoire initialisée avec succès.\n");

    void *block = mem_alloc(128);
    assert(block != NULL);
    printf("Bloc de 128 octets alloué avec succès.\n");

    printf("test_simple_alloc OK\n");
}

void test_simple_free()
{
    size_t taille = 1024;
    char memory[taille];
    printf("Test: Libération simple (%zu octets)\n", taille);

    mem_init(memory, taille);
    printf("Mémoire initialisée avec succès.\n");

    void *block = mem_alloc(128);
    assert(block != NULL);
    printf("Bloc de 128 octets alloué avec succès.\n");

    mem_free(block);
    printf("Bloc libéré avec succès.\n");

    block = mem_alloc(128);
    assert(block != NULL);
    printf("Bloc de 128 octets réalloué avec succès.\n");

    printf("test_simple_free OK\n");
}

void test_empty_alloc()
{
    size_t taille = 1024;
    char memory[taille];
    printf("Test: Allocation vide (%zu octets)\n", taille);

    mem_init(memory, taille);
    printf("Mémoire initialisée avec succès.\n");

    void *block = mem_alloc(0);
    assert(block == NULL);
    printf("Allocation de 0 octets renvoie NULL comme prévu.\n");

    printf("test_empty_alloc OK\n");
}

void test_invalid_free()
{
    size_t taille = 1024;
    char memory[taille];
    printf("Test: Libération invalide (%zu octets)\n", taille);

    mem_init(memory, taille);
    printf("Mémoire initialisée avec succès.\n");

    int dummy;
    mem_free(&dummy); // Libération d'un pointeur invalide
    printf("Libération invalide traitée sans problème.\n");

    printf("test_invalid_free OK\n");
}

void test_alignment()
{
    size_t taille = 1024;
    char memory[taille];
    printf("Test: Alignement (%zu octets)\n", taille);

    mem_init(memory, taille);
    printf("Mémoire initialisée avec succès.\n");

    for (size_t size = 1; size <= 256; size *= 2)
    {
        void *block = mem_alloc(size);
        assert(block != NULL);
        // Vérifie que l'adresse est alignée
        assert(((uintptr_t)block % ALIGNMENT) == 0);
        printf("Bloc de taille %zu octets alloué avec un alignement correct (%d octets).\n", size, ALIGNMENT);
    }

    printf("test_alignment OK\n");
}
void test_boundary_conditions()
{
    size_t taille = 1024;
    char memory[taille];
    printf("Test: Conditions limites (%zu octets)\n", taille);

    mem_init(memory, taille);
    printf("Mémoire initialisée avec succès.\n");

    size_t low = 1;
    size_t high = taille;
    size_t max_alloc = 0;

    while (low <= high)
    {
        size_t mid = (low + high) / 2;
        void *block = mem_alloc(mid);
        if (block != NULL)
        {
            // We could allocate 'mid', record it and try bigger
            max_alloc = mid;
            mem_free(block);
            low = mid + 1;
        }
        else
        {
            // Couldn't allocate 'mid', try smaller
            high = mid - 1;
        }
    }

    // max_alloc is the largest block successfully allocated
    printf("Bloc de taille maximale (%zu octets) alloué avec succès.\n", max_alloc);

    // Try allocating just one byte more than max_alloc (if possible)
    void *extra_block = mem_alloc(max_alloc + 1);
    assert(extra_block == NULL);
    printf("Aucune mémoire supplémentaire disponible au-delà de %zu octets.\n", max_alloc);

    printf("test_boundary_conditions OK\n");
}
void test_coalescing()
{
    size_t taille = 1024;
    char memory[taille];
    printf("Test: Coalescence (%zu octets)\n", taille);

    mem_init(memory, taille);
    printf("Mémoire initialisée avec succès.\n");

    // Allouer plusieurs blocs
    void *block1 = mem_alloc(100);
    void *block2 = mem_alloc(200);
    void *block3 = mem_alloc(100);
    assert(block1 && block2 && block3);
    printf("Blocs de 100, 200, 100 octets alloués avec succès.\n");

    // Libérer block2 et block3 pour créer deux blocs libres adjacents
    mem_free(block2);
    mem_free(block3);
    printf("Deux blocs adjacents libérés.\n");

    // Maintenant, on devrait pouvoir allouer un bloc de 300 octets si la coalescence a bien fonctionné
    void *block_coalesced = mem_alloc(300);
    assert(block_coalesced != NULL);
    printf("Bloc de 300 octets alloué avec succès dans la zone coalescée.\n");

    printf("test_coalescing OK\n");
}
void test_custom_fit_function()
{
    size_t taille = 1024;
    char memory[taille];
    printf("Test: Fonction d'ajustement personnalisée (%zu octets)\n", taille);

    mem_init(memory, taille);
    printf("Mémoire initialisée avec succès.\n");

    // Créer plusieurs blocs pour fragmenter la mémoire
    void *b1 = mem_alloc(100);
    void *b2 = mem_alloc(50);
    void *b3 = mem_alloc(200);
    void *b4 = mem_alloc(50);
    assert(b1 && b2 && b3 && b4);
    printf("Blocs alloués pour créer une fragmentation.\n");

    mem_free(b2); // Libère un petit bloc
    mem_free(b4); // Libère un autre petit bloc
    printf("Deux petits blocs libérés.\n");

    // Passer à une stratégie 'best-fit'
    mem_fit(mem_fit_best);

    // Demander un bloc de 50 octets, best-fit devrait choisir le plus petit bloc libre approprié.
    void *b5 = mem_alloc(50);
    assert(b5 != NULL);
    printf("Allocation avec best-fit réussie.\n");

    // Passer à une stratégie 'worst-fit'
    mem_fit(mem_fit_worst);

    // Demander un bloc de 50 octets, worst-fit devrait choisir le plus grand bloc libre approprié.
    void *b6 = mem_alloc(50);
    assert(b6 != NULL);
    printf("Allocation avec worst-fit réussie.\n");

    printf("test_custom_fit_function OK\n");
}
void test_multiple_alloc_free()
{
    size_t taille = 2048;
    char memory[taille];
    printf("Test: Allocations et libérations multiples (%zu octets)\n", taille);

    mem_init(memory, taille);
    printf("Mémoire initialisée avec succès.\n");

    void *a = mem_alloc(100);
    void *b = mem_alloc(200);
    void *c = mem_alloc(300);
    assert(a && b && c);
    printf("Trois blocs alloués (100, 200, 300).\n");

    mem_free(b);
    printf("Bloc de 200 octets libéré.\n");

    void *d = mem_alloc(150);
    assert(d != NULL);
    printf("Bloc de 150 octets alloué après libération.\n");

    mem_free(a);
    mem_free(c);
    mem_free(d);
    printf("Tous les blocs libérés.\n");

    // Réallouer un grand bloc, devrait fonctionner si la mémoire est bien gérée
    void *e = mem_alloc(600);
    assert(e != NULL);
    printf("Bloc de 600 octets alloué après nettoyage.\n");

    printf("test_multiple_alloc_free OK\n");
}
void test_edge_case_size()
{
    size_t taille = 1024;
    char memory[taille];
    printf("Test: Tailles limites\n");

    mem_init(memory, taille);
    printf("Mémoire initialisée avec succès.\n");

    // Taille 0
    void *b0 = mem_alloc(0);
    assert(b0 == NULL);
    printf("Allocation de 0 octets renvoie NULL.\n");

    // Taille < ALIGNMENT (par exemple 1 octet)
    void *b1 = mem_alloc(1);
    assert(b1 != NULL && ((uintptr_t)b1 % ALIGNMENT) == 0);
    printf("Allocation de 1 octet réussie et alignée.\n");

    mem_free(b1);

    // Taille exactement ALIGNMENT
    void *b_align = mem_alloc(ALIGNMENT);
    assert(b_align != NULL && ((uintptr_t)b_align % ALIGNMENT) == 0);
    printf("Allocation de %d octets (ALIGNMENT) réussie et alignée.\n", ALIGNMENT);

    printf("test_edge_case_size OK\n");
}
void test_large_block_allocation()
{
    size_t taille = 1024;
    char memory[taille];
    printf("Test: Allocation d'un bloc trop grand (%zu octets)\n", taille);

    mem_init(memory, taille);
    printf("Mémoire initialisée avec succès.\n");

    void *block = mem_alloc(taille * 2); // Demander le double de la mémoire
    assert(block == NULL);
    printf("Allocation d'un bloc trop grand renvoie NULL comme prévu.\n");

    printf("test_large_block_allocation OK\n");
}
void test_memory_display()
{
    size_t taille = 1024;
    char memory[taille];
    printf("Test: Affichage de la mémoire (%zu octets)\n", taille);

    mem_init(memory, taille);
    printf("Mémoire initialisée avec succès.\n");

    void *b1 = mem_alloc(100);
    void *b2 = mem_alloc(50);
    assert(b1 && b2);

    printf("État de la mémoire après allocation:\n");
    mem_show(custom_print_block);

    mem_free(b1);
    printf("État de la mémoire après libération d'un bloc:\n");
    mem_show(custom_print_block);

    mem_free(b2);
    printf("État de la mémoire après libération du deuxième bloc (tout libre):\n");
    mem_show(custom_print_block);

    printf("test_memory_display OK\n");
}
void test_custom_print_function()
{
    size_t taille = 1024;
    char memory[taille];
    printf("Test: Fonction d'affichage personnalisée (%zu octets)\n", taille);

    mem_init(memory, taille);
    printf("Mémoire initialisée avec succès.\n");

    mem_show(custom_print_block);
    printf("Affichage effectué avec la fonction print personnalisée.\n");

    void *b = mem_alloc(200);
    assert(b != NULL);

    printf("État de la mémoire après allocation de 200 octets:\n");
    mem_show(custom_print_block);

    printf("test_custom_print_function OK\n");
}
void run_test(void (*test)(), const char *test_name)
{
    printf("===== %s =====\n", test_name);
    test();
    printf("[OK] %s\n\n", test_name);
}

int main()
{
    printf("=== Début des tests ===\n");

    run_test(test_mem_init, "Initialisation mémoire");
    run_test(test_simple_alloc, "Allocation simple");
    run_test(test_simple_free, "Libération simple");
    run_test(test_empty_alloc, "Allocation vide");
    run_test(test_invalid_free, "Libération invalide");
    run_test(test_alignment, "Alignement");
    run_test(test_boundary_conditions, "Conditions limites");

    // Tests avancés
    run_test(test_coalescing, "Coalescence");
    run_test(test_custom_fit_function, "Fonction d'ajustement personnalisée");
    run_test(test_multiple_alloc_free, "Allocations et libérations multiples");
    run_test(test_edge_case_size, "Tailles limites");
    run_test(test_large_block_allocation, "Bloc trop grand");
    run_test(test_memory_display, "Affichage de la mémoire");
    run_test(test_custom_print_function, "Fonction d'affichage personnalisée");

    printf("=== Tous les tests sont passés ===\n");
    return 0;
}
