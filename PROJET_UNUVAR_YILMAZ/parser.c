#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"

#ifndef _POSIX_C_SOURCE
char *strdup(const char *s);  // Declare strdup manually if needed
#endif

#define INITIAL_CAPACITY 16 // Taille initiale des tableaux dynamiques

// Q3.1 - Analyse une ligne de la section .DATA
// Compteur statique d'adresse mémoire pour les variables déclarées dans .DATA
static int memory_address_counter = 0;


// Analyse une ligne de déclaration .DATA (ex: x DW 5,6,7) et remplit une structure Instruction.
// Ajoute également l'adresse de la variable dans le hashmap memory_locations.
// Retourne un pointeur vers une Instruction contenant le nom, le type et les valeurs.
Instruction* parse_data_instruction(const char *line, HashMap *memory_locations) {
    printf("[DEBUG] Analyse DATA: %s\n", line);

    // Allouer la structure Instruction
    Instruction *instr = (Instruction*) malloc(sizeof(Instruction));
    if (!instr) {
        fprintf(stderr, "Erreur : malloc Instruction DATA.\n");
        return NULL;
    }

    // Copier la ligne pour manipulation
    char *copy = strdup(line);
    if (!copy) {
        fprintf(stderr, "Erreur : strdup de la ligne DATA a échoué.\n");
        return NULL;
    }

    // Récupérer le nom de la variable
    char *token = strtok(copy, " ");
    if (!token) {
        fprintf(stderr, "Erreur : pas de nom de variable.\n");
        free(copy);
        return NULL;
    }

    // Nettoyer les retours à la ligne dans le nom
    char *newline = strchr(token, '\n');
    if (newline) *newline = '\0';

    instr->mnemonic = strdup(token);  // nom de la variable

    // Récupérer le type (DW ou DB)
    token = strtok(NULL, " ");
    if (!token) {
        fprintf(stderr, "Erreur : pas de type (DW/DB).\n");
        free(copy);
        return NULL;
    }
    instr->operand1 = strdup(token);  // type de donnée

    // Récupérer les valeurs (ex: "5,6,7")
    token = strtok(NULL, "\n");
    instr->operand2 = token ? strdup(token) : NULL;

    // Compter le nombre de valeurs séparées par des virgules
    int count = 1;
    if (instr->operand2) {
        for (char *p = instr->operand2; *p; p++) {
            if (*p == ',') count++;
        }
    }

    // Ajouter l'adresse dans le hashmap des variables
    hashmap_insert(memory_locations, token = instr->mnemonic, (void*)(long)memory_address_counter);
    memory_address_counter += count;  // mise à jour du compteur mémoire

    free(copy);

    // Affichage de debug
    printf("[DEBUG] Variable %s (%s) = %s @ %d\n",
        instr->mnemonic,
        instr->operand1,
        instr->operand2 ? instr->operand2 : "(null)",
        memory_address_counter - count);

    return instr;
}


/*Instruction* parse_code_instruction(const char *line, HashMap *labels, int code_count) {
    // Alloue la structure Instruction
    Instruction *instr = (Instruction*) malloc(sizeof(Instruction));
    if (!instr) return NULL;
    // Copie modifiable de la ligne
    char *copy = strdup(line);
    char *trimmed = copy;
    // Vérifie si la ligne commence par une étiquette (présence de ':')
    char *colon = strchr(copy, ':');
    if (colon != NULL) {
        // Extraire le label (avant ':')
        *colon = '\0';  // coupe la chaîne
        char *label = strdup(trimmed);
        hashmap_insert(labels, label, (void*)(long)code_count);
        free(label);
        trimmed = colon + 1;
    }
    // Supprime les espaces en début
    while (*trimmed == ' ' || *trimmed == '\t') trimmed++;
    // Analyse l'instruction restante (ex: MOV AX,6)
    char *mnemonic = strtok(trimmed, " \t\n");   // "MOV"
    char *operand1 = strtok(NULL, ",\t \n");     // "AX"
    char *operand2 = strtok(NULL, ",\t \n");     // "6" (facultatif)
    // Stocke dans la structure Instruction
    instr->mnemonic = mnemonic ? strdup(mnemonic) : NULL;
    instr->operand1 = operand1 ? strdup(operand1) : NULL;
    instr->operand2 = operand2 ? strdup(operand2) : NULL;
     // Libère la copie temporaire de la ligne
    free(copy);
    return instr;
}*/


// Analyse une ligne de code du segment .CODE (ex: MOV AX, 1)
// Gère les étiquettes, le mnémonique et jusqu'à deux opérandes.
// Les opérandes contenant des crochets (ex: [ES:AX]) sont traitées correctement sans être cassées.
Instruction* parse_code_instruction(const char *line, HashMap *labels, int code_count) {
     // Allouer la structure Instruction
    Instruction *instr = malloc(sizeof(Instruction));
    if (!instr) return NULL;
    // Copier la ligne pour la manipuler sans altérer l'original
    char *copy = strdup(line);
    char *trimmed = copy;

    // Gérer les labels (si présence de ':', on extrait l'étiquette)
    char *colon = strchr(trimmed, ':');
    if (colon) {
        *colon = '\0';
        hashmap_insert(labels, strdup(trimmed), (void*)(long)code_count);
        trimmed = colon + 1;
    }

    // Supprimer les espaces en début de ligne
    while (*trimmed == ' ' || *trimmed == '\t') trimmed++;

    // Extraire le mnémonique (premier mot avant l'espace)
    char *space = strchr(trimmed, ' ');
    char mnemonic[32] = {0};
    if (space) {
        strncpy(mnemonic, trimmed, space - trimmed);
        mnemonic[space - trimmed] = '\0';
        trimmed = space + 1;
    } else {
        strcpy(mnemonic, trimmed);
        trimmed = NULL;
    }

    instr->mnemonic = strdup(mnemonic); // stocker le mnémonique
    instr->operand1 = NULL;
    instr->operand2 = NULL;

    // Vérifier s’il y a des opérandes à analyser
    if (trimmed && *trimmed) {
        // Supprimer les espaces en début d’opérandes
        while (*trimmed == ' ' || *trimmed == '\t') trimmed++;

        // Trouver la première virgule qui n'est pas dans des crochets
        int bracket = 0;
        char *comma = NULL;
        for (char *p = trimmed; *p; p++) {
            if (*p == '[') bracket++;
            if (*p == ']') bracket--;
            if (*p == ',' && bracket == 0) {
                comma = p;
                break;
            }
        }

        if (comma) {
            *comma = '\0'; // séparer opérande 1
            char *op1 = trimmed;
            char *op2 = comma + 1;

            // Nettoyer opérande 1
            while (*op1 == ' ' || *op1 == '\t') op1++;
            char *end1 = op1 + strlen(op1) - 1;
            while (end1 > op1 && (*end1 == ' ' || *end1 == '\t')) *end1-- = '\0';

            // Nettoyer opérande 2
            while (*op2 == ' ' || *op2 == '\t') op2++;
            char *end2 = op2 + strlen(op2) - 1;
            while (end2 > op2 && (*end2 == ' ' || *end2 == '\t')) *end2-- = '\0';

            instr->operand1 = *op1 ? strdup(op1) : NULL;
            instr->operand2 = *op2 ? strdup(op2) : NULL;
        } else {
            // Pas de virgule : une seule opérande
            char *op1 = trimmed;
            while (*op1 == ' ' || *op1 == '\t') op1++;
            char *end1 = op1 + strlen(op1) - 1;
            while (end1 > op1 && (*end1 == ' ' || *end1 == '\t')) *end1-- = '\0';

            instr->operand1 = *op1 ? strdup(op1) : NULL;
        }
    }
    // Libérer la ligne copiée temporairement
    free(copy);
    return instr;
}

// Fonction de parsing principale.
// Ouvre un fichier d'assemblage contenant les sections .DATA et .CODE,
// et remplit une structure ParserResult contenant les instructions analysées,
// ainsi que les labels et les variables mémoire.
ParserResult* parse(const char *filename) {
    printf("[DEBUG] Ouverture du fichier : %s\n", filename);

    // Ouverture du fichier en lecture
    FILE *file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Erreur : impossible d'ouvrir le fichier '%s'.\n", filename);
        return NULL;
    }
    printf("[DEBUG] Fichier ouvert avec succès.\n");

    // Allocation de la structure principale du résultat
    ParserResult *result = malloc(sizeof(ParserResult));
    if (!result) {
        fprintf(stderr, "Erreur : malloc de ParserResult a échoué.\n");
        fclose(file);
        return NULL;
    }
    // Allocation initiale des tableaux pour .DATA et .CODE
    result->data_instructions = malloc(sizeof(Instruction*) * INITIAL_CAPACITY);
    result->code_instructions = malloc(sizeof(Instruction*) * INITIAL_CAPACITY);
    if (!result->data_instructions || !result->code_instructions) {
        fprintf(stderr, "Erreur : malloc des tableaux d'instructions a échoué.\n");
        fclose(file);
        return NULL;
    }

    result->data_count = 0;
    result->code_count = 0;
    // Création des tables de hachage pour labels et variables
    result->labels = hashmap_create();
    result->memory_locations = hashmap_create();
    if (!result->labels || !result->memory_locations) {
        fprintf(stderr, "Erreur : création des tables labels ou memory_locations a échoué.\n");
        fclose(file);
        return NULL;
    }

    printf("[DEBUG] Structures initialisées avec succès.\n");
    
    int data_capacity = INITIAL_CAPACITY;
    int code_capacity = INITIAL_CAPACITY;
    // État de la section courante
    enum { NONE, DATA, CODE } section = NONE;
    char line[256];

    // Lecture ligne par ligne du fichier source
    while (fgets(line, sizeof(line), file)) {
        // Ignore lignes vides ou commentaires
        if (line[0] == '\0' || line[0] == '\n' || line[0] == ';') continue;

        // Nettoyage du \n
        line[strcspn(line, "\r\n")] = 0;

        // Détecter changement de section
        if (strcmp(line, ".DATA") == 0) {
            section = DATA;
            continue;
        } else if (strcmp(line, ".CODE") == 0) {
            section = CODE;
            continue;
        }
        // Traitement des lignes de la section .DATA
        if (section == DATA) {
            if (result->data_count >= data_capacity) {
                data_capacity *= 2;
                result->data_instructions = realloc(result->data_instructions, sizeof(Instruction*) * data_capacity);
            }

            Instruction *instr = parse_data_instruction(line, result->memory_locations);
            if (!instr) {
                fprintf(stderr, "Erreur : parse_data_instruction a échoué.\n");
                continue;
            }
            result->data_instructions[result->data_count++] = instr;
        }
        // Traitement des lignes de la section .CODE
        if (section == CODE) {
            if (result->code_count >= code_capacity) {
                code_capacity *= 2;
                result->code_instructions = realloc(result->code_instructions, sizeof(Instruction*) * code_capacity);
            }

            Instruction *instr = parse_code_instruction(line, result->labels, result->code_count);
            if (!instr) {
                fprintf(stderr, "Erreur : parse_code_instruction a échoué.\n");
                continue;
            }
            result->code_instructions[result->code_count++] = instr;
        }
    }
    // Fermeture du fichier
    fclose(file);
    printf("[DEBUG] Parsing terminé : %d .DATA, %d .CODE\n", result->data_count, result->code_count);
    return result;
}

// Libère toute la mémoire associée à un ParserResult
void free_parser_result(ParserResult *result) {
    if (!result) return;
    // Libération des instructions .DATA
    for (int i = 0; i < result->data_count; i++) {
        Instruction *instr = result->data_instructions[i];
        if (instr) {
            free(instr->mnemonic);   // Libère le nom de variable
            free(instr->operand1);   // Libère le type (DW, DB)
            free(instr->operand2);   // Libère la valeur (ex: "42" ou "5,6,7")
            free(instr);             // Libère la structure Instruction elle-même
        }
    }
    // Libération des instructions .CODE
    for (int i = 0; i < result->code_count; i++) {
        Instruction *instr = result->code_instructions[i];
        if (instr) {
            free(instr->mnemonic);   // Libère le mnémonique (ex: MOV, ADD)
            free(instr->operand1);   // Libère le 1er opérande (ex: AX)
            free(instr->operand2);   // Libère le 2e opérande (ex: 10)
            free(instr);             // Libère la structure Instruction
        }
    }
    // Libère les tableaux d'instructions
    free(result->data_instructions);
    free(result->code_instructions);
    // Libère les tables de hachage labels et memory_locations
    hashmap_destroy(result->labels);
    hashmap_destroy(result->memory_locations);
    // Libère la structure principale
    free(result);
}