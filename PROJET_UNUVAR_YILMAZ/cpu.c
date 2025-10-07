#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <regex.h>
#include "cpu.h"

#ifndef _POSIX_C_SOURCE
char *strdup(const char *s);  // Declare strdup manually if needed
#endif

// Initialise et configure une structure CPU avec la mémoire, les registres et la pile.
CPU* cpu_init(int memory_size) {
    // Alloue dynamiquement la structure CPU
    CPU* cpu = (CPU*) malloc(sizeof(CPU));
    if (!cpu) return NULL;

    // Initialise le gestionnaire de mémoire
    cpu->memory_handler = memory_init(memory_size);
    if (!cpu->memory_handler) {
        free(cpu);
        return NULL;
    }

    // Crée la table des registres (contexte)
    cpu->context = hashmap_create();
    if (!cpu->context) {
        free(cpu);
        return NULL;
    }

    // Crée la table pour le pool de constantes
    cpu->constant_pool = hashmap_create();
    if (!cpu->constant_pool) {
        hashmap_destroy(cpu->context);
        free(cpu);
        return NULL;
    }

    // Initialise tous les registres (généraux et spéciaux)
    const char* regs[] = {"AX", "BX", "CX", "DX", "IP", "ZF", "SF", "SP", "BP", "ES"};
    for (int i = 0; i < 10; i++) {
        int* value = (int*) malloc(sizeof(int));
        *value = (strcmp(regs[i], "ES") == 0) ? -1 : 0;  // ← ES = -1, les autres = 0
        hashmap_insert(cpu->context, regs[i], value);
    }

    // Alloue le segment de pile "SS" de taille 128
    // On place la pile à la fin de la mémoire (haut de l’espace mémoire)
    int stack_size = 128;
    int stack_base = memory_size - stack_size; // Empilement à la fin de la mémoire

    if (!create_segment(cpu->memory_handler, "SS", stack_base, stack_size)) {
        fprintf(stderr, "Erreur : impossible d'allouer le segment SS.\n");
        cpu_destroy(cpu);
        return NULL;
    }

    // Initialise les registres SP et BP à la base de la pile (sommet de la pile)
    int *sp = (int*) hashmap_get(cpu->context, "SP");
    int *bp = (int*) hashmap_get(cpu->context, "BP");
    
    if (sp) *sp = stack_base + stack_size - 1;  // Sommet = plus grande adresse de SS
    if (bp) *bp = stack_base + stack_size - 1;

    return cpu;
}

// Libère toutes les ressources allouées par le CPU simulé
void cpu_destroy(CPU *cpu) {
    if (!cpu) return;
    // Libération des registres (AX, BX, CX, DX)
    for (int i = 0; i < TABLE_SIZE; i++) {
        // Ignore les tombstones pour ne pas libérer une fausse valeur
        if (cpu->context->table[i].key && cpu->context->table[i].value != TOMBSTONE) {
            free(cpu->context->table[i].value); // Libère l'entier alloué
        }
    }
    // Libère la table de hachage des registres
    hashmap_destroy(cpu->context);
    // Libère la table des constantes immédiates
    hashmap_destroy(cpu->constant_pool);
    // Libère le gestionnaire de mémoire
    free(cpu);
}

// Stocke une donnée dans un segment mémoire à une position donnée.
void* store(MemoryHandler *handler, const char *segment_name, int pos, void *data) {
    if (!handler || !segment_name || !data) return NULL;
    // Récupérer le segment par son nom
    Segment *seg = (Segment*) hashmap_get(handler->allocated, segment_name);
    if (!seg) {
        fprintf(stderr, "Erreur : segment \"%s\" non trouvé.\n", segment_name);
        return NULL;
    }

    // Convertit la position absolue en offset relatif au segment
    int offset = pos - seg->start;

    // Vérifie que la position est dans les limites du segment
    if (offset < 0 || offset >= seg->size) {
        fprintf(stderr, "Erreur : position %d hors limites pour le segment \"%s\" (taille = %d).\n",
                pos, segment_name, seg->size);
        return NULL;
    }
    
    int index = seg->start + offset; // Calcule l'index réel dans la mémoire globale
    handler->memory[index] = data; // Stocke la donnée à l'emplacement mémoire calculé
    return &handler->memory[index]; // Retourne un pointeur vers la case mémoire modifiée
}

// Charge une donnée depuis un segment mémoire à une position donnée.
void* load(MemoryHandler *handler, const char *segment_name, int pos) {
    if (!handler || !segment_name) return NULL;
    // Récupérer le segment alloué à partir de son nom
    Segment *seg = (Segment*) hashmap_get(handler->allocated, segment_name);
    if (!seg) {
        fprintf(stderr, "Erreur : segment \"%s\" non trouvé.\n", segment_name);
        return NULL;
    }

    // Convertit la position absolue en offset relatif au segment
    int offset = pos - seg->start;
    // Vérifie que l'offset est valide dans les limites du segment
    if (offset < 0 || offset >= seg->size) {
        fprintf(stderr, "Erreur : position %d hors limites dans le segment \"%s\" (taille = %d).\n",
                pos, segment_name, seg->size);
        return NULL;
    }

    int index = seg->start + offset; // Calcule l'index réel en mémoire globale
    return handler->memory[index];  // Retourne le contenu mémoire à cette position
}

// Alloue dynamiquement le segment "DS" et remplit les valeurs de la section .DATA
void allocate_variables(CPU *cpu, Instruction** data_instructions, int data_count) {
    if (!cpu || !data_instructions || data_count <= 0) return;

    int total_size = 0;

    // Étape 1 : Calculer le nombre total d'unités mémoire nécessaires
    for (int i = 0; i < data_count; i++) {
        Instruction* instr = data_instructions[i];
        if (!instr || !instr->operand2) continue;
        // Compte le nombre de valeurs dans operand2 (séparées par des virgules)
        int count = 1;
        for (char *p = instr->operand2; *p; p++) {
            if (*p == ',') count++;
        }
        total_size += count;
    }
    // Étape 2 : Créer un segment nommé "DS" de taille suffisante à partir de l'adresse 0
    if (!create_segment(cpu->memory_handler, "DS", 0, total_size)) {
        fprintf(stderr, "Erreur : impossible d'allouer le segment DS.\n");
        return;
    }
    // Étape 3 : Remplir le segment "DS" avec les valeurs déclarées dans .DATA
    int current_pos = 0;
    for (int i = 0; i < data_count; i++) {
        Instruction* instr = data_instructions[i];
        if (!instr || !instr->operand2) continue;
        // On duplique operand2 pour pouvoir la découper sans modifier l’original
        char *values = strdup(instr->operand2);
        char *token = strtok(values, ",");
        // Pour chaque valeur trouvée, on l’insère en mémoire
        while (token) {
            int *val = malloc(sizeof(int));        // Alloue un entier
            *val = atoi(token);                    // Convertit la chaîne en entier
            store(cpu->memory_handler, "DS", current_pos, val);  // Stocke dans la mémoire
            current_pos++;
            token = strtok(NULL, ",");             // Passe à la valeur suivante
        }
        free(values); // Nettoie la copie temporaire
    }
}

// Affiche le contenu du segment de données "DS"
void print_data_segment(CPU *cpu) {
    if (!cpu || !cpu->memory_handler) return;
    // Récupère le segment alloué nommé "DS"
    Segment* ds = (Segment*) hashmap_get(cpu->memory_handler->allocated, "DS");
    if (!ds) {
        printf("Aucun segment de données (DS) trouvé.\n");
        return;
    }
    printf("Contenu du segment DS [%d → %d] :\n", ds->start, ds->start + ds->size - 1);
    // Parcours et affiche les valeurs
    for (int i = 0; i < ds->size; i++) {
        int index = ds->start + i;
        void* ptr = cpu->memory_handler->memory[index];
        if (ptr) {
            int val = *(int*)ptr;
            printf("  DS[%d] = %d\n", i, val); // Affiche l'offset dans DS
        } else {
            printf("  DS[%d] = NULL\n", i);
        }
    }
}

// Empile une valeur entière dans le segment de pile "SS".
int push_value(CPU *cpu, int value) {
    if (!cpu) return -1;
    // Récupère le pointeur de pile (SP)
    int *sp = (int*) hashmap_get(cpu->context, "SP");
    if (!sp) return -1;

    // Récupère les informations du segment SS
    Segment *ss = (Segment*) hashmap_get(cpu->memory_handler->allocated, "SS");
    if (!ss) return -1;

    // Vérifie si la pile est pleine (débordement vers le bas)
    if (*sp < ss->start) {
        fprintf(stderr, "Erreur : stack overflow.\n");
        return -1;
    }
    // Alloue et initialise la valeur à empiler
    int *val = malloc(sizeof(int));
    if (!val) return -1;
    *val = value;

    // Stocke la valeur à l'adresse pointée par SP dans le segment "SS"
    if (!store(cpu->memory_handler, "SS", *sp, val)) {
        fprintf(stderr, "Erreur : échec du stockage dans la pile.\n");
        free(val);
        return -1;
    }
    (*sp)--; // Mise à jour du pointeur de pile
    return 0;
}

// Dépile une valeur depuis le segment de pile "SS" et la stocke dans une variable.
int pop_value(CPU *cpu, int *dest) {
    if (!cpu || !dest) return -1;
    // Récupère le registre SP (Stack Pointer)
    int *sp = (int*) hashmap_get(cpu->context, "SP");
    if (!sp) return -1;
    // Récupère le segment de pile "SS"
    Segment *ss = (Segment*) hashmap_get(cpu->memory_handler->allocated, "SS");
    if (!ss) return -1;

    // Vérifie si la pile est vide (aucune valeur à dépiler)
    if (*sp >= ss->start + ss->size - 1) {
        fprintf(stderr, "Erreur : stack underflow.\n");
        return -1;
    }

    (*sp)++; // Incrémente SP pour accéder à la dernière valeur empilée
    void *ptr = load(cpu->memory_handler, "SS", *sp); // Lit la valeur stockée à l'adresse pointée par SP
    if (!ptr) {
        fprintf(stderr, "Erreur : lecture invalide depuis la pile.\n");
        return -1;
    }
    // Récupère la valeur et la stocke dans la variable de destination
    *dest = *((int*) ptr);
    return 0;
}

// Alloue dynamiquement un segment mémoire "ES" selon la stratégie d'allocation spécifiée.
int alloc_es_segment(CPU *cpu) {
    if (!cpu) return 0;

    // Récupère les registres nécessaires
    int* ax = (int*) hashmap_get(cpu->context, "AX");
    int* bx = (int*) hashmap_get(cpu->context, "BX");
    int* zf = (int*) hashmap_get(cpu->context, "ZF");
    int* es = (int*) hashmap_get(cpu->context, "ES");

    // Vérifie la présence des registres
    if (!ax || !bx || !zf || !es) {
        fprintf(stderr, "Erreur : registres manquants.\n");
        return 0;
    }

    int size = *ax; // taille à allouer
    int strategy = *bx; // stratégie d'allocation

    printf("[DEBUG] alloc_es_segment → taille demandée = %d, stratégie = %d\n", size, strategy);

    // Recherche une adresse libre selon la stratégie
    int address = find_free_address_strategy(cpu->memory_handler, size, strategy);
    if (address == -1) {
        printf("[DEBUG] Aucune adresse trouvée pour l’allocation.\n");
        *zf = 1;
        return 0;
    }
    // Crée le segment ES à l'adresse trouvée
    if (!create_segment(cpu->memory_handler, "ES", address, size)) {
        printf("[DEBUG] Échec lors de create_segment(\"ES\")\n");
        *zf = 1;
        return 0;
    }

    printf("[DEBUG] Segment ES alloué à l’adresse %d (taille = %d)\n", address, size);
    // Initialise les cases mémoire du segment avec des zéros
    for (int i = 0; i < size; i++) {
        int* zero = malloc(sizeof(int));
        *zero = 0;
        store(cpu->memory_handler, "ES", i, zero);
    }

    *es = address; // Met à jour le registre ES avec l'adresse du segment
    *zf = 0; // Indique le succès (ZF = 0)
    return 1;
}

// Libère le segment mémoire "ES" (extra segment) s'il existe.
int free_es_segment(CPU *cpu) {
    if (!cpu) return 0;
    // Récupère le registre ES
    int* es_reg = (int*) hashmap_get(cpu->context, "ES");
    if (!es_reg || *es_reg == -1) {
        fprintf(stderr, "Aucun segment ES à libérer.\n");
        return 0;
    }

    // Récupère le segment "ES" depuis les segments alloués
    Segment* seg = (Segment*) hashmap_get(cpu->memory_handler->allocated, "ES");
    if (!seg) {
        fprintf(stderr, "Segment ES introuvable dans allocated.\n");
        return 0;
    }

    // Libère chaque case mémoire allouée
    for (int i = 0; i < seg->size; i++) {
        int index = seg->start + i;
        void* ptr = cpu->memory_handler->memory[index];
        if (ptr) {
            free(ptr); // Libère la donnée allouée
            cpu->memory_handler->memory[index] = NULL; // Nettoie l'emplacement mémoire
        }
    }

    // Supprime le segment ES de la table des segments alloués
    hashmap_remove(cpu->memory_handler->allocated, "ES");
    remove_segment(cpu->memory_handler, "ES");
    // Réinitialise le registre ES
    *es_reg = -1;
    return 1;
}
