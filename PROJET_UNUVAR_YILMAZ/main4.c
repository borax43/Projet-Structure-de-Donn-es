#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cpu.h"
#include "parser.h"

#ifndef _POSIX_C_SOURCE
char *strdup(const char *s);
#endif


int main() {
    // Initialisation du CPU avec une mémoire de taille 1024
    CPU* cpu = cpu_init(1024);
    if (!cpu) {
        printf("Erreur lors de l'initialisation du CPU.\n");
        return 1;
    }

    // Création manuelle de trois instructions .DATA
    Instruction* x = malloc(sizeof(Instruction));
    x->mnemonic = strdup("x");
    x->operand1 = strdup("DW");
    x->operand2 = strdup("3");

    Instruction* arr = malloc(sizeof(Instruction));
    arr->mnemonic = strdup("arr");
    arr->operand1 = strdup("DB");
    arr->operand2 = strdup("5,6,7,8");

    Instruction* y = malloc(sizeof(Instruction));
    y->mnemonic = strdup("y");
    y->operand1 = strdup("DB");
    y->operand2 = strdup("10");

    // Tableau simulant la section .DATA
    Instruction* data_instructions[] = {x, arr, y};
    int data_count = 3;

    // Alloue le segment DS et stocke les données
    allocate_variables(cpu, data_instructions, data_count);

    // Affiche le contenu du segment de données
    print_data_segment(cpu);

    // Libération des instructions manuelles
    for (int i = 0; i < data_count; i++) {
        free(data_instructions[i]->mnemonic);
        free(data_instructions[i]->operand1);
        free(data_instructions[i]->operand2);
        free(data_instructions[i]);
    }

    // Destruction du CPU (sans memory_destroy)
    cpu_destroy(cpu);

    return 0;
}
