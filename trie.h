#ifndef TRIE_RADIX_TRIE_H
#define TRIE_RADIX_TRIE_H
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#define NUM_CHARS 256

/* Узел обычного trie: один переход соответствует одному байту строки. */
typedef struct TrieNode {
    struct TrieNode *children[NUM_CHARS];
    /* true, если путь до этого узла является отдельным словом. */
    bool term;
}TrieNode;


TrieNode* createTrieNode(void);

/* Возвращает false, если строка уже была в дереве или вход некорректен. */
bool trieInsert(TrieNode **root, const char * string);
void printTrieRec(TrieNode* node, unsigned char * prefix, int length);
void printTrie(TrieNode* node);

/* Ищет только полную строку. Префикс без term не считается найденным. */
bool trieSearch(TrieNode *node, const char * string);
bool trieDelete(TrieNode **root, const char * string);

/* Старое имя функции оставлено как алиас для совместимости. */
bool trieDeleteStr(TrieNode **root, const char * string);
void freeTrie(TrieNode *node);

#endif //TRIE_RADIX_TRIE_H
