#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "execution.h"
#include "hashmap.h"

#ifndef _POSIX_C_SOURCE
char *strdup(const char *s);  // Declare strdup manually if needed
#endif

//Supprime les espaces en début et fin de chaîne.
char *trim(char *str) {
    while (*str == ' ' || *str == '\t' || *str == '\n' || *str == '\r') str++;

    char *end = str + strlen(str) - 1;
    while (end > str && (*end == ' ' || *end == '\t' || *end == '\n' || *end == '\r')) {
        *end = '\0';
        end--;
    }

    return str;
}


// Remplace toutes les occurrences de variables ou labels par leurs adresses (valeurs) dans une chaîne.
// Exemple : "[x]" devient "[0]" si x → 0 dans la table de hachage.

/*int search_and_replace(char **str, HashMap *values) {
    if (!str || !*str || !values) return 0;

    int replaced = 0;
    char *input = *str;

    for (int i = 0; i < values->size; i++) {
        if (values->table[i].key && values->table[i].value != (void *) -1) {
            char *key = values->table[i].key;
            int value = (int)(long)values->table[i].value;

            char *substr = strstr(input, key);
            if (substr) {
                printf("[DEBUG] Remplacement de \"%s\" par \"%d\" dans \"%s\"\n", key, value, input);

                char replacement[64];
                snprintf(replacement, sizeof(replacement), "%d", value);

                int key_len = strlen(key);
                int repl_len = strlen(replacement);

                char *new_str = (char *) malloc(strlen(input) - key_len + repl_len + 1);
                strncpy(new_str, input, substr - input);
                new_str[substr - input] = '\0';
                strcat(new_str, replacement);
                strcat(new_str, substr + key_len);

                free(input);
                *str = new_str;
                input = new_str;
                replaced = 1;
            }
        }
    }
    if (replaced) {
        char *trimmed = trim(input);
        if (trimmed != input) {
            memmove(input, trimmed, strlen(trimmed) + 1);
        }
    }
    return replaced;
}*/

int search_and_replace(char **str, HashMap *values) {
    if (!str || !*str || !values) return 0;

    int replaced = 0;
    char *input = *str;

    // Trim the input first
    char *trimmed_input = trim(input);

    for (int i = 0; i < values->size; i++) {
        if (values->table[i].key && values->table[i].value != (void *) -1) {
            char *key = values->table[i].key;
            int value = (int)(long)values->table[i].value;

            // 1. Exact match: replace whole string
            if (strcmp(trimmed_input, key) == 0) {
                char replacement[64];
                snprintf(replacement, sizeof(replacement), "%d", value);
                free(*str);
                *str = strdup(replacement);
                printf("[DEBUG] Remplacement exact de \"%s\" par \"%s\"\n", key, replacement);
                return 1;
            }

            // 2. Substring replacement (as in the original version)
            char *substr = strstr(input, key);
            if (substr) {
                printf("[DEBUG] Remplacement partiel de \"%s\" par \"%d\" dans \"%s\"\n", key, value, input);

                char replacement[64];
                snprintf(replacement, sizeof(replacement), "%d", value);

                int key_len = strlen(key);
                int repl_len = strlen(replacement);

                char *new_str = (char *) malloc(strlen(input) - key_len + repl_len + 1);
                strncpy(new_str, input, substr - input);
                new_str[substr - input] = '\0';
                strcat(new_str, replacement);
                strcat(new_str, substr + key_len);

                free(*str);
                *str = new_str;
                input = new_str;
                replaced = 1;
            }
        }
    }

    if (replaced) {
        char *trimmed = trim(*str);
        if (trimmed != *str) {
            memmove(*str, trimmed, strlen(trimmed) + 1);
        }
    }

    return replaced;
}


/**
 * Remplace les noms de labels et de variables par leurs adresses numériques
 * dans les instructions de la section .CODE.
 *
 * Cette fonction parcourt chaque instruction de la section .CODE,
 * et applique search_and_replace() sur les opérandes operand1 et operand2.
 * Elle effectue le remplacement d'abord avec la table des labels,
 * puis avec la table des variables (.DATA).
 */
/*int resolve_constants(ParserResult *result) {
    if (!result) return 0;
    // Parcourt toutes les instructions de la section .CODE
    for (int i = 0; i < result->code_count; i++) {
        Instruction *instr = result->code_instructions[i];
        if (!instr) continue;
        // Remplace les labels et variables dans operand1 (s’il existe)
        if (instr->operand1) {
            search_and_replace(&(instr->operand1), result->labels);             // Remplace les labels (JMP, JZ...)
            search_and_replace(&(instr->operand1), result->memory_locations);   // Remplace les noms de variables
        }
        // Remplace les labels et variables dans operand2 (s’il existe)
        if (instr->operand2) {
            search_and_replace(&(instr->operand2), result->labels);
            search_and_replace(&(instr->operand2), result->memory_locations);
        }
    }
    return 1; // Succès
}*/

/*int resolve_constants(ParserResult *result) {
    if (!result) return 0;

    for (int i = 0; i < result->code_count; i++) {
        Instruction *instr = result->code_instructions[i];
        if (!instr) continue;

        // Remplace les labels ou noms de variables dans operand1
        if (instr->operand1) {
            search_and_replace(&(instr->operand1), result->labels);
            search_and_replace(&(instr->operand1), result->memory_locations);
        }

        // Remplace les labels ou noms de variables dans operand2
        if (instr->operand2) {
            search_and_replace(&(instr->operand2), result->labels);
            search_and_replace(&(instr->operand2), result->memory_locations);
        }
    }

    return 1;
}*/

/*int resolve_constants(ParserResult *result) {
    if (!result) return 0;

    for (int i = 0; i < result->code_count; i++) {
        Instruction *instr = result->code_instructions[i];
        if (!instr) continue;

        // Résolution de operand1
        if (instr->operand1) {
            char *copy = strdup(instr->operand1);
            search_and_replace(&copy, result->labels);
            search_and_replace(&copy, result->memory_locations);
            free(instr->operand1);
            instr->operand1 = strdup(copy);
            free(copy);
        }

        // Résolution de operand2
        if (instr->operand2) {
            char *copy = strdup(instr->operand2);
            search_and_replace(&copy, result->labels);
            search_and_replace(&copy, result->memory_locations);
            free(instr->operand2);
            instr->operand2 = strdup(copy);
            free(copy);
        }
    }

    return 1;
}*/

// Remplace tous les labels et noms de variables dans le programme .CODE par leur adresse numérique réelle.
// Prépare les instructions pour qu’elles soient exécutables par le simulateur CPU.
int resolve_constants(ParserResult *result) {
    if (!result) return 0;

    for (int i = 0; i < result->code_count; i++) {
        Instruction *instr = result->code_instructions[i];
        if (!instr) continue;

        // Résolution operand1
        if (instr->operand1) {
            char *trimmed = strdup(trim(instr->operand1));
            free(instr->operand1);
            instr->operand1 = trimmed;

            search_and_replace(&(instr->operand1), result->labels);
            search_and_replace(&(instr->operand1), result->memory_locations);
        }

        // Résolution operand2
        if (instr->operand2) {      
            char *trimmed = strdup(trim(instr->operand2));
            free(instr->operand2);
            instr->operand2 = trimmed;

            search_and_replace(&(instr->operand2), result->labels);
            search_and_replace(&(instr->operand2), result->memory_locations);
        }
    }

    return 1;
}

// Alloue et initialise le segment de code "CS" pour stocker les instructions du programme.
// Initialise également le registre IP (Instruction Pointer) à 0.
void allocate_code_segment(CPU *cpu, Instruction **code_instructions, int code_count) {
    if (!cpu || !code_instructions || code_count <= 0) return;

    // Vérifie si le segment "CS" a déjà été alloué (pour éviter une double allocation)
    if (hashmap_get(cpu->memory_handler->allocated, "CS")) {
        printf("[DEBUG] Segment CS déjà alloué, annulation.\n");
        return;
    }

    // Création du segment "CS" à partir de l'adresse 0 avec la taille du nombre d'instructions
    if (!create_segment(cpu->memory_handler, "CS", 0, code_count)) {
        fprintf(stderr, "Erreur : impossible d'allouer le segment CS.\n");
        return;
    }

    // Stocke chaque instruction dans le segment de code
    for (int i = 0; i < code_count; i++) {
        store(cpu->memory_handler, "CS", i, code_instructions[i]);
    }

    // Initialise le registre IP (Instruction Pointer) à 0 pour commencer l'exécution
    int *ip = (int *) hashmap_get(cpu->context, "IP");
    if (ip) *ip = 0;
}

// Exécute une instruction machine (MOV, ADD, CMP, etc.) en fonction de son mnémonique.
int handle_instruction(CPU *cpu, Instruction *instr, void *src, void *dest) {
    if (!cpu || !instr || !instr->mnemonic) return 0;

    char *mnemonic = instr->mnemonic;

    // MOV : copie la valeur de src vers dest
    if (strcmp(mnemonic, "MOV") == 0) {
        if (src && dest) {
            *((int*)dest) = *((int*)src);
        }
    }

    // ADD : ajoute la valeur de src à dest (dest += src)
    else if (strcmp(mnemonic, "ADD") == 0) {
        if (src && dest) {
            *((int*)dest) += *((int*)src);
        }
    }

    // CMP : compare dest - src et met à jour les drapeaux ZF (zero flag) et SF (sign flag)
    else if (strcmp(mnemonic, "CMP") == 0) {
        if (src && dest) {
            int result = *((int*)dest) - *((int*)src);
            int *zf = (int*) hashmap_get(cpu->context, "ZF"); // ZF = 1 si résultat == 0
            int *sf = (int*) hashmap_get(cpu->context, "SF"); // SF = 1 si résultat < 0
            if (zf) *zf = (result == 0) ? 1 : 0;
            if (sf) *sf = (result < 0) ? 1 : 0;
        }
    }

    // JMP : saut inconditionnel vers l'adresse (valeur directe dans operand1)
    else if (strcmp(mnemonic, "JMP") == 0 && instr->operand1) {
        int *ip = (int*) hashmap_get(cpu->context, "IP");
        if (ip) *ip = atoi(instr->operand1);
    }

    // JZ : saut conditionnel si le flag ZF vaut 1
    else if (strcmp(mnemonic, "JZ") == 0 && instr->operand1) {
        int *zf = (int*) hashmap_get(cpu->context, "ZF");
        int *ip = (int*) hashmap_get(cpu->context, "IP");
        if (zf && *zf == 1 && ip) {
            *ip = atoi(instr->operand1);
        }
    }

    // JNZ : saut conditionnel si le flag ZF vaut 0
    else if (strcmp(mnemonic, "JNZ") == 0 && instr->operand1) {
        int *zf = (int*) hashmap_get(cpu->context, "ZF");
        int *ip = (int*) hashmap_get(cpu->context, "IP");
        if (zf && *zf == 0 && ip) {
            *ip = atoi(instr->operand1);
        }
    }

    // PUSH : empile la valeur d’un registre (par défaut AX)
    else if (strcmp(mnemonic, "PUSH") == 0) {
        char *reg = instr->operand1 ? instr->operand1 : "AX";
        int *val = (int*) hashmap_get(cpu->context, reg);
        if (!val) {
            fprintf(stderr, "Erreur : registre %s invalide pour PUSH.\n", reg);
            return 0;
        }
        if (push_value(cpu, *val) != 0) {
            fprintf(stderr, "Erreur : PUSH a échoué.\n");
            return 0;
        }
    }

    // POP : dépile une valeur dans un registre (par défaut AX)
    else if (strcmp(mnemonic, "POP") == 0) {
        char *reg = instr->operand1 ? instr->operand1 : "AX";
        int *val = (int*) hashmap_get(cpu->context, reg);
        if (!val) {
            fprintf(stderr, "Erreur : registre %s invalide pour POP.\n", reg);
            return 0;
        }
        if (pop_value(cpu, val) != 0) {
            fprintf(stderr, "Erreur : POP a échoué.\n");
            return 0;
        }
    }

    // HALT : arrête le programme en forçant IP à une valeur très élevée
    else if (strcmp(mnemonic, "HALT") == 0) {
        int *ip = (int*) hashmap_get(cpu->context, "IP");
        if (ip) *ip = 999999;
    }

    // ALLOC : alloue dynamiquement le segment ES
    else if (strcmp(mnemonic, "ALLOC") == 0) {
        alloc_es_segment(cpu);
    }

    // FREE : libère le segment ES
    else if (strcmp(mnemonic, "FREE") == 0) {
        free_es_segment(cpu);
    }
    return 1; // succès
}

// Résout les opérandes d'une instruction et appelle handle_instruction().
int execute_instruction(CPU *cpu, Instruction *instr) {
    if (!cpu || !instr || !instr->mnemonic) return 0;

    void *src = NULL;
    void *dest = NULL;

    // Résout operand1 (souvent la destination sauf pour les sauts)
    if (instr->operand1)
        dest = resolve_addressing(cpu, instr->operand1);
    // Résout operand2 (souvent la source)
    if (instr->operand2)
        src = resolve_addressing(cpu, instr->operand2);
    // Appelle l'exécuteur d'instruction
    return handle_instruction(cpu, instr, src, dest);
}


// Récupère l'instruction pointée par le registre IP dans le segment CS.
// Incrémente ensuite IP pour passer à l'instruction suivante.
Instruction* fetch_next_instruction(CPU *cpu) {
    if (!cpu) return NULL;
    // Lire la valeur de IP
    int *ip = (int*) hashmap_get(cpu->context, "IP");
    if (!ip) return NULL;
    // Charger l'instruction CS[IP]
    Instruction *instr = (Instruction*) load(cpu->memory_handler, "CS", *ip);
    if (!instr) return NULL;
    // Incrémenter IP pour la prochaine exécution
    (*ip)++;
    return instr;
}

// Lance l'exécution du programme stocké dans le segment de code "CS".
// Affiche les registres, permet l'exécution pas-à-pas et s'arrête sur HALT ou erreur.
int run_program(CPU *cpu) {
    if (!cpu) return 0;

    // Affiche l'état initial du CPU
    printf("\n=== État initial du CPU ===\n");
    print_data_segment(cpu); // Affiche le contenu de DS

    // Affichage des registres
    printf("\nRegistres :\n");
    const char* regs[] = {"AX", "BX", "CX", "DX", "IP", "ZF", "SF"};
    for (int i = 0; i < 7; i++) {
        int* val = (int*) hashmap_get(cpu->context, regs[i]);
        if (val) {
            printf("  %s = %d\n", regs[i], *val);
        }
    }

    // Début de l'exécution pas-à-pas
    printf("\n=== Démarrage du programme ===\n");
    printf("Appuyez sur Entrée pour exécuter l'instruction suivante, 'q' pour quitter.\n");

    while (1) {
        // Récupère la prochaine instruction à exécuter (via IP)
        Instruction *instr = fetch_next_instruction(cpu);
        if (!instr) {
            printf("Fin du programme ou erreur de chargement.\n");
            break;
        }
        // Affiche l'instruction à exécuter
        printf("\n>> %s %s%s%s\n",
               instr->mnemonic,
               instr->operand1 ? instr->operand1 : "",
               instr->operand2 ? ", " : "",
               instr->operand2 ? instr->operand2 : "");

        // Pause utilisateur (Entrée pour continuer, 'q' pour quitter)
        printf("[Entrée = continuer, q = quitter] ");
        int c = getchar();
        if (c == 'q' || c == 'Q') {
            printf("Exécution interrompue par l'utilisateur.\n");
            break;
        }
        // Vide les caractères restants jusqu’à la fin de la ligne
        while (c != '\n' && c != EOF) c = getchar();

        // Exécuter l'instruction
        if (!execute_instruction(cpu, instr)) {
            fprintf(stderr, "Erreur lors de l'exécution de l'instruction.\n");
            break;
        }
        // Vérifie si HALT (IP très grand)
        int *ip = (int*) hashmap_get(cpu->context, "IP");
        if (!ip || *ip >= 999999) {
            printf("\nProgramme terminé (HALT).\n");
            break;
        }
    }
    // Affiche l'état final après exécution
    printf("\n=== État final du CPU ===\n");
    print_data_segment(cpu);

    printf("\nRegistres :\n");
    for (int i = 0; i < 7; i++) {
        int* val = (int*) hashmap_get(cpu->context, regs[i]);
        if (val) {
            printf("  %s = %d\n", regs[i], *val);
        }
    }
    return 1;
}










