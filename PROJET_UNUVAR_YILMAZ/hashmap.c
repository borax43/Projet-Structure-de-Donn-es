#include "hashmap.h"
#include <string.h>
#include <stdio.h>

#ifndef _POSIX_C_SOURCE
char *strdup(const char *s);  // Declare strdup manually if needed
#endif

// Cette fonction utilise l'algorithme de hachage djb2 pour convertir une chaîne en entier
unsigned long simple_hash(const char *str) {
    unsigned long hash = 5381;
    int c;
    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + c; // hash * 33 + c
    }
    return hash % TABLE_SIZE; // Réduction modulo TABLE_SIZE
}

// Alloue une table de hachage et initialise toutes les entrées à NULL
HashMap* hashmap_create() {
    HashMap *map = (HashMap*)malloc(sizeof(HashMap));
    if (!map) return NULL;
    map->size = 0;
    map->table = (HashEntry*)malloc(sizeof(HashEntry) * TABLE_SIZE);
    if (!map->table) {
        free(map);
        return NULL;
    }
    for (int i = 0; i < TABLE_SIZE; i++) {
        map->table[i].key = NULL;
        map->table[i].value = NULL;
    }
    return map;
}

// Cette fonction insère une paire clé-valeur dans la table de hachage en utilisant un sondage linéaire
int hashmap_insert(HashMap *map, const char *key, void *value) {
    unsigned long index = simple_hash(key);
    for (int i = 0; i < TABLE_SIZE; i++) {
        unsigned long try = (index + i) % TABLE_SIZE;
        if (map->table[try].key == NULL || map->table[try].value == TOMBSTONE) {
            map->table[try].key = strdup(key); // copie de la clé
            map->table[try].value = value;
            map->size++;
            return 1;
        } else if (strcmp(map->table[try].key, key) == 0) {
            map->table[try].value = value; // remplacement de la valeur
            return 1;
        }
    }
    return 0; // table pleine
}

// Cette fonction recherche une clé et retourne la valeur associée si elle existe
void* hashmap_get(HashMap *map, const char *key) {
    unsigned long index = simple_hash(key);
    for (int i = 0; i < TABLE_SIZE; i++) {
        unsigned long try = (index + i) % TABLE_SIZE;
        if (map->table[try].key == NULL) return NULL; // clé absente
        if (map->table[try].value != TOMBSTONE && strcmp(map->table[try].key, key) == 0) {
            return map->table[try].value;
        }
    }
    return NULL;
}

// Cette fonction supprime une entrée tout en maintenant la chaîne de sondage
int hashmap_remove(HashMap *map, const char *key) {
    unsigned long index = simple_hash(key);
    for (int i = 0; i < TABLE_SIZE; i++) {
        unsigned long try = (index + i) % TABLE_SIZE;
        if (map->table[try].key == NULL) return 0;
        if (map->table[try].value != TOMBSTONE && strcmp(map->table[try].key, key) == 0) {
            free(map->table[try].key);
            map->table[try].key = NULL;
            map->table[try].value = TOMBSTONE; // marquer comme supprimé
            map->size--;
            return 1;
        }
    }
    return 0;
}

// Cette fonction libère toute la mémoire allouée par la table de hachage
void hashmap_destroy(HashMap *map) {
    for (int i = 0; i < TABLE_SIZE; i++) {
        if (map->table[i].key && map->table[i].value != TOMBSTONE) {
            free(map->table[i].key);
        }
    }
    free(map->table);
    free(map);
}
