#include "statistics.h"
#include <stdio.h>
#include <stdlib.h>

void qarray_init(QArray* qa) {
    if (qa == NULL) {
        return;
    }
    qa->data = NULL;
    qa->count = 0;
    qa->capacity = 0;
}

int qarray_push(QArray* qa, double value) {
    double* tmp;
    int new_cap;

    if (qa == NULL) {
        return 1;
    }

    if (qa->count == qa->capacity) {
        new_cap = (qa->capacity == 0) ? 8 : qa->capacity * 2;
        tmp = (double*)realloc(qa->data, (size_t)new_cap * sizeof(double));
        if (tmp == NULL) {
            return 1;
        }
        qa->data = tmp;
        qa->capacity = new_cap;
    }

    qa->data[qa->count++] = value;
    return 0;
}

void qarray_free(QArray* qa) {
    if (qa == NULL) {
        return;
    }
    free(qa->data);
    qa->data = NULL;
    qa->count = 0;
    qa->capacity = 0;
}

int statistics_calc(const double* q, int n, int from, int to, Statistics* result) {
    int first, last, len, half, i;
    double sum1 = 0.0;
    double sum2 = 0.0;

    if (q == NULL || result == NULL || n <= 0 || from < 1 || to < from || to > n) {
        return 1;
    }

    first = from - 1;
    last = to - 1;
    len = last - first + 1;
    half = (len + 1) / 2;

    for (i = 0; i < half; i++) {
        sum1 += q[first + i];
    }
    for (i = half; i < len; i++) {
        sum2 += q[first + i];
    }

    result->mean_first = sum1 / (double)half;
    result->mean_second = sum2 / (double)(len - half);
    result->diff = result->mean_first - result->mean_second;
    result->count_first = half;
    result->count_second = len - half;
    return 0;
}

void statistics_print(const Statistics* st) {
    if (st == NULL) {
        return;
    }

    printf("\n--- Статистический анализ Q[%d..%d] ---\n", STAT_FROM, STAT_TO);
    printf("Первая половина  (%d значений): среднее = %.2f\n",
           st->count_first, st->mean_first);
    printf("Вторая половина  (%d значений): среднее = %.2f\n",
           st->count_second, st->mean_second);
    printf("Разность средних: %.2f\n", st->diff);
}
