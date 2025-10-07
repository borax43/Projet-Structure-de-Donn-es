#include <stdio.h>
#include <stdlib.h>
#include "parser.h"

#ifndef _POSIX_C_SOURCE
char *strdup(const char *s);
#endif


void print_labels(HashMap* map) {
    printf("Labels (label -> index):\n");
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
    HashMap* labels = hashmap_create();

    const char* lines[] = {
        "MOV AX,10",
        "loop: ADD BX,20",
        "end: JMP loop",
        "JMP end"
    };

    int code_count = 0;
    for (int i = 0; i < 4; i++) {
        Instruction* instr = parse_code_instruction(lines[i], labels, code_count);
        print_instruction(instr);
        free(instr->mnemonic);
        free(instr->operand1);
        free(instr->operand2);
        free(instr);
        code_count++;
    }

    print_labels(labels);
    hashmap_destroy(labels);
    return 0;
}
