#include "common.h"
#include "mem.h"
#include <assert.h>
#include <stdio.h>
#include <stdint.h> // Nécessaire pour uintptr_t

#define ALIGNMENT 16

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

    // Calculate the maximum allocatable size
    size_t overhead = 16; // Metadata size
    size_t max_block_size = taille - overhead;

    // Align the max block size
    max_block_size = (max_block_size / ALIGNMENT) * ALIGNMENT;

    // Attempt to allocate the maximum block
    void *block = mem_alloc(max_block_size);
    assert(block != NULL);
    printf("Bloc de taille maximale (%zu octets) alloué avec succès.\n", max_block_size);

    // Verify that no more memory can be allocated
    void *extra_block = mem_alloc(1);
    assert(extra_block == NULL);
    printf("Aucune mémoire supplémentaire disponible pour une nouvelle allocation.\n");

    printf("test_boundary_conditions OK\n");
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

    printf("=== Tous les tests sont passés ===\n");
    return 0;
}
