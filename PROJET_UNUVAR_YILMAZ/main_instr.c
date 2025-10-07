#include <stdio.h>
#include <stdlib.h>
#include "parser.h"

#ifndef _POSIX_C_SOURCE
char *strdup(const char *s);
#endif


void print_memory_locations(HashMap* map) {
    printf("Memory Locations:\n");
    for (int i = 0; i < TABLE_SIZE; i++) {
        if (map->table[i].key && map->table[i].value != TOMBSTONE) {
            printf("  %s -> %ld\n", map->table[i].key, (long) map->table[i].value);
        }
    }
}

void print_instruction(Instruction* instr) {
    printf("Instruction: [%s] [%s] [%s]\n",
           instr->mnemonic ? instr->mnemonic : "NULL",
           instr->operand1 ? instr->operand1 : "NULL",
           instr->operand2 ? instr->operand2 : "NULL");
}

int main() {
    HashMap* memory_locations = hashmap_create();

    // Test lines simulating .DATA section
    const char* lines[] = {
        "X DW 3",
        "Y DB 4",
        "arr DB 5,6,7,8",
        "z DB 9"
    };

    int n = sizeof(lines) / sizeof(lines[0]);
    for (int i = 0; i < n; i++) {
        Instruction* instr = parse_data_instruction(lines[i], memory_locations);
        print_instruction(instr);
        free(instr->mnemonic);
        free(instr->operand1);
        free(instr->operand2);
        free(instr);
    }

    print_memory_locations(memory_locations);
    hashmap_destroy(memory_locations);
    return 0;
}
