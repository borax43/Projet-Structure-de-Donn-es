#include <stdio.h>
#include <stdlib.h>
#include "parser.h"

#ifndef _POSIX_C_SOURCE
char *strdup(const char *s);
#endif


void print_instruction(const Instruction* instr) {
    if (!instr) return;
    printf("  [%s] [%s] [%s]\n",
        instr->mnemonic ? instr->mnemonic : "NULL",
        instr->operand1 ? instr->operand1 : "NULL",
        instr->operand2 ? instr->operand2 : "NULL");
}

void print_hashmap(HashMap* map, const char* label) {
    printf("%s:\n", label);
    for (int i = 0; i < TABLE_SIZE; i++) {
        if (map->table[i].key && map->table[i].value != TOMBSTONE) {
            printf("  %s -> %ld\n", map->table[i].key, (long) map->table[i].value);
        }
    }
}

int main() {
    ParserResult* result = parse("exemple.asm");
    if (!result) {
        printf("Erreur : impossible de parser le fichier.\n");
        return 1;
    }

    printf("=== .DATA ===\n");
    for (int i = 0; i < result->data_count; i++) {
        print_instruction(result->data_instructions[i]);
    }

    printf("\n=== .CODE ===\n");
    for (int i = 0; i < result->code_count; i++) {
        print_instruction(result->code_instructions[i]);
    }

    printf("\n=== LABELS ===\n");
    print_hashmap(result->labels, "Labels");

    printf("\n=== MEMORY LOCATIONS ===\n");
    print_hashmap(result->memory_locations, "Variables");

    // Libération mémoire (Q3.5)
    free_parser_result(result);

    return 0;
}
