#include "radix.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct RadixPathEntry {
    RadixNode *node;
    RadixNode *parent;
    /* Индекс в массиве parent->children, по которому найден node. */
    unsigned char key;
} RadixPathEntry;

static char *copy_segment(const char *text, size_t length) {
    char *copy = malloc(length + 1);
    if (copy == NULL) {
        return NULL;
    }

    memcpy(copy, text, length);
    copy[length] = '\0';
    return copy;
}

static char *copy_string(const char *text) {
    return copy_segment(text, strlen(text));
}

static size_t common_prefix_length(const char *left, const char *right) {
    size_t index = 0;

    /* Сравниваем label ребра с оставшейся частью вставляемой строки. */
    while (left[index] != '\0' && right[index] != '\0' && left[index] == right[index]) {
        index++;
    }

    return index;
}

static size_t child_count(RadixNode *node, RadixNode **only_child, unsigned char *only_key) {
    size_t count = 0;

    if (only_child != NULL) {
        *only_child = NULL;
    }

    for (int i = 0; i < RADIX_NUM_CHARS; i++) {
        if (node->children[i] != NULL) {
            count++;

            /* При count == 1 эти значения нужны для склейки узлов. */
            if (only_child != NULL) {
                *only_child = node->children[i];
            }
            if (only_key != NULL) {
                *only_key = (unsigned char)i;
            }
        }
    }

    return count;
}

static char *concat_labels(const char *left, const char *right) {
    size_t left_length = strlen(left);
    size_t right_length = strlen(right);
    char *result = malloc(left_length + right_length + 1);
    if (result == NULL) {
        return NULL;
    }

    memcpy(result, left, left_length);
    memcpy(result + left_length, right, right_length + 1);
    return result;
}

static void free_radix_node_only(RadixNode *node) {
    if (node == NULL) {
        return;
    }

    free(node->label);
    free(node);
}

RadixNode *createRadixNode(const char *label) {
    if (label == NULL) {
        return NULL;
    }

    RadixNode *node = calloc(1, sizeof(RadixNode));
    if (node == NULL) {
        return NULL;
    }

    node->label = copy_string(label);
    if (node->label == NULL) {
        free(node);
        return NULL;
    }

    node->term = false;
    return node;
}

bool radixInsert(RadixNode **root, const char *string) {
    if (root == NULL || string == NULL) {
        return false;
    }

    if (*root == NULL) {
        /* Корень не хранит символы, только держит первые ребра дерева. */
        *root = createRadixNode("");
        if (*root == NULL) {
            return false;
        }
    }

    RadixNode *node = *root;
    const char *text = string;

    while (*text != '\0') {
        /* Ребро выбирается по первому байту оставшегося текста. */
        unsigned char key = (unsigned char)text[0];
        RadixNode *child = node->children[key];

        if (child == NULL) {
            /* Общего префикса нет: весь остаток становится новым ребром. */
            RadixNode *new_child = createRadixNode(text);
            if (new_child == NULL) {
                return false;
            }
            new_child->term = true;
            node->children[key] = new_child;
            return true;
        }

        size_t common = common_prefix_length(text, child->label);
        size_t child_length = strlen(child->label);

        if (common == child_length) {
            /* Ребро полностью совпало, продолжаем ниже по дереву. */
            text += common;
            node = child;
            continue;
        }

        /*
         * Есть только частичное совпадение.
         * Пример: вставляем "cat", есть ребро "car".
         * Общее "ca" станет промежуточным узлом.
         */
        RadixNode *split = createRadixNode("");
        char *split_label = copy_segment(text, common);
        char *old_suffix = copy_string(child->label + common);
        RadixNode *new_leaf = NULL;

        if (text[common] != '\0') {
            new_leaf = createRadixNode(text + common);
            if (new_leaf != NULL) {
                new_leaf->term = true;
            }
        }

        if (split == NULL || split_label == NULL || old_suffix == NULL ||
            (text[common] != '\0' && new_leaf == NULL)) {
            free_radix_node_only(split);
            free(split_label);
            free(old_suffix);
            freeRadix(new_leaf);
            return false;
        }

        free(split->label);
        split->label = split_label;

        /* Старый child теперь висит под split только со своим суффиксом. */
        free(child->label);
        child->label = old_suffix;

        node->children[key] = split;
        split->children[(unsigned char)child->label[0]] = child;

        if (text[common] == '\0') {
            /* Новая строка закончилась ровно в split. */
            split->term = true;
        } else {
            /* Оставшаяся часть новой строки становится отдельным листом. */
            split->children[(unsigned char)new_leaf->label[0]] = new_leaf;
        }

        return true;
    }

    if (node->term) {
        return false;
    }

    node->term = true;
    return true;
}

bool radixSearch(RadixNode *root, const char *string) {
    if (root == NULL || string == NULL) {
        return false;
    }

    RadixNode *node = root;
    const char *text = string;

    while (*text != '\0') {
        /* На каждом шаге должны полностью совпасть очередные label ребра. */
        RadixNode *child = node->children[(unsigned char)text[0]];
        if (child == NULL) {
            return false;
        }

        size_t label_length = strlen(child->label);
        if (label_length == 0 || strncmp(text, child->label, label_length) != 0) {
            return false;
        }

        text += label_length;
        node = child;
    }

    return node->term;
}

bool radixDelete(RadixNode **root, const char *string) {
    if (root == NULL || *root == NULL || string == NULL) {
        return false;
    }

    size_t path_capacity = strlen(string) + 1;
    RadixPathEntry *path = malloc(path_capacity * sizeof(RadixPathEntry));
    if (path == NULL) {
        return false;
    }

    RadixNode *node = *root;
    const char *text = string;
    size_t depth = 0;

    /* Храним путь, чтобы после удаления пройти обратно и сжать дерево. */
    path[depth++] = (RadixPathEntry){.node = node, .parent = NULL, .key = 0};

    while (*text != '\0') {
        unsigned char key = (unsigned char)text[0];
        RadixNode *child = node->children[key];
        if (child == NULL) {
            free(path);
            return false;
        }

        size_t label_length = strlen(child->label);
        if (label_length == 0 || strncmp(text, child->label, label_length) != 0) {
            free(path);
            return false;
        }

        text += label_length;
        node = child;
        /* parent/key позволяют быстро отсоединить или заменить узел. */
        path[depth++] = (RadixPathEntry){.node = node, .parent = path[depth - 2].node, .key = key};
    }

    if (!node->term) {
        free(path);
        return false;
    }

    node->term = false;

    /* Идем снизу вверх и убираем узлы, которые больше не несут смысла. */
    for (size_t i = depth; i-- > 1;) {
        RadixPathEntry entry = path[i];
        RadixNode *only_child = NULL;
        unsigned char only_key = 0;
        size_t count = child_count(entry.node, &only_child, &only_key);

        if (entry.node->term || count > 1) {
            break;
        }

        if (count == 0) {
            /* Нетерминальный лист можно удалить целиком. */
            entry.parent->children[entry.key] = NULL;
            free_radix_node_only(entry.node);
            continue;
        }

        /*
         * Нетерминальный узел с одним ребенком сжимаем:
         * parent -> entry -> only_child превращается в parent -> only_child,
         * а label ребенка становится entry.label + child.label.
         */
        char *joined_label = concat_labels(entry.node->label, only_child->label);
        if (joined_label == NULL) {
            break;
        }

        free(only_child->label);
        only_child->label = joined_label;
        entry.parent->children[entry.key] = only_child;
        entry.node->children[only_key] = NULL;
        free_radix_node_only(entry.node);
    }

    if (*root != NULL && !(*root)->term && child_count(*root, NULL, NULL) == 0) {
        /* Если удалили последнюю строку, пустой корень тоже не нужен. */
        free_radix_node_only(*root);
        *root = NULL;
    }

    free(path);
    return true;
}

static void print_radix_rec(RadixNode *node, const char *prefix) {
    size_t prefix_length = strlen(prefix);
    size_t label_length = strlen(node->label);
    char *word = malloc(prefix_length + label_length + 1);
    if (word == NULL) {
        return;
    }

    /* Полное слово собирается из label всех ребер на пути от корня. */
    memcpy(word, prefix, prefix_length);
    memcpy(word + prefix_length, node->label, label_length + 1);

    if (node->term) {
        printf("WORD: %s\n", word);
    }

    for (int i = 0; i < RADIX_NUM_CHARS; i++) {
        if (node->children[i] != NULL) {
            print_radix_rec(node->children[i], word);
        }
    }

    free(word);
}

void printRadix(RadixNode *root) {
    if (root == NULL) {
        printf("radix tree is empty\n");
        return;
    }

    print_radix_rec(root, "");
}

void freeRadix(RadixNode *root) {
    if (root == NULL) {
        return;
    }

    /* Узел владеет своей label и всеми дочерними поддеревьями. */
    for (int i = 0; i < RADIX_NUM_CHARS; i++) {
        freeRadix(root->children[i]);
    }

    free_radix_node_only(root);
}
