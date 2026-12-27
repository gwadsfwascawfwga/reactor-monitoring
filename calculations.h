#ifndef CALCULATIONS_H
#define CALCULATIONS_H

#include <stdio.h>

/* Параметры варианта 34: мониторинг температуры рубашки реактора */
#define X_MIN      10.0    /* нижняя граница допустимого диапазона X, °C */
#define X_MAX      100.0   /* верхняя граница допустимого диапазона X, °C */
#define X_NORM_LO  35.0    /* нижняя граница штатного режима, °C */
#define X_NORM_HI  65.0    /* верхняя граница штатного режима, °C */
#define LCL        31.00   /* нижний контрольный предел показателя Q */
#define N_MEAS     60      /* количество измерений в равномерной сетке */

/* Состояние технологического процесса */
typedef enum {
    STATE_NORMAL = 0,  /* штатный режим: X в [35; 65] и Q >= LCL */
    STATE_WARNING,     /* отклонение технологии: X вне [35; 65], Q >= LCL */
    STATE_ALARM        /* тревога по нижней границе: Q < LCL */
} state_t;

/* Настройки программы (могут изменяться из меню) */
typedef struct {
    double lcl;          /* нижний контрольный предел Q */
    double x_min;        /* допустимый минимум X, °C */
    double x_max;        /* допустимый максимум X, °C */
    double norm_lo;      /* нижняя граница штатного режима, °C */
    double norm_hi;      /* верхняя граница штатного режима, °C */
} Settings;

/* Вычисляет Q по кусочно-заданной функции варианта 34.
   Возвращает 0 при успехе, 1 если аргумент логарифма неположителен. */
int calculate_q(double x, double* q);

/* Проверяет допустимость значения X (диапазон и область определения ln). */
int is_x_valid(double x, const Settings* settings);

/* Определяет состояние процесса по X и Q. */
state_t classify_state(double x, double q, const Settings* settings);

/* Заполняет массив x равномерной сеткой из n значений на [x_min; x_max]. */
void fill_grid(double x[], int n, double x_min, double x_max);

/* Возвращает текстовое название состояния процесса. */
const char* state_name(state_t state);

#endif
