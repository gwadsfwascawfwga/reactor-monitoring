/* Автоматические тесты варианта 34.
   Сборка и запуск:
     cc -std=c99 -Wall -Wextra -o tests tests.c calculations.c statistics.c -lm && ./tests
   Выход с кодом 0 — все проверки пройдены. */
#include <assert.h>
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include "calculations.h"
#include "statistics.h"

static int checks = 0;

#define EXPECT_NEAR(actual, expected, eps)                                   \
    do {                                                                     \
        checks++;                                                            \
        if (!(fabs((actual) - (expected)) < (eps))) {                        \
            printf("FAIL %s:%d: %s = %.6f, ожидалось %.6f\n",                \
                   __FILE__, __LINE__, #actual, (double)(actual),            \
                   (double)(expected));                                      \
            return 1;                                                        \
        }                                                                    \
    } while (0)

#define EXPECT_TRUE(cond)                                                    \
    do {                                                                     \
        checks++;                                                            \
        if (!(cond)) {                                                       \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);           \
            return 1;                                                        \
        }                                                                    \
    } while (0)

static Settings default_settings(void) {
    Settings s;
    s.lcl = LCL;
    s.x_min = X_MIN;
    s.x_max = X_MAX;
    s.norm_lo = X_NORM_LO;
    s.norm_hi = X_NORM_HI;
    return s;
}

/* 1. Ветви функции Q(X) по заданию: ln(X - 35 + 2) = ln(X - 33) */
static int test_branches(void) {
    double q;
    assert(calculate_q(40.0, &q) == 0);
    EXPECT_NEAR(q, (40.0 - 50.0) * (40.0 - 50.0) / 8.0 + 45.0, 1e-9); /* 57.5 */

    /* левая ветвь: X = 34 -> 4*ln(1) + 15 = 15 */
    EXPECT_TRUE(calculate_q(34.0, &q) == 0);
    EXPECT_NEAR(q, 15.0, 1e-9);

    /* X = 33.5 -> 4*ln(0.5) + 15 */
    EXPECT_TRUE(calculate_q(33.5, &q) == 0);
    EXPECT_NEAR(q, 4.0 * log(0.5) + 15.0, 1e-9);

    /* правая ветвь: X = 80 -> 2*(80-65) + 60 = 90 */
    EXPECT_TRUE(calculate_q(80.0, &q) == 0);
    EXPECT_NEAR(q, 90.0, 1e-9);

    /* граничные значения 50, 100 */
    EXPECT_TRUE(calculate_q(50.0, &q) == 0);
    EXPECT_NEAR(q, 45.0, 1e-9);
    EXPECT_TRUE(calculate_q(100.0, &q) == 0);
    EXPECT_NEAR(q, 130.0, 1e-9);

    /* контрольный пример из задания: X = 56.60 -> Q = 50.44 (усечение) */
    EXPECT_TRUE(calculate_q(56.60, &q) == 0);
    EXPECT_NEAR(q, 50.445, 1e-9);
    return 0;
}

/* 2. Граница ветвей: 35 относится к средней ветви, 65 — к средней */
static int test_boundaries(void) {
    double q;
    EXPECT_TRUE(calculate_q(35.0, &q) == 0);
    EXPECT_NEAR(q, 73.125, 1e-9);
    EXPECT_TRUE(calculate_q(65.0, &q) == 0);
    EXPECT_NEAR(q, 73.125, 1e-9);
    return 0;
}

/* 3. Область определения: при X <= 33 ln не определён */
static int test_domain(void) {
    Settings s = default_settings();
    double q = 123.0;
    EXPECT_TRUE(calculate_q(33.0, &q) == 1);
    EXPECT_TRUE(calculate_q(20.0, &q) == 1);
    EXPECT_TRUE(calculate_q(10.0, &q) == 1);
    EXPECT_TRUE(is_x_valid(33.0, &s) == 0);
    EXPECT_TRUE(is_x_valid(10.0, &s) == 0);
    EXPECT_TRUE(is_x_valid(33.5, &s) == 1);
    EXPECT_TRUE(is_x_valid(100.0, &s) == 1);
    EXPECT_TRUE(is_x_valid(100.01, &s) == 0);
    EXPECT_TRUE(is_x_valid(NAN, &s) == 0);
    return 0;
}

/* 4. Классификация состояний и приоритет тревоги */
static int test_states(void) {
    Settings s = default_settings();
    /* Q < LCL = 31: тревога независимо от X */
    EXPECT_TRUE(classify_state(34.0, 15.0, &s) == STATE_ALARM);
    /* Q = LCL: не тревога */
    EXPECT_TRUE(classify_state(40.0, 31.0, &s) != STATE_ALARM);
    /* X в штатном диапазоне, Q >= LCL */
    EXPECT_TRUE(classify_state(50.0, 45.0, &s) == STATE_NORMAL);
    /* X вне штатного диапазона, Q >= LCL */
    EXPECT_TRUE(classify_state(80.0, 90.0, &s) == STATE_WARNING);
    return 0;
}

/* 5. Сетка N = 60 на [10; 100] */
static int test_grid(void) {
    double x[N_MEAS];
    fill_grid(x, N_MEAS, X_MIN, X_MAX);
    EXPECT_NEAR(x[0], 10.0, 1e-12);
    EXPECT_NEAR(x[N_MEAS - 1], 100.0, 1e-12);
    EXPECT_NEAR(x[1] - x[0], 90.0 / 59.0, 1e-12);
    return 0;
}

/* 6. Статистика Q[21..31] на известных значениях */
static int test_statistics(void) {
    double q[31];
    Statistics st;
    int i;
    /* Q[1..31]: 1..20 — произвольно, 21..26 — 10, 27..31 — 4 */
    for (i = 0; i < 20; i++) q[i] = 100.0;
    for (i = 20; i < 26; i++) q[i] = 10.0;
    for (i = 26; i < 31; i++) q[i] = 4.0;
    EXPECT_TRUE(statistics_calc(q, 31, STAT_FROM, STAT_TO, &st) == 0);
    EXPECT_NEAR(st.mean_first, 10.0, 1e-12);
    EXPECT_NEAR(st.mean_second, 4.0, 1e-12);
    EXPECT_NEAR(st.diff, 6.0, 1e-12);
    EXPECT_TRUE(st.count_first == 6 && st.count_second == 5);

    /* некорректные аргументы */
    EXPECT_TRUE(statistics_calc(NULL, 31, STAT_FROM, STAT_TO, &st) == 1);
    EXPECT_TRUE(statistics_calc(q, 10, STAT_FROM, STAT_TO, &st) == 1);
    return 0;
}

int main(void) {
    int failed = 0;
    failed |= test_branches();
    failed |= test_boundaries();
    failed |= test_domain();
    failed |= test_states();
    failed |= test_grid();
    failed |= test_statistics();
    if (failed) {
        printf("Тесты не пройдены.\n");
        return 1;
    }
    printf("Все проверки пройдены: %d.\n", checks);
    return 0;
}
