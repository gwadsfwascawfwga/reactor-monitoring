#ifndef PROCESSING_H
#define PROCESSING_H

#include "calculations.h"
#include "statistics.h"

/* Обрабатывает поток измерений из fp (interactive = 1 для stdin).
   Накопленные значения Q записывает в qarr (массив должен быть
   инициализирован вызывающей функцией; освобождает его тоже вызывающая).
   Возвращает 0 при успехе, 1 при ошибке чтения или нехватке памяти. */
int process_stream(FILE* fp, const Settings* settings, int interactive, QArray* qarr);

/* Открывает файл, обрабатывает его в qarr и закрывает; возвращает 0 при успехе. */
int process_file(const char* fname, const Settings* settings, QArray* qarr);

/* Выводит приветствие, назначение программы и справку по меню. */
void print_banner(void);
void print_menu(void);

/* Выводит текущие настройки. */
void print_settings(const Settings* settings);

/* Выводит одно измерение: номер, X, Q и состояние. */
void print_measurement(int index, double x, double q, state_t state);

/* Организует диалог с пользователем; возвращает 0 при успехе. */
int run_menu(void);

#endif
