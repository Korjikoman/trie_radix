#include "trie.h"


TrieNode* createTrieNode(void) {
    /* calloc сразу обнуляет массив children. */
    TrieNode *node = calloc(1, sizeof(TrieNode));
    if (node == NULL) {
        return NULL;
    }

    node->term = false;
    return node;
}

static bool node_has_children(TrieNode* node) {
    if (node == NULL) {
        return false;
    }
    for (int i = 0; i < NUM_CHARS; i++ ) {
        if (node->children[i] != NULL) {
            return true;
        }
    }
    return false;
}

static TrieNode * deleteRec(TrieNode* node, const unsigned char * text, bool * deleted) {
    if (node == NULL) {
        return node;
    }
    if (*text == '\0') {
        if (node->term) {
            /* Строка найдена: снимаем признак конца слова. */
            node->term = false;
            *deleted = true;

            /* Лист без детей больше никому не нужен. */
            if (node_has_children(node) == false) {
                free(node);
                node = NULL;
            }
        }
        return node;
    }

    /* Спускаемся по следующему байту строки. */
    node->children[text[0]] = deleteRec(node->children[text[0]], text + 1, deleted);

    /* После удаления ребенка текущий узел тоже мог стать лишним. */
    if (*deleted && node_has_children(node) == false && node->term == false) {
        free(node);
        node = NULL;
    }
    return node;
}

bool trieDelete(TrieNode** node, const char * signedText) {
    if (node == NULL || *node == NULL || signedText == NULL) {
        return false;
    }

    const unsigned char * text  = (const unsigned char * ) signedText;
    bool result = false;

    *node = deleteRec(*node, text, &result);

    return result;
}

bool trieDeleteStr(TrieNode** node, const char * signedText) {
    return trieDelete(node, signedText);
}

bool trieSearch(TrieNode *node, const char * string) {
    if (node == NULL || string == NULL) {
        return false;
    }

    const unsigned char * text = (const unsigned char * ) string;
    int length = strlen(string);
    TrieNode * temp = node;

    for (int i = 0; i < length; i ++) {
        if (temp == NULL) {
            return false;
        }

        /* Каждый байт строки выбирает один переход из массива children. */
        if (temp->children[text[i]] == NULL) {
            return false;
        }
        temp = temp->children[text[i]];
    }
    return temp->term;
}

bool trieInsert(TrieNode **root, const char * string) {
    if (root == NULL || string == NULL) {
        return false;
    }

    if (*root == NULL) {
        *root = createTrieNode();
        if (*root == NULL) {
            return false;
        }
    }
    const unsigned char * signed_text = (const unsigned char * ) string;
    int length = strlen(string);
    TrieNode * tmp = *root;

    for (int i =0; i < length; i++) {
        /* Нет перехода по текущему байту - создаем новый узел. */
        if (tmp->children[signed_text[i]] == NULL) {
            tmp->children[signed_text[i]] = createTrieNode();
            if (tmp->children[signed_text[i]] == NULL) {
                return false;
            }
        }

        tmp = tmp->children[signed_text[i]];
    }

    if (tmp->term) {
        return false;
    } else {
        tmp->term = true;
        return true;
    }
}

void printTrieRec(TrieNode* node, unsigned char * prefix, int length) {
    if (node == NULL) {
        return;
    }

    if (node->term) {
        printf("WORD: %s\n", prefix == NULL ? "" : (char *)prefix);
    }

    for (int i = 0; i < NUM_CHARS; i++) {
        if (node->children[i] != NULL) {
            /* prefix содержит путь от корня до текущего узла. */
            unsigned char *new_prefix = malloc((size_t)length + 2);
            if (new_prefix == NULL) {
                return;
            }
            if (length > 0 && prefix != NULL) {
                memcpy(new_prefix, prefix, (size_t)length);
            }
            new_prefix[length] = i;
            new_prefix[length + 1] = '\0';
            printTrieRec(node->children[i], new_prefix, length+1);
            free(new_prefix);
        }
    }
}

void printTrie(TrieNode* node) {
    if (node == NULL) {
        printf("trie is empty");
        return;
    }

    printTrieRec(node, NULL, 0);
}

void freeTrie(TrieNode *node) {
    if (node == NULL) {
        return;
    }

    /* Сначала освобождаем детей, затем сам узел. */
    for (int i = 0; i < NUM_CHARS; i++) {
        freeTrie(node->children[i]);
    }
    free(node);
}
