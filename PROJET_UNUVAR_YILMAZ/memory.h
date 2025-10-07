#ifndef MEMORY_H
#define MEMORY_H
#include <stdlib.h>
#include "hashmap.h"

// Structure représentant un segment mémoire
typedef struct segment {
    int start;                // Position de début
    int size;                 // Taille du segment
    struct segment* next;     // Pointeur vers le segment suivant
} Segment;

// Structure du gestionnaire de mémoire
typedef struct memoryHandler {
    void** memory;            // Tableau de pointeurs vers la mémoire
    int total_size;           // Taille totale de la mémoire
    Segment* free_list;       // Liste chaînée des segments libres
    HashMap* allocated;       // Table de hachage (nom -> segment alloué)
} MemoryHandler;

// Initialisation de la mémoire
MemoryHandler* memory_init(int size);

// Recherche d’un segment libre contenant [start, start+size)
Segment* find_free_segment(MemoryHandler* handler, int start, int size, Segment** prev);

// Création d’un segment alloué
int create_segment(MemoryHandler* handler, const char* name, int start, int size);

// Suppression d’un segment alloué et fusion avec segments libres
int remove_segment(MemoryHandler* handler, const char* name);

int find_free_address_strategy(MemoryHandler *handler, int size, int strategy);

#endif // MEMORY_H
