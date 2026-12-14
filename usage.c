// Just a showcase
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#define PF_IMPLEMENTATION
#include "pf.h"

void showcase_pf_str(void)
{
    puts("---- PF_STR ----");

    // NULL first param, to use the default allocator
    str_t s = str_new_formatted(NULL, "Hello, %s!", "संसार");
    puts(str_to_cstring(s));
    str_iterator_t it = str_iterator_new(s);
    puts("each codepoint:");
    while (!str_iterator_is_done(it)) {
        size_t len;
        rune_t next = str_iterator_next(&it, &len);
        printf("\tlen: %zu, cp: %d, printed: ", len, next);
        unsigned char cps[4];
        int n = rune_encode(next, cps);
        if (n == -1) {
            printf("<invalid>");
        } else {
            printf("%.*s", n, cps);
        }
        putchar('\n');
    }

    strv_t s2 = STRLIT("Hallo, Welt!");
    bool equal = str_equal(STRTOVIEW(s), s2);
    printf("equal? %s\n", equal ? "yay" : "nay");

    str_free(NULL, s);
}

void showcase_pf_list(void)
{
    puts("---- PF_LIST ----");

    // A list of int64s
    list_t(int64_t) l1 = list_init(int64_t);
    printf("int64_t list:\n");
    list_append(NULL, l1, 14);
    list_append(NULL, l1, 25);
    list_append(NULL, l1, 36);
    list_append(NULL, l1, 47);
    list_append(NULL, l1, 58);
    list_append(NULL, l1, 69);
    list_append(NULL, l1, 72);
    list_append(NULL, l1, 83);
    list_append(NULL, l1, 94);
    list_append(NULL, l1, 6);
    printf("    len: %zu\n", list_len(l1));
    printf("    cap: %zu\n", list_cap(l1));
    printf("    items:\n");
    for (size_t i = 0; i < list_len(l1); i++) {
        // You can use l1[i] too, but list_get is bounds checked and will panic
        // if `i` is invalid.
        int64_t item = list_get(l1, i);
        printf("        %ld\n", item);
    }
    printf("    popped one: %ld\n", list_pop(l1));
    printf("    popped another: %ld\n", list_pop(l1));
    printf("    current last item: %ld\n", l1[list_len(l1) - 1]);
    list_deinit(NULL, l1);

    // A list of string views
    list_t(pf_strv_t) l2;
    printf("string view list:\n");
    l2 = list_init(pf_strv_t);
    list_append(NULL, l2, STRLIT("a"));
    list_append(NULL, l2, STRLIT("string"));
    list_append(NULL, l2, STRLIT("another"));
    list_append(NULL, l2, STRLIT("string"));
    list_append(NULL, l2, STRLIT("yet"));
    list_append(NULL, l2, STRLIT("another"));
    list_append(NULL, l2, STRLIT("little"));
    list_append(NULL, l2, STRLIT("string"));
    list_append(NULL, l2, STRLIT("here"));
    list_append(NULL, l2, STRLIT("example"));
    printf("    len: %zu\n", list_len(l2));
    printf("    cap: %zu\n", list_cap(l2));
    for (size_t i = 0; i < list_len(l2); i++) {
        printf("        ");
        str_print(l2[i]);
        putchar('\n');
    }
    printf("    popped one: ");
    str_print(list_pop(l2));
    putchar('\n');
    printf("    popped another: ");
    str_print(list_pop(l2));
    putchar('\n');
    printf("    current last item: ");
    str_print(l2[list_len(l2) - 1]);
    putchar('\n');
    list_deinit(NULL, l2);
}

void showcase_pf_allocator(void)
{
    puts("---- PF_ALLOCATOR ----");

    // Using the default allocator (malloc with zeroing)
    const size_t STR_LEN = 16;
    char *chars = mem_alloc(NULL, STR_LEN + 1);
    chars[STR_LEN] = '\0';
    strv_t str = strv_new_from_cstring(chars, STR_LEN);
    printf("all must be zeroed:\n");
    for (size_t i = 0; i < STR_LEN; i++) {
        printf("    it is: %d\n", str_index_byte(str, i));
    }
    mem_free(NULL, chars);

    // Mixing up allocators
    const size_t SZ = 1024;
    uint8_t *buf = mem_alloc(NULL, SZ);
    arena_t arena;
    arena_init(&arena, buf, SZ);
    allocator_t alloc = arena_allocator(&arena);
    char *mem = mem_alloc(&alloc, 10);
    strv_t str2 = STRLIT("hellope!");
    for (size_t i = 0; i < str2.len; i++) {
        mem[i] = str_index_byte(str2, i);
        printf("we have: %c\n", mem[i]);
    }
    mem_free_all(&alloc);

    // Doing scratch work
    WITH_SCRATCH_ARENA({
        printf("SCRATCH:\n");
        char *mem = mem_alloc(SCRATCH, 13);
        strv_t str2 = STRLIT("in scratch!");
        for (size_t i = 0; i < str2.len; i++) {
            mem[i] = str_index_byte(str2, i);
            printf("we have: %c\n", mem[i]);
        }
    })

    mem_free(NULL, buf);
}

// ---- pf_argparse ----

#define PF_ARGPARSE_IMPLEMENTATION
#include "pf_argparse.h"

void showcase_pf_argparse(void)
{
    puts("---- PF_ARGPARSE ----");

    const char *argv[] = { "./program", "-t", "hewwo", "abcd" };
    int argc = 4;

    argparser_t *p = argparser_make(NULL, argv[0], "little test",
                                    argparser_arg_none, NULL, NULL);

    argparser_flag_add(p, "--test", "-t", "just a test", argparser_arg_none,
                       NULL, NULL);
    argparser_flag_add(p, "--test2", "-d", "just another test",
                       argparser_arg_none, NULL, NULL);

    const char *a;
    argparser_t *another = argparser_make(p, "hewwo", "another test",
                                          argparser_arg_str, &a, "a string");
    argparser_flag_add(another, "--heh", "-j", "just another another test",
                       argparser_arg_none, NULL, NULL);

    int parsed = argparse(p, argc, argv);
    argparser_destroy(p);

    if (parsed == -1) {
        puts("failed to parse args!");
    } else {
        printf("got: %s\n", a);
    }
}

// ---- pf_task ----

#define PF_TASK_IMPLEMENTATION
#include "pf_task.h"

int worker1(void *arg)
{
    (void) arg;
    printf("doing some stuff\n");
    return 0;
}

int worker2(void *arg)
{
    (void) arg;
    printf("doing some other stuff\n");
    struct timespec ts = { .tv_sec = 1, .tv_nsec = 0 };
    thrd_sleep(&ts, NULL);
    return 42;
}

int worker3(void *arg)
{
    (void) arg;
    printf("doing some other other stuff after the other stuff\n");
    struct timespec ts = { .tv_sec = 1, .tv_nsec = 0 };
    thrd_sleep(&ts, NULL);
    return 0;
}

void showcase_pf_task(void)
{
    puts("---- PF_TASK ----");

    printf("about to do concurrent stuff\n");

    TASK(NULL, {
        // Spawn a task.
        SPAWN(worker1, NULL);

        // Spawn another!
        size_t id = SPAWN(worker2, NULL);

        // Wait for the second one...
        int ret = AWAIT(id);
        printf("got %d from the 'other stuff'\n", ret);

        // Spawn another!
        SPAWN(worker3, NULL);
    });  // All spawned must end before TASK ends.

    printf("all done!\n");
}

int main(void)
{
    showcase_pf_str();
    showcase_pf_list();
    showcase_pf_allocator();
    showcase_pf_argparse();
    showcase_pf_task();
}
