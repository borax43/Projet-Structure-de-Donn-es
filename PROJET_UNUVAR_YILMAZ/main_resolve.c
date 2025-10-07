#include "cpu.h"
#include "addressing.h"
#include <stdio.h>
#include <stdlib.h>

#ifndef _POSIX_C_SOURCE
char *strdup(const char *s);
#endif


CPU* setup_test_environment() {
    CPU *cpu = cpu_init(1024);
    if (!cpu) {
        printf("Erreur : échec de l'initialisation du CPU.\n");
        return NULL;
    }

    // Initialisation des registres
    int *ax = (int *) hashmap_get(cpu->context, "AX");
    int *bx = (int *) hashmap_get(cpu->context, "BX");
    int *cx = (int *) hashmap_get(cpu->context, "CX");
    int *dx = (int *) hashmap_get(cpu->context, "DX");

    *ax = 0;
    *bx = 5;
    *cx = 100;  // CX pointe vers DS[100]
    *dx = 0;

    // Allocation du segment de données DS avec valeurs tests
    if (!hashmap_get(cpu->memory_handler->allocated, "DS")) {
        create_segment(cpu->memory_handler, "DS", 0, 200);
        for (int i = 0; i < 20; i++) {
            int *val = malloc(sizeof(int));
            *val = i * 10 + 1; // DS[0] = 1, DS[1] = 11, ...
            store(cpu->memory_handler, "DS", i, val);
        }
    }

    return cpu;
}

int main() {
    CPU *cpu = setup_test_environment();
    if (!cpu) return 1;
    
    // Allocation manuelle de DS[100] pour le test indirect [CX]
    int *val100 = malloc(sizeof(int));
    *val100 = 1001;
    if (!store(cpu->memory_handler, "DS", 100, val100)) {
        fprintf(stderr, "Erreur : impossible de stocker DS[100]\n");
        return 1;
    }
    
    printf("=== TEST resolve_addressing ===\n");
    
    void *src = NULL;
    void *dest = NULL;
    
    // Test 1: immédiat
    printf("\n-- Test immédiat (\"99\") --> AX\n");
    src = resolve_addressing(cpu, "99");
    dest = resolve_addressing(cpu, "AX");
    handle_MOV(cpu, src, dest);
    printf("AX = %d\n", *(int*)dest);
    
    // Test 2: registre
    printf("\n-- Test registre (\"BX\") --> DX\n");
    src = resolve_addressing(cpu, "BX");
    dest = resolve_addressing(cpu, "DX");
    handle_MOV(cpu, src, dest);
    printf("DX = %d\n", *(int*)dest);
    
    // Test 3: mémoire directe
    printf("\n-- Test mémoire directe (\"[2]\") --> AX\n");
    src = resolve_addressing(cpu, "[2]");
    dest = resolve_addressing(cpu, "AX");
    int *bx = (int *) hashmap_get(cpu->context, "BX");
    handle_MOV(cpu, src, dest);
    printf("AX = %d\n", *(int*)dest);
    
    // Test 4: mémoire indirecte
    printf("\n-- Test mémoire indirecte (\"[CX]\") --> AX\n");
    src = resolve_addressing(cpu, "[CX]");
    dest = resolve_addressing(cpu, "AX");
    handle_MOV(cpu, src, dest);
    printf("AX = %d\n", *(int*)dest);
    
    // Test 5: segment override
    printf("\n-- Test segment override (\"[DS:BX]\") --> AX\n");
    *bx = 3;
    src = resolve_addressing(cpu, "[DS:BX]");
    dest = resolve_addressing(cpu, "AX");
    handle_MOV(cpu, src, dest);
    printf("AX = %d\n", *(int*)dest);
    
    // Test du registre ES
    int *es = (int*) hashmap_get(cpu->context, "ES");
    if (es) {
        printf("\n[TEST] Registre ES initialisé à : %d\n", *es);
    } else {
        printf("\n[TEST] Registre ES non trouvé !\n");
    }
    
    // TEST allocation segment ES
    printf("\n=== TEST allocation segment ES ===\n");
    
    int *ax = (int*) hashmap_get(cpu->context, "AX");
    int *zf = (int*) hashmap_get(cpu->context, "ZF");
    
    *ax = 5;   // Taille du segment ES
    *bx = 0;   // Stratégie First Fit
    
    if (alloc_es_segment(cpu)) {
        printf("Allocation ES réussie : adresse de départ = %d\n", *es);
        printf("Contenu du segment ES :\n");
        for (int i = 0; i < 5; i++) {
            int* val = (int*) load(cpu->memory_handler, "ES", i);
            printf("  ES[%d] = %d\n", i, val ? *val : -999);
        }
    } else {
        printf("Échec de l'allocation du segment ES.\n");
    }
    printf("ZF = %d\n", *zf);  // Devrait être 0 si succès

    printf("\n=== TEST libération segment ES ===\n");

    if (free_es_segment(cpu)) {
        printf("Segment ES libéré avec succès.\n");
    
        int success = 1;
    
        for (int i = 0; i < 5; i++) {
            void* val = load(cpu->memory_handler, "ES", i);
            if (val) {
                printf("  ES[%d] = NON NULL (ERREUR)\n", i);
                success = 0;
            } else {
                printf("  ES[%d] = NULL\n", i);
            }
        }
    
        if (success) {
            printf("Tous les emplacements de ES ont été libérés correctement.\n");
        } else {
            printf("Certaines cases mémoire de ES n'ont pas été libérées correctement.\n");
        }
    
        printf("Registre ES = %d\n", *es);
    } else {
        printf("Échec de la libération du segment ES.\n");
    }
    
    cpu_destroy(cpu);
    return 0;
}
    