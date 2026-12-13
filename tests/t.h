/* A tiny host test harness: CHECK records a failure and goes on; each test file's main returns
 * the count. Host tests build with the system cc against the platform-free layers (L0-L2). */
#ifndef SLIT_T_H
#define SLIT_T_H
#include <stdio.h>
static int t_fails, t_checks;
#define CHECK(c, ...) do { t_checks++; if (!(c)) { t_fails++; \
    printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define T_END(name) (printf("%s: %d checks, %d failed\n", name, t_checks, t_fails), t_fails != 0)
#endif
