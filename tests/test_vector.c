#include "cw_vector.h"

#include <stdio.h>

VECTOR_DECLARE(int, IntVector, int_vector)
VECTOR_IMPLEMENT(int, IntVector, int_vector)

typedef struct Item {
    int x;
    int y;
} Item;

VECTOR_DECLARE(Item, ItemVector, item_vector)
VECTOR_IMPLEMENT(Item, ItemVector, item_vector)

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, \
                #condition);                                                   \
            return 1;                                                          \
        }                                                                      \
    } while (0)

static int test_empty_and_reserve(void) {
    IntVector vector = int_vector_ctor();
    CHECK(vector.data == NULL);
    CHECK(vector.size == 0);
    CHECK(vector.capacity == 0);
    CHECK(int_vector_empty(&vector));
    CHECK(int_vector_max_size() == PTRDIFF_MAX / sizeof(int));

    CHECK(int_vector_reserve(&vector, 4) == CW_OK);
    CHECK(vector.data != NULL);
    CHECK(vector.capacity >= 4);

    int* old_data = vector.data;
    const size_t old_capacity = vector.capacity;
    CHECK(int_vector_reserve(&vector, 2) == CW_OK);
    CHECK(vector.data == old_data);
    CHECK(vector.capacity == old_capacity);

    const size_t max_size = int_vector_max_size();
    CHECK(max_size < SIZE_MAX);
    CHECK(int_vector_reserve(&vector, max_size + 1) == CW_LENGTH_ERROR);
    CHECK(vector.data == old_data);
    CHECK(vector.size == 0);
    CHECK(vector.capacity == old_capacity);

    int_vector_dtor(&vector);
    CHECK(vector.data == NULL);
    CHECK(vector.size == 0);
    CHECK(vector.capacity == 0);
    return 0;
}

static int test_growth_and_stack_operations(void) {
    IntVector vector = int_vector_ctor();
    const int count = 4096;

    for (int i = 0; i < count; ++i) {
        CHECK(int_vector_push_back(&vector, &i) == CW_OK);
        CHECK(vector.size == (size_t)i + 1);
        CHECK(vector.capacity >= vector.size);
        CHECK(*int_vector_get(&vector, (size_t)i) == i);
    }

    for (int i = 0; i < count; ++i) {
        const IntVector* const_vector = &vector;
        const int* value = NULL;
        CHECK(int_vector_at_const(const_vector, (size_t)i, &value) == CW_OK);
        CHECK(value == int_vector_get_const(const_vector, (size_t)i));
        CHECK(*value == i);
    }

    int* value = NULL;
    CHECK(int_vector_at(&vector, 17, &value) == CW_OK);
    CHECK(value == int_vector_get(&vector, 17));
    *value = 1700;
    CHECK(*int_vector_get_const(&vector, 17) == 1700);

    int sentinel = -1;
    int* untouched = &sentinel;
    CHECK(int_vector_at(&vector, vector.size, &untouched) == CW_OUT_OF_RANGE);
    CHECK(untouched == &sentinel);

    const int* const_untouched = &sentinel;
    CHECK(int_vector_at_const(&vector, vector.size, &const_untouched) == CW_OUT_OF_RANGE);
    CHECK(const_untouched == &sentinel);

    const size_t capacity = vector.capacity;
    while (!int_vector_empty(&vector)) {
        int_vector_pop_back(&vector);
    }
    CHECK(vector.size == 0);
    CHECK(vector.capacity == capacity);

    int_vector_dtor(&vector);
    CHECK(vector.data == NULL);
    CHECK(vector.size == 0);
    CHECK(vector.capacity == 0);
    return 0;
}

static int test_clear_preserves_capacity(void) {
    IntVector vector = int_vector_ctor();
    for (int i = 0; i < 4; ++i) {
        CHECK(int_vector_push_back(&vector, &i) == CW_OK);
    }
    const size_t capacity = vector.capacity;
    int* const data = vector.data;

    int_vector_clear(&vector);
    CHECK(vector.size == 0);
    CHECK(vector.capacity == capacity);
    CHECK(vector.data == data);

    const int replacement = 42;
    CHECK(int_vector_push_back(&vector, &replacement) == CW_OK);
    CHECK(vector.size == 1);
    CHECK(vector.capacity == capacity);
    CHECK(vector.data == data);
    CHECK(*int_vector_get(&vector, 0) == 42);

    int_vector_dtor(&vector);
    return 0;
}

static int test_alias_and_struct_elements(void) {
    {
        IntVector vector = int_vector_ctor();
        const int seed = 42;
        CHECK(int_vector_reserve(&vector, 1) == CW_OK);
        CHECK(int_vector_push_back(&vector, &seed) == CW_OK);

        int* alias = int_vector_get(&vector, 0);
        CHECK(alias != NULL);
        CHECK(int_vector_push_back(&vector, alias) == CW_OK);
        CHECK(vector.size == 2);
        CHECK(*int_vector_get(&vector, 0) == seed);
        CHECK(*int_vector_get(&vector, 1) == seed);
        int_vector_dtor(&vector);
    }

    {
        ItemVector vector = item_vector_ctor();
        Item source = {7, 9};
        CHECK(item_vector_push_back(&vector, &source) == CW_OK);
        source.x = 100;

        Item* stored = item_vector_get(&vector, 0);
        CHECK(stored->x == 7);
        CHECK(stored->y == 9);
        item_vector_dtor(&vector);
        CHECK(vector.data == NULL);
        CHECK(vector.size == 0);
        CHECK(vector.capacity == 0);
    }
    return 0;
}

int main(void) {
    if (test_empty_and_reserve() != 0) return 1;
    if (test_growth_and_stack_operations() != 0) return 1;
    if (test_clear_preserves_capacity() != 0) return 1;
    if (test_alias_and_struct_elements() != 0) return 1;
    return 0;
}
