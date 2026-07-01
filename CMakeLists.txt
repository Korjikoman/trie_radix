cmake_minimum_required(VERSION 4.2)
project(trie_radix C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Общая библиотека, чтобы demo и тесты использовали одну реализацию.
add_library(trie_radix_lib
        trie.c
        trie.h
        radix.c
        radix.h)

# Демо-программа: показывает базовые операции обеих структур.
add_executable(trie_radix main.c)
target_link_libraries(trie_radix PRIVATE trie_radix_lib)

enable_testing()

# Тестовый раннер без внешних зависимостей.
add_executable(trie_radix_tests tests.c)
target_link_libraries(trie_radix_tests PRIVATE trie_radix_lib)
add_test(NAME trie_radix_tests COMMAND trie_radix_tests)
