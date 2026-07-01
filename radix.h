#ifndef TRIE_RADIX_RADIX_H
#define TRIE_RADIX_RADIX_H

#include <stdbool.h>

#define RADIX_NUM_CHARS 256

/* Узел radix tree: label хранит сразу несколько символов одного ребра. */
typedef struct RadixNode {
    char *label;
    struct RadixNode *children[RADIX_NUM_CHARS];
    /* true, если накопленный путь до этого узла является отдельным словом. */
    bool term;
} RadixNode;

RadixNode *createRadixNode(const char *label);

/* Вставляет строку и при необходимости делит существующее ребро. */
bool radixInsert(RadixNode **root, const char *string);

/* Ищет только полное совпадение строки, не просто существующий префикс. */
bool radixSearch(RadixNode *root, const char *string);

/* Удаляет строку и сжимает дерево обратно, если появились лишние узлы. */
bool radixDelete(RadixNode **root, const char *string);
void printRadix(RadixNode *root);
void freeRadix(RadixNode *root);

#endif //TRIE_RADIX_RADIX_H
