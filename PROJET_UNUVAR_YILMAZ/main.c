#include "cpu.h"
#include "addressing.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef _POSIX_C_SOURCE
char *strdup(const char *s);
#endif


#ifndef _POSIX_C_SOURCE
char *strdup(const char *s);  // Declare strdup manually if needed
#endif

CPU* setup_test_environment() {
    // Initialisation du CPU
    CPU *cpu = cpu_init(1024);
    if (!cpu) {
        printf("Erreur : initialisation du CPU échouée.\n");
        return NULL;
    }

    // Réglage des registres : AX, BX, CX, DX
    int *ax = (int *) hashmap_get(cpu->context, "AX");
    int *bx = (int *) hashmap_get(cpu->context, "BX");
    int *cx = (int *) hashmap_get(cpu->context, "CX");
    int *dx = (int *) hashmap_get(cpu->context, "DX");

    *ax = 3;
    *bx = 6;
    *cx = 100;  // CX pointe vers DS[100]
    *dx = 0;

    // Allocation du segment "DS" avec des valeurs de test
    if (!hashmap_get(cpu->memory_handler->allocated, "DS")) {
        create_segment(cpu->memory_handler, "DS", 0, 200);
        for (int i = 0; i < 10; i++) {
            int *val = malloc(sizeof(int));
            *val = i * 10 + 5; // 5, 15, 25, ...
            store(cpu->memory_handler, "DS", i, val);
        }
    }

    printf("Test environment initialized.\n");
    return cpu;
}

int main() {
    CPU *cpu = setup_test_environment();
    if (!cpu) return 1;

    void *src, *dest;

    printf("\n--- Test adressage immédiat ---\n");
    src = immediate_addressing(cpu, "42");
    dest = hashmap_get(cpu->context, "AX");
    handle_MOV(cpu, src, dest);
    printf("AX = %d\n", *(int*)dest);

    printf("\n--- Test adressage registre ---\n");
    src = register_addressing(cpu, "BX");
    dest = hashmap_get(cpu->context, "DX");
    handle_MOV(cpu, src, dest);
    printf("DX = %d\n", *(int*)dest);

    printf("\n--- Test adressage direct mémoire ---\n");
    src = memory_direct_addressing(cpu, "[3]");  // DS[3] = 35
    dest = hashmap_get(cpu->context, "CX");
    handle_MOV(cpu, src, dest);
    printf("CX = %d\n", *(int*)dest);

    printf("\n--- Test adressage indirect par registre ---\n");
    // On met 2 dans CX → [CX] = DS[2] = 25
    *(int*) hashmap_get(cpu->context, "CX") = 2;
    src = register_indirect_addressing(cpu, "[CX]");
    dest = hashmap_get(cpu->context, "AX");
    handle_MOV(cpu, src, dest);
    printf("AX = %d\n", *(int*)dest);

    // Nettoyage
    cpu_destroy(cpu);
    return 0;
}
