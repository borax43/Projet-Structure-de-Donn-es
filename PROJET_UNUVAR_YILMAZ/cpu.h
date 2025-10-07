#ifndef CPU_H
#define CPU_H

#include "memory.h"
#include "parser.h"
#include "hashmap.h"

// Structure représentant le CPU simulé
typedef struct {
    MemoryHandler* memory_handler; // Gestionnaire de mémoire
    HashMap* context;              // Registres (AX, BX, CX, DX, etc.)
    HashMap* constant_pool;        // Pour exercice 5 : valeurs immédiates
} CPU;

// Initialisation du CPU (mémoire + registres)
CPU* cpu_init(int memory_size);

// Libération des ressources allouées par le CPU
void cpu_destroy(CPU *cpu);

// Stocke une donnée dans un segment mémoire donné à une position spécifique
void* store(MemoryHandler *handler, const char *segment_name, int pos, void *data);

// Récupère une donnée depuis un segment mémoire donné à une position spécifique
void* load(MemoryHandler *handler, const char *segment_name, int pos);

// Allocation des variables dans le segment de données (DS)
void allocate_variables(CPU *cpu, Instruction** data_instructions, int data_count);

// Affiche le contenu du segment de données
void print_data_segment(CPU *cpu);

int push_value(CPU *cpu, int value);

int pop_value(CPU *cpu, int *dest);

int alloc_es_segment(CPU *cpu);

int free_es_segment(CPU *cpu);

#endif // CPU_H
