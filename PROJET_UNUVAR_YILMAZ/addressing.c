#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <regex.h>
#include "addressing.h"

#ifndef _POSIX_C_SOURCE
char *strdup(const char *s);  // Declare strdup manually if needed
#endif


//Vérifie si une chaîne string correspond à l'expression régulière `pattern`.
//Retourne 1 si la correspondance est trouvée, sinon 0.
 int matches(const char *pattern, const char *string) {
    regex_t regex;
    int result = regcomp(&regex, pattern, REG_EXTENDED);
    if (result) {
        fprintf(stderr, "Regex compilation failed for pattern: %s\n", pattern);
        return 0;
    }
    result = regexec(&regex, string, 0, NULL, 0);
    regfree(&regex);
    return result == 0;
}

// Gère l'adressage immédiat.
// Si l'opérande est un entier, retourne un pointeur vers sa valeur stockée dans le pool.
void* immediate_addressing(CPU *cpu, const char *operand) {
    if (!cpu || !operand) return NULL;
    // Expression régulière pour un entier (positif ou négatif)
    const char *pattern = "^-?[0-9]+$";
    if (!matches(pattern, operand)) return NULL;
    // Recherche dans le constant_pool
    void *existing = hashmap_get(cpu->constant_pool, operand);
    if (existing) return existing;
    // Sinon, alloue un nouvel entier
    int *value = malloc(sizeof(int));
    if (!value) return NULL;
    *value = atoi(operand);
    // Insère dans le pool de constantes
    hashmap_insert(cpu->constant_pool, operand, value);
    return value;
}

// Réalise un adressage direct à un registre (AX, BX, CX, DX).
// Vérifie que l'opérande est bien un nom de registre valide.
void* register_addressing(CPU *cpu, const char *operand) {
    if (!cpu || !operand) return NULL;
    // Vérifie si l'opérande correspond à un registre
    const char *pattern = "^(AX|BX|CX|DX)$";
    if (!matches(pattern, operand)) return NULL;
    // Cherche le registre dans le contexte CPU
    void *value = hashmap_get(cpu->context, operand);
    return value; // Peut être NULL si le registre n’existe pas (ce qui ne devrait pas arriver ici)
}

// Réalise un adressage mémoire direct basé sur un entier dans le segment de données "DS".
// Syntaxe attendue de l’opérande : [entier] 
void* memory_direct_addressing(CPU *cpu, const char *operand) {
    if (!cpu || !operand) return NULL;
    // Vérifie si l'opérande correspond à [entier]
    const char *pattern = "^\\[-?[0-9]+\\]$";
    if (!matches(pattern, operand)) return NULL;
    // Extraction du nombre entre crochets
    int pos = atoi(operand + 1); // Ignore le premier caractère '['
    return load(cpu->memory_handler, "DS", pos); // Lit la mémoire à l’adresse DS[pos]
}

// Réalise un adressage mémoire indirect à partir d’un registre (ex: [AX], [BX], etc.).
// Le registre contient une adresse (offset) dans le segment de données "DS".
void* register_indirect_addressing(CPU *cpu, const char *operand) {
    if (!cpu || !operand) return NULL;
    // Vérifie si l'opérande correspond au format [AX], [BX], etc.
    const char *pattern = "^\\[(AX|BX|CX|DX)\\]$";
    if (!matches(pattern, operand)) return NULL;
    // Extrait le nom du registre sans les crochets
    char reg[4]; 
    strncpy(reg, operand + 1, 2); // ignore le '[' et copie "AX"

    // Récupère la valeur du registre, qui contient une adresse mémoire
    int *address_ptr = (int*) hashmap_get(cpu->context, reg);
    if (!address_ptr) return NULL;

    // Charge la valeur à l'adresse pointée dans le segment DS
    return load(cpu->memory_handler, "DS", *address_ptr);
}

// Implémente l'instruction MOV : copie la valeur de la source vers la destination.
void handle_MOV(CPU *cpu, void *src, void *dest) {
    if (!src || !dest) {
        fprintf(stderr, "Erreur MOV : pointeur source ou destination NULL.\n");
        return;
    }
    int value = *((int*)src);   // Lecture de la source
    *((int*)dest) = value;      // Écriture dans la destination
}

// Résout l'adressage d'un opérande en tentant successivement plusieurs modes d'accès.
void* resolve_addressing(CPU *cpu, const char *operand) {
    if (!cpu || !operand) return NULL;

    void *result = NULL;

    // 1. Adressage immédiat (ex: "42")
    result = immediate_addressing(cpu, operand);
    if (result) return result;

    // 2. Adressage direct par registre (ex: "AX")
    result = register_addressing(cpu, operand);
    if (result) return result;

    // 3. Adressage mémoire direct (ex: "[5]")
    result = memory_direct_addressing(cpu, operand);
    if (result) return result;

    // 4. Adressage mémoire indirect via registre (ex: "[CX]")
    result = register_indirect_addressing(cpu, operand);
    if (result) return result;

    // 5. Adressage avec préfixe de segment explicite (ex: "[ES:AX]")
    result = segment_override_addressing(cpu, operand);
    if (result) return result;

    // Aucun mode reconnu -> erreur
    fprintf(stderr, "Erreur : operand '%s' non reconnu.\n", operand);
    return NULL;
}

// Réalise un adressage mémoire avec préfixe de segment explicite (ex: [ES:AX]).
// Permet d'accéder à une adresse relative dans un segment autre que DS.
void* segment_override_addressing(CPU* cpu, const char* operand) {
    if (!cpu || !operand) return NULL;
    
    // Expression régulière pour le format [SEG:REG] (DS, CS, SS, ES avec AX, BX, CX, DX)
    const char* pattern = "^\\[(DS|CS|SS|ES):(AX|BX|CX|DX)\\]$";
    if (!matches(pattern, operand)) {
        return NULL; // Format invalide
    }

    // Extraction des noms du segment et du registre
    char segment[3]; // ex: "ES"
    char reg[3];     // ex: "AX"
    sscanf(operand, "[%2[^:]:%2[^]]]", segment, reg); // extrait les noms sans crochets

    // Récupère la valeur du registre (offset dans le segment)
    int* address_ptr = (int*) hashmap_get(cpu->context, reg);
    if (!address_ptr) return NULL;

    // Lit la valeur stockée à l'adresse segment[offset]
    return load(cpu->memory_handler, segment, *address_ptr);
}




