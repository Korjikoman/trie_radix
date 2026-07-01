#include "radix.h"
#include "trie.h"

#include <stdio.h>
#include <string.h>

static int tests_run = 0;
static int tests_failed = 0;

/* Минимальные assert-макросы, чтобы не тащить тестовый фреймворк. */
#define EXPECT_TRUE(expression) do { \
    tests_run++; \
    if (!(expression)) { \
        tests_failed++; \
        printf("FAIL %s:%d expected true: %s\n", __FILE__, __LINE__, #expression); \
    } \
} while (0)

#define EXPECT_FALSE(expression) do { \
    tests_run++; \
    if (expression) { \
        tests_failed++; \
        printf("FAIL %s:%d expected false: %s\n", __FILE__, __LINE__, #expression); \
    } \
} while (0)

#define EXPECT_STR_EQ(left, right) do { \
    tests_run++; \
    if (strcmp((left), (right)) != 0) { \
        tests_failed++; \
        printf("FAIL %s:%d expected \"%s\", got \"%s\"\n", __FILE__, __LINE__, (right), (left)); \
    } \
} while (0)

static void test_trie_insert_search_delete(void) {
    TrieNode *root = NULL;

    EXPECT_TRUE(trieInsert(&root, "car"));
    EXPECT_TRUE(trieInsert(&root, "cart"));
    EXPECT_TRUE(trieInsert(&root, "cat"));
    EXPECT_TRUE(trieInsert(&root, "dog"));
    EXPECT_TRUE(trieInsert(&root, ""));
    EXPECT_FALSE(trieInsert(&root, "car"));

    EXPECT_TRUE(trieSearch(root, "car"));
    EXPECT_TRUE(trieSearch(root, "cart"));
    EXPECT_TRUE(trieSearch(root, "cat"));
    EXPECT_TRUE(trieSearch(root, "dog"));
    EXPECT_TRUE(trieSearch(root, ""));
    EXPECT_FALSE(trieSearch(root, "ca"));
    EXPECT_FALSE(trieSearch(root, "do"));
    EXPECT_FALSE(trieSearch(root, "cow"));

    EXPECT_TRUE(trieDelete(&root, "cat"));
    EXPECT_FALSE(trieSearch(root, "cat"));
    EXPECT_TRUE(trieSearch(root, "car"));
    EXPECT_TRUE(trieSearch(root, "cart"));

    EXPECT_TRUE(trieDeleteStr(&root, ""));
    EXPECT_FALSE(trieSearch(root, ""));
    EXPECT_FALSE(trieDelete(&root, "cat"));

    EXPECT_TRUE(trieDelete(&root, "car"));
    EXPECT_TRUE(trieDelete(&root, "cart"));
    EXPECT_TRUE(trieDelete(&root, "dog"));
    EXPECT_FALSE(trieSearch(root, "dog"));
    EXPECT_TRUE(root == NULL);

    freeTrie(root);
}

static void test_radix_insert_search_delete(void) {
    RadixNode *root = NULL;

    EXPECT_TRUE(radixInsert(&root, "car"));
    EXPECT_TRUE(radixInsert(&root, "cart"));
    EXPECT_TRUE(radixInsert(&root, "cat"));
    EXPECT_TRUE(radixInsert(&root, "dog"));
    EXPECT_FALSE(radixInsert(&root, "car"));

    EXPECT_TRUE(radixSearch(root, "car"));
    EXPECT_TRUE(radixSearch(root, "cart"));
    EXPECT_TRUE(radixSearch(root, "cat"));
    EXPECT_TRUE(radixSearch(root, "dog"));
    EXPECT_FALSE(radixSearch(root, "ca"));
    EXPECT_FALSE(radixSearch(root, "cow"));

    /* После car/cart/cat общее ребро должно быть сжато до "ca". */
    EXPECT_TRUE(root != NULL);
    EXPECT_TRUE(root->children[(unsigned char)'c'] != NULL);
    EXPECT_STR_EQ(root->children[(unsigned char)'c']->label, "ca");

    EXPECT_TRUE(radixDelete(&root, "cat"));
    EXPECT_FALSE(radixSearch(root, "cat"));
    EXPECT_TRUE(radixSearch(root, "car"));
    EXPECT_TRUE(radixSearch(root, "cart"));
    /* Удаление cat оставляет только ветку car/cart, поэтому ребро склеивается. */
    EXPECT_STR_EQ(root->children[(unsigned char)'c']->label, "car");

    EXPECT_TRUE(radixDelete(&root, "car"));
    EXPECT_FALSE(radixSearch(root, "car"));
    EXPECT_TRUE(radixSearch(root, "cart"));
    /* После удаления car остается единственное слово cart. */
    EXPECT_STR_EQ(root->children[(unsigned char)'c']->label, "cart");

    EXPECT_TRUE(radixDelete(&root, "cart"));
    EXPECT_TRUE(radixDelete(&root, "dog"));
    EXPECT_TRUE(root == NULL);

    freeRadix(root);
}

static void test_radix_empty_string(void) {
    RadixNode *root = NULL;

    /* Пустая строка хранится как term на корне. */
    EXPECT_TRUE(radixInsert(&root, ""));
    EXPECT_TRUE(radixSearch(root, ""));
    EXPECT_FALSE(radixInsert(&root, ""));

    EXPECT_TRUE(radixInsert(&root, "alpha"));
    EXPECT_TRUE(radixDelete(&root, ""));
    EXPECT_FALSE(radixSearch(root, ""));
    EXPECT_TRUE(radixSearch(root, "alpha"));

    EXPECT_TRUE(radixDelete(&root, "alpha"));
    EXPECT_TRUE(root == NULL);

    freeRadix(root);
}

int main(void) {
    /* Каждый тест сам создает и освобождает свое дерево. */
    test_trie_insert_search_delete();
    test_radix_insert_search_delete();
    test_radix_empty_string();

    if (tests_failed != 0) {
        printf("%d/%d tests failed\n", tests_failed, tests_run);
        return 1;
    }

    printf("%d tests passed\n", tests_run);
    return 0;
}
