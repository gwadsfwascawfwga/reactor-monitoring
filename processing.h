#ifndef PROCESSING_H
#define PROCESSING_H

#include "calculations.h"
#include "statistics.h"

/* Обрабатывает поток измерений из fp (interactive = 1 для stdin).
   Возвращает 0 при успехе, 1 при ошибке чтения или нехватке памяти. */
int process_stream(FILE* fp, const Settings* settings, int interactive);

/* Открывает файл, обрабатывает его и закрывает; возвращает 0 при успехе. */
int process_file(const char* fname, const Settings* settings);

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
