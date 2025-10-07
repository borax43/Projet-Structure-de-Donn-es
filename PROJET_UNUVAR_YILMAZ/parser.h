#ifndef PARSER_H
#define PARSER_H

#include "hashmap.h"

// Structure représentant une instruction (dans .DATA ou .CODE)
typedef struct {
    char *mnemonic;   // Nom de l'instruction ou nom de variable
    char *operand1;   // Premier opérande ou type (DW, DB, etc.)
    char *operand2;   // Second opérande ou valeur initiale
} Instruction;

// Structure contenant le résultat complet du parsing
typedef struct {
    Instruction **data_instructions;  // Tableau des instructions de la section .DATA
    int data_count;                   // Nombre d'instructions dans .DATA
    Instruction **code_instructions;  // Tableau des instructions de la section .CODE
    int code_count;                   // Nombre d'instructions dans .CODE
    HashMap *labels;                 // Labels -> index d'instruction
    HashMap *memory_locations;      // Variables -> adresses mémoire
} ParserResult;

// Analyse une ligne de la section .DATA
Instruction *parse_data_instruction(const char *line, HashMap *memory_locations);

// Analyse une ligne de la section .CODE
Instruction *parse_code_instruction(const char *line, HashMap *labels, int code_count);

// Analyse un fichier assembleur complet (.DATA et .CODE)
ParserResult *parse(const char *filename);

// Libère les ressources du résultat du parsing
void free_parser_result(ParserResult *result);

#endif // PARSER_H
