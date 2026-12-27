#ifndef STATISTICS_H
#define STATISTICS_H

#define STAT_FROM 21   /* первый номер измерения интервала Q[21..31] (1-индексация) */
#define STAT_TO   31   /* последний номер измерения интервала Q[21..31] */

/* Результаты статистической обработки интервала Q[21..31] */
typedef struct {
    double mean_first;    /* среднее первой половины интервала */
    double mean_second;   /* среднее второй половины интервала */
    double diff;          /* разность mean_first - mean_second */
    int count_first;      /* количество элементов первой половины */
    int count_second;     /* количество элементов второй половины */
} Statistics;

/* Динамический массив значений Q */
typedef struct {
    double* data;
    int count;
    int capacity;
} QArray;

/* Инициализирует пустой массив Q. */
void qarray_init(QArray* qa);

/* Добавляет значение в массив, расширяя память при необходимости.
   Возвращает 0 при успехе, 1 при ошибке выделения памяти. */
int qarray_push(QArray* qa, double value);

/* Освобождает память массива. */
void qarray_free(QArray* qa);

/* Вычисляет статистику по массиву Q в интервале номеров [from; to]
   (1-индексация). Первая половина — первые ceil(len/2) элементов,
   вторая — остальные. Возвращает 0 при успехе, 1 при ошибке. */
int statistics_calc(const double* q, int n, int from, int to, Statistics* result);

/* Выводит рассчитанную статистику. */
void statistics_print(const Statistics* st);

#endif
