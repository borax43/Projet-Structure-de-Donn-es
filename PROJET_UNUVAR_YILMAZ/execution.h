#ifndef EXECUTION_H
#define EXECUTION_H

#include "cpu.h"
#include "parser.h"
#include "addressing.h"

// Supprime les espaces inutiles en début et fin de chaîne.
char* trim(char* str);


// Remplace les noms de variables ou labels par leur valeur numérique dans une chaîne.
int search_and_replace(char** str, HashMap* values);
 

// Remplace les variables (.DATA) et labels (.CODE) par leurs adresses numériques.
int resolve_constants(ParserResult *result);

// Alloue et initialise le segment "CS" avec les instructions du programme.
void allocate_code_segment(CPU *cpu, Instruction **code_instructions, int code_count);

// Exécute une instruction (MOV, ADD, CMP, JMP, etc.).
int handle_instruction(CPU *cpu, Instruction *instr, void *src, void *dest);

// Résout les opérandes et exécute l'instruction.
int execute_instruction(CPU *cpu, Instruction *instr);

// Récupère l'instruction suivante et incrémente le pointeur IP.
Instruction* fetch_next_instruction(CPU *cpu);


//Lance l'exécution du programme (mode pas à pas ou automatique).
int run_program(CPU *cpu);

#endif // EXECUTION_H
