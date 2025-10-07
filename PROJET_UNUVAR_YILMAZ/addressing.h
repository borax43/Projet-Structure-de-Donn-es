#ifndef ADDRESSING_H
#define ADDRESSING_H

#include "cpu.h"  // Accès à la structure CPU

//Vérifie si une chaîne correspond à une regex.
//Retourne 1 si oui, sinon 0.
int matches(const char *pattern, const char *string);

// Adressage immédiat : retourne un pointeur vers la constante.
void* immediate_addressing(CPU *cpu, const char *operand);

// Adressage registre : retourne un pointeur vers le registre.
void* register_addressing(CPU *cpu, const char *operand);

// Adressage direct mémoire (ex: [5]) dans le segment DS.
void* memory_direct_addressing(CPU *cpu, const char *operand);

// Adressage indirect via un registre (ex: [AX]).
void* register_indirect_addressing(CPU *cpu, const char *operand);

// Détecte le mode d’adressage et retourne le pointeur adapté.
void* resolve_addressing(CPU *cpu, const char *operand);

void handle_MOV(CPU *cpu, void *src, void *dest);

void* segment_override_addressing(CPU* cpu, const char* operand);

#endif // ADDRESSING_H

