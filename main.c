#include <stdio.h>

#include "radix.h"
#include "trie.h"

/* Небольшой сценарий для обычного trie: вставка, поиск, удаление, печать. */
static void demoTrie(void) {
    TrieNode *root = NULL;

    trieInsert(&root, "car");
    trieInsert(&root, "cart");
    trieInsert(&root, "cat");
    trieInsert(&root, "dog");
    trieInsert(&root, "door");

    printf("Classic trie words:\n");
    printTrie(root);
    printf("Search \"car\": %s\n", trieSearch(root, "car") ? "found" : "not found");
    printf("Search \"cap\": %s\n", trieSearch(root, "cap") ? "found" : "not found");

    trieDelete(&root, "cat");
    printf("After deleting \"cat\":\n");
    printTrie(root);

    freeTrie(root);
}

/* Такой же сценарий для radix tree, чтобы сравнить поведение с trie. */
static void demoRadix(void) {
    RadixNode *root = NULL;

    radixInsert(&root, "car");
    radixInsert(&root, "cart");
    radixInsert(&root, "cat");
    radixInsert(&root, "dog");
    radixInsert(&root, "door");

    printf("\nRadix tree words:\n");
    printRadix(root);
    printf("Search \"door\": %s\n", radixSearch(root, "door") ? "found" : "not found");
    printf("Search \"do\": %s\n", radixSearch(root, "do") ? "found" : "not found");

    radixDelete(&root, "dog");
    printf("After deleting \"dog\":\n");
    printRadix(root);

    freeRadix(root);
}

int main(void) {
   
    demoTrie();
    demoRadix();

    return 0;
}
