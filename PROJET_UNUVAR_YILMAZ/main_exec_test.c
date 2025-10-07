#include "cpu.h"
#include "parser.h"
#include "execution.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <regex.h>
#include "addressing.h"

#ifndef _POSIX_C_SOURCE
char *strdup(const char *s);
#endif


#ifndef _POSIX_C_SOURCE
char *strdup(const char *s);  // Declare strdup manually if needed
#endif

int main() {
    printf("[DEBUG] Parsing big_program.txt...\n");
    ParserResult *res = parse("big_program.txt");
    if (!res) {
        fprintf(stderr, "Erreur de parsing : fichier introuvable ou mal formé.\n");
        return 1;
    }
    printf("[DEBUG] Parsing OK.\n");

    printf("[DEBUG] Initialisation du CPU...\n");
    CPU *cpu = cpu_init(1024);
    if (!cpu) {
        fprintf(stderr, "Erreur d'initialisation du CPU.\n");
        return 1;
    }
    printf("[DEBUG] CPU initialisé.\n");

    printf("[DEBUG] Allocation des variables (.DATA → DS)...\n");
    allocate_variables(cpu, res->data_instructions, res->data_count);
    printf("[DEBUG] Variables allouées.\n");

    printf("\n[DEBUG] Contenu du hashmap memory_locations:\n");
    for (int i = 0; i < res->memory_locations->size; i++) {
        if (res->memory_locations->table[i].key != NULL) {
            printf("  [%d] \"%s\" → %ld\n", i,
                res->memory_locations->table[i].key,
                (long)res->memory_locations->table[i].value);
        }
    }

    printf("[DEBUG] Résolution des constantes (labels + variables)...\n");
    if (!resolve_constants(res)) {
        fprintf(stderr, "Erreur lors de la résolution des constantes.\n");
        return 1;
    }
    printf("[DEBUG] Constantes résolues.\n");

    // Add this to inspect operands after constant resolution
    printf("\n[DEBUG] Instructions après resolve_constants:\n");
    for (int i = 0; i < res->code_count; i++) {
        Instruction *instr = res->code_instructions[i];
        printf("  %s %s%s%s\n",
               instr->mnemonic,
               instr->operand1 ? instr->operand1 : "",
               instr->operand2 ? ", " : "",
               instr->operand2 ? instr->operand2 : "");
    }
    
    printf("[DEBUG] Allocation du segment de code (.CODE → CS)...\n");
    allocate_code_segment(cpu, res->code_instructions, res->code_count);
    printf("[DEBUG] Segment de code alloué.\n");

    printf("\n[DEBUG] Lancement du programme (mode pas-à-pas)...\n");
    run_program(cpu);

    printf("[DEBUG] Nettoyage de la mémoire...\n");
    free_parser_result(res);
    cpu_destroy(cpu);
    printf("[DEBUG] Fin du programme.\n");

    return 0;
}
