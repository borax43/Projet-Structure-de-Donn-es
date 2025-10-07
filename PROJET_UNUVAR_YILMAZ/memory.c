#include "memory.h"
#include <stdio.h>
#include <string.h>

#ifndef _POSIX_C_SOURCE
char *strdup(const char *s);  // Declare strdup manually if needed
#endif

// Q2.1 - Initialise le gestionnaire de mémoire
MemoryHandler* memory_init(int size) {
    // Alloue la structure MemoryHandler
    MemoryHandler* handler = (MemoryHandler*) malloc(sizeof(MemoryHandler));
    if (!handler) return NULL;
    // Alloue le tableau de pointeurs vers la mémoire
    handler->memory = (void**) malloc(sizeof(void*) * size);
    if (!handler->memory) {
        free(handler);
        return NULL;
    }
    // Initialise chaque case mémoire à NULL
    for (int i = 0; i < size; i++) {
        handler->memory[i] = NULL;
    }
    // Crée un segment libre unique couvrant toute la mémoire
    Segment* initial_segment = (Segment*) malloc(sizeof(Segment));
    if (!initial_segment) {
        free(handler->memory);
        free(handler);
        return NULL;
    }
    initial_segment->start = 0;          // Début à l'adresse 0
    initial_segment->size = size;        // Taille égale à la mémoire totale
    initial_segment->next = NULL;        // Pas d'autre segment pour l'instant
    handler->free_list = initial_segment;
    // Initialise la table de hachage des segments alloués
    handler->allocated = hashmap_create();
    if (!handler->allocated) {
        free(initial_segment);
        free(handler->memory);
        free(handler);
        return NULL;
    }
    handler->total_size = size; // Enregistre la taille totale
    return handler;             // Retourne le gestionnaire de mémoire initialisé
}

// Q2.2 - Recherche d’un segment libre contenant [start, start + size)
Segment* find_free_segment(MemoryHandler* handler, int start, int size, Segment** prev) {
    Segment* current = handler->free_list;
    Segment* previous = NULL;
    // Parcours de la liste des segments libres
    while (current != NULL) {
        int seg_start = current->start;
        int seg_end = current->start + current->size;
        // Vérifie si le segment courant peut contenir l'intervalle demandé
        if (seg_start <= start && seg_end >= (start + size)) {
            // Si on veut récupérer le segment précédent, on le stocke dans prev
            if (prev != NULL) {
                *prev = previous;
            }
            return current; // Segment trouvé
        }
        // Avancer dans la liste
        previous = current;
        current = current->next;
    }
    // Aucun segment trouvé
    return NULL;
}

// Q2.3 - Crée un segment alloué et met à jour la free_list et la table de hachage
int create_segment(MemoryHandler *handler, const char *name, int start, int size) {
    if (!handler || !name || size <= 0) return 0;

    // Vérifie si le segment dépasse la mémoire allouée
    if (start + size > handler->total_size) {
        fprintf(stderr, "[DEBUG] create_segment: dépassement de mémoire (start = %d, size = %d, total = %d, handler->total_size = %d)\n",
                start, size, start + size, handler->total_size);
        return 0;
    }

    // Vérifie si un segment avec ce nom existe déjà
    if (hashmap_get(handler->allocated, name)) {
        fprintf(stderr, "[DEBUG] create_segment: le segment \"%s\" existe déjà.\n", name);
        return 0;
    }

    // Alloue et enregistre le segment
    Segment *seg = (Segment*) malloc(sizeof(Segment));
    if (!seg) {
        fprintf(stderr, "Erreur : malloc du segment \"%s\" a échoué.\n", name);
        return 0;
    }
    seg->start = start;
    seg->size = size;

    hashmap_insert(handler->allocated, name, seg);

    printf("[DEBUG] Segment \"%s\" créé : start = %d, size = %d\n", name, start, size);
    return 1;
}


// Q2.4 - Libère un segment alloué et fusionne avec les segments libres adjacents
int remove_segment(MemoryHandler *handler, const char *name) {
    // Étape 1 : récupérer le segment alloué
    Segment* seg = (Segment*) hashmap_get(handler->allocated, name);
    if (!seg) return 0;
    // Étape 2 : le supprimer de la table de hachage
    hashmap_remove(handler->allocated, name);
    // Étape 3 : insertion ordonnée dans la free_list
    Segment* prev = NULL;
    Segment* current = handler->free_list;
    // Trouver la position correcte dans la liste (ordre croissant de start)
    while (current && current->start < seg->start) {
        prev = current;
        current = current->next;
    }
    // Fusion avec segment précédent si adjacent
    if (prev && (prev->start + prev->size == seg->start)) {
        prev->size += seg->size;
        free(seg);
        seg = prev;
    } else {
        seg->next = current;
        if (prev) prev->next = seg;
        else handler->free_list = seg;
    }
    // Fusion avec le segment suivant si adjacent
    if (current && (seg->start + seg->size == current->start)) {
        seg->size += current->size;
        seg->next = current->next;
        free(current);
    }
    return 1; // Succès
}

// Recherche une adresse libre dans la liste des segments libres selon la stratégie donnée.
int find_free_address_strategy(MemoryHandler *handler, int size, int strategy) {
    if (!handler || size <= 0) return -1;

    Segment *current = handler->free_list;
    Segment *chosen = NULL;

    while (current) {
        if (current->size >= size) {
            if (strategy == 0) {
                // First Fit : on retourne le premier immédiatement
                return current->start;
            } else if (strategy == 1) {
                // Best Fit : chercher le plus petit suffisant
                if (!chosen || current->size < chosen->size) {
                    chosen = current;
                }
            } else if (strategy == 2) {
                // Worst Fit : chercher le plus grand
                if (!chosen || current->size > chosen->size) {
                    chosen = current;
                }
            }
        }
        current = current->next;
    }
    // Si on a trouvé un segment convenable (pour Best/Worst Fit)
    if (chosen) {
        return chosen->start;
    }
    // Aucun segment trouvé
    return -1;
}

