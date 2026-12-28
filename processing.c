#include "processing.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void print_banner(void) {
    printf("=================================================================\n");
    printf("Программа мониторинга реактора (Вариант 34)\n");
    printf("Температура рубашки X, °C; расчёт показателя Q = f(X),\n");
    printf("оперативный контроль по LCL и статистический анализ Q[21..31].\n");
    printf("=================================================================\n\n");
}

void print_menu(void) {
    printf("\n--- Меню ---\n");
    printf("1  Сгенерировать равномерную сетку X (N = 60) и обработать\n");
    printf("2  Ввести значения X с клавиатуры (завершение: строка q)\n");
    printf("3  Обработать файл data.txt\n");
    printf("4  Обработать файл с заданным именем\n");
    printf("5  Изменить параметры контроля (LCL, границы штатного режима)\n");
    printf("6  Показать текущие настройки\n");
    printf("0  Выход\n");
    printf("Выберите пункт: ");
}

void print_settings(const Settings* settings) {
    if (settings == NULL) {
        return;
    }
    printf("\nТекущие настройки:\n");
    printf("  Допустимый диапазон X : [%.2f; %.2f] °C\n",
           settings->x_min, settings->x_max);
    printf("  Штатный режим X       : [%.2f; %.2f] °C\n",
           settings->norm_lo, settings->norm_hi);
    printf("  Нижний предел LCL     : %.2f\n", settings->lcl);
}

void print_measurement(int index, double x, double q, state_t state) {
    printf("%3d | %8.2f | %8.2f | %s\n", index, x, q, state_name(state));
}

static void skip_rest_of_line(FILE* fp) {
    int ch;
    while ((ch = fgetc(fp)) != '\n' && ch != EOF) {
    }
}

int process_stream(FILE* fp, const Settings* settings, int interactive, QArray* qarr) {
    double x, q;
    int result, ch, valid_line, index = 0, good = 0, bad = 0, alarms = 0;
    int records = 0;   /* номер числовой записи = номер измерения для Q[21..31] */
    state_t state;

    if (fp == NULL || settings == NULL || qarr == NULL) {
        return 1;
    }

    printf("\n  № |        X |        Q | Состояние\n");
    printf("----+----------+----------+-------------------------\n");

    while ((result = fscanf(fp, "%lf", &x)) != EOF) {
        int line_empty = 0;
        if (result == 0) {
            int first = fgetc(fp);
            int quit = interactive && (first == 'q' || first == 'Q');

            if (quit || first == EOF) {
                if (quit) {
                    skip_rest_of_line(fp);
                }
                break;
            }
            line_empty = (first == '\n' || first == '\r');
            skip_rest_of_line(fp);
            if (line_empty) {
                continue;
            }
            puts("Некорректная запись — пропуск.");
            bad++;
            continue;
        }

        valid_line = 1;
        while ((ch = fgetc(fp)) != '\n' && ch != EOF) {
            if (ch != ' ' && ch != '\t' && ch != '\r') {
                valid_line = 0;
            }
        }

        if (!valid_line) {
            puts("Некорректная запись — пропуск.");
            bad++;
            continue;
        }

        /* Каждая числовая запись получает свой номер измерения; отклонённая
           запись сохраняет номер, в массив пишется NaN (см. statistics). */
        records++;
        if (!is_x_valid(x, settings)) {
            if (x < settings->x_min || x > settings->x_max) {
                printf("X = %.2f вне допустимого диапазона [%.2f; %.2f] — пропуск.\n",
                       x, settings->x_min, settings->x_max);
            } else {
                printf("X = %.2f вне области определения Q (ln требует X > 33) — пропуск.\n", x);
            }
            if (qarray_push(qarr, NAN) != 0) {
                puts("Ошибка выделения памяти для накопления Q!");
                return 1;
            }
            bad++;
            continue;
        }

        if (calculate_q(x, &q) != 0) {
            printf("X = %.2f: ошибка вычисления Q — пропуск.\n", x);
            if (qarray_push(qarr, NAN) != 0) {
                puts("Ошибка выделения памяти для накопления Q!");
                return 1;
            }
            bad++;
            continue;
        }

        if (qarray_push(qarr, q) != 0) {
            puts("Ошибка выделения памяти для накопления Q!");
            return 1;
        }

        good++;
        index++;
        state = classify_state(x, q, settings);
        print_measurement(records, x, q, state);
        if (state == STATE_ALARM) {
            alarms++;
        }
    }

    if (ferror(fp)) {
        puts("Ошибка при чтении потока данных!");
        return 1;
    }

    printf("\nКорректных измерений: %d, некорректных записей: %d, тревог: %d\n",
           good, bad, alarms);

    return 0;
}

int process_file(const char* fname, const Settings* settings, QArray* qarr) {
    FILE* fp = fopen(fname, "rt");
    int result;

    if (fp == NULL) {
        printf("Не удалось открыть файл «%s».\n", fname);
        return 1;
    }

    result = process_stream(fp, settings, 0, qarr);
    fclose(fp);
    return result;
}

static int read_double(const char* prompt, double* value) {
    char line[128];
    char* endptr;
    double v;

    printf("%s", prompt);
    if (fgets(line, sizeof(line), stdin) == NULL) {
        return 1;
    }
    v = strtod(line, &endptr);
    if (endptr == line) {
        return 1;
    }
    while (*endptr == ' ' || *endptr == '\t' || *endptr == '\r' || *endptr == '\n') {
        endptr++;
    }
    if (*endptr != '\0') {
        return 1;
    }
    *value = v;
    return 0;
}

static int read_int(const char* prompt, int* value) {
    char line[128];
    char* endptr;
    long v;

    printf("%s", prompt);
    if (fgets(line, sizeof(line), stdin) == NULL) {
        return 1;
    }
    v = strtol(line, &endptr, 10);
    if (endptr == line) {
        return 1;
    }
    while (*endptr == ' ' || *endptr == '\t' || *endptr == '\r' || *endptr == '\n') {
        endptr++;
    }
    if (*endptr != '\0') {
        return 1;
    }
    *value = (int)v;
    return 0;
}

static void report_statistics(const double* data, int n) {
    Statistics st;
    int k, incomplete = 0;

    for (k = STAT_FROM - 1; k < STAT_TO && k < n; k++) {
        if (isnan(data[k])) {
            incomplete = 1;
        }
    }
    if (incomplete) {
        printf("Статистика Q[%d..%d] не рассчитана: в интервале есть отклонённые точки.\n",
               STAT_FROM, STAT_TO);
        return;
    }

    if (n >= STAT_TO) {
        if (statistics_calc(data, n, STAT_FROM, STAT_TO, &st) == 0) {
            statistics_print(&st);
        } else {
            puts("Не удалось рассчитать статистику!");
        }
    } else {
        printf("Для статистики Q[%d..%d] требуется не менее %d корректных измерений.\n",
               STAT_FROM, STAT_TO, STAT_TO);
    }
}

int run_menu(void) {
    Settings settings;
    double x[N_MEAS], q;
    char fname[256];
    int choice, i, rc = 0;

    settings.lcl = LCL;
    settings.x_min = X_MIN;
    settings.x_max = X_MAX;
    settings.norm_lo = X_NORM_LO;
    settings.norm_hi = X_NORM_HI;

    print_banner();
    print_settings(&settings);

    calculate_q(56.60, &q);
    printf("\nКонтрольный пример: X = 56.60 °C -> Q = %.3f (≈ 50.44 по условию)\n",
           q);

    for (;;) {
        print_menu();
        if (read_int("", &choice) != 0) {
            puts("Ошибка: введите номер пункта меню.");
            if (feof(stdin)) {
                return rc;
            }
            continue;
        }

        switch (choice) {
        case 0:
            puts("Завершение работы программы.");
            return rc;

        case 1: {
            QArray qarr;
            int alarms = 0, good = 0, bad = 0;
            int mem_err = 0;

            fill_grid(x, N_MEAS, settings.x_min, settings.x_max);
            puts("\nРавномерная сетка X (N = 60):");
            printf("\n  № |        X |        Q | Состояние\n");
            printf("----+----------+----------+-------------------------\n");
            qarray_init(&qarr);
            for (i = 0; i < N_MEAS; i++) {
                state_t st;
                if (!is_x_valid(x[i], &settings) || calculate_q(x[i], &q) != 0) {
                    /* Точка сохраняет свой номер в сетке: в массив пишем NaN,
                       чтобы Q[21..31] соответствовали номерам измерений сетки. */
                    printf("%3d | %8.2f | X вне области определения Q — пропуск.\n", i + 1, x[i]);
                    if (qarray_push(&qarr, NAN) != 0) {
                        puts("Ошибка выделения памяти для накопления Q!");
                        mem_err = 1;
                        break;
                    }
                    bad++;
                    continue;
                }
                if (qarray_push(&qarr, q) != 0) {
                    puts("Ошибка выделения памяти для накопления Q!");
                    mem_err = 1;
                    break;
                }
                good++;
                st = classify_state(x[i], q, &settings);
                print_measurement(i + 1, x[i], q, st);
                if (st == STATE_ALARM) {
                    alarms++;
                }
            }
            if (!mem_err) {
                printf("\nКорректных измерений: %d, некорректных записей: %d, тревог: %d\n",
                       good, bad, alarms);
                report_statistics(qarr.data, qarr.count);
            }
            qarray_free(&qarr);
            break;
        }

        case 2: {
            QArray qarr;

            puts("\nВведите значения X по одному в строке. Для завершения введите q.");
            qarray_init(&qarr);
            rc = process_stream(stdin, &settings, 1, &qarr);
            if (rc == 0) {
                report_statistics(qarr.data, qarr.count);
            }
            qarray_free(&qarr);
            break;
        }

        case 3: {
            QArray qarr;

            qarray_init(&qarr);
            rc = process_file("data.txt", &settings, &qarr);
            if (rc == 0) {
                report_statistics(qarr.data, qarr.count);
            }
            qarray_free(&qarr);
            break;
        }

        case 4: {
            QArray qarr;

            printf("Введите имя файла (по умолчанию data.txt): ");
            if (fgets(fname, sizeof(fname), stdin) == NULL) {
                fname[0] = '\0';
            }
            fname[strcspn(fname, "\r\n")] = '\0';
            qarray_init(&qarr);
            rc = process_file((fname[0] != '\0') ? fname : "data.txt", &settings, &qarr);
            if (rc == 0) {
                report_statistics(qarr.data, qarr.count);
            }
            qarray_free(&qarr);
            break;
        }

        case 5: {
            double lcl, xmin, xmax, lo, hi;
            if (read_double("Новый LCL: ", &lcl) != 0 ||
                read_double("Новый Xmin (°C): ", &xmin) != 0 ||
                read_double("Новый Xmax (°C): ", &xmax) != 0 ||
                read_double("Новая нижняя граница штатного режима (°C): ", &lo) != 0 ||
                read_double("Новая верхняя граница штатного режима (°C): ", &hi) != 0) {
                puts("Ошибка ввода параметров — настройки не изменены.");
                break;
            }
            if (!isfinite(lcl) || !isfinite(xmin) || !isfinite(xmax) ||
                !isfinite(lo) || !isfinite(hi)) {
                puts("Некорректные границы — настройки не изменены.");
                break;
            }
            if (xmin < 0.0 || xmax <= xmin + 2.0 || lo <= xmin || hi >= xmax || hi <= lo) {
                puts("Некорректные границы — настройки не изменены.");
                break;
            }
            settings.lcl = lcl;
            settings.x_min = xmin;
            settings.x_max = xmax;
            settings.norm_lo = lo;
            settings.norm_hi = hi;
            puts("Настройки обновлены.");
            print_settings(&settings);
            break;
        }

        case 6:
            print_settings(&settings);
            break;

        default:
            puts("Неизвестный пункт меню.");
            break;
        }
    }
}
