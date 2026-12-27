#include "processing.h"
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

int process_stream(FILE* fp, const Settings* settings, int interactive) {
    double x, q;
    int result, ch, valid_line, index = 0, good = 0, bad = 0, alarms = 0;
    state_t state;
    QArray qarr;
    Statistics st;

    if (fp == NULL || settings == NULL) {
        return 1;
    }

    qarray_init(&qarr);

    printf("\n  № |        X |        Q | Состояние\n");
    printf("----+----------+----------+-------------------------\n");

    while ((result = fscanf(fp, "%lf", &x)) != EOF) {
        int line_empty = 0;
        if (result == 0) {
            int first = fgetc(fp);
            int quit = interactive && (first == 'q' || first == 'Q');

            if (quit || first == EOF) {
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

        if (!is_x_valid(x, settings)) {
            printf("X = %.2f вне допустимого диапазона [%.2f; %.2f] — пропуск.\n",
                   x, settings->x_min, settings->x_max);
            bad++;
            continue;
        }

        if (calculate_q(x, &q) != 0) {
            printf("X = %.2f: ошибка вычисления Q — пропуск.\n", x);
            bad++;
            continue;
        }

        if (qarray_push(&qarr, q) != 0) {
            puts("Ошибка выделения памяти для накопления Q!");
            qarray_free(&qarr);
            return 1;
        }

        good++;
        index++;
        state = classify_state(x, q, settings);
        print_measurement(index, x, q, state);
        if (state == STATE_ALARM) {
            alarms++;
        }
    }

    if (ferror(fp)) {
        puts("Ошибка при чтении потока данных!");
        qarray_free(&qarr);
        return 1;
    }

    printf("\nКорректных измерений: %d, некорректных записей: %d, тревог: %d\n",
           good, bad, alarms);

    if (good >= STAT_TO) {
        if (statistics_calc(qarr.data, qarr.count, STAT_FROM, STAT_TO, &st) == 0) {
            statistics_print(&st);
        } else {
            puts("Не удалось рассчитать статистику!");
        }
    } else {
        printf("Для статистики Q[%d..%d] требуется не менее %d корректных измерений.\n",
               STAT_FROM, STAT_TO, STAT_TO);
    }

    qarray_free(&qarr);
    return 0;
}

int process_file(const char* fname, const Settings* settings) {
    FILE* fp = fopen(fname, "rt");
    int result;

    if (fp == NULL) {
        printf("Не удалось открыть файл «%s».\n", fname);
        return 1;
    }

    result = process_stream(fp, settings, 0);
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
    while (*endptr == ' ' || *endptr == '\t' || *endptr == '\r' || *endptr == '\n') {
        endptr++;
    }
    if (endptr == line || *endptr != '\0') {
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
    while (*endptr == ' ' || *endptr == '\t' || *endptr == '\r' || *endptr == '\n') {
        endptr++;
    }
    if (endptr == line || *endptr != '\0') {
        return 1;
    }
    *value = (int)v;
    return 0;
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

        case 1:
            fill_grid(x, N_MEAS, settings.x_min, settings.x_max);
            puts("\nРавномерная сетка X (N = 60):");
            printf("\n  № |        X |        Q | Состояние\n");
            printf("----+----------+----------+-------------------------\n");
            {
                QArray qarr;
                Statistics st;
                int alarms = 0;
                qarray_init(&qarr);
                for (i = 0; i < N_MEAS; i++) {
                    calculate_q(x[i], &q);
                    qarray_push(&qarr, q);
                    print_measurement(i + 1, x[i], q, classify_state(x[i], q, &settings));
                    if (classify_state(x[i], q, &settings) == STATE_ALARM) {
                        alarms++;
                    }
                }
                printf("\nКорректных измерений: %d, некорректных записей: 0, тревог: %d\n",
                       N_MEAS, alarms);
                if (statistics_calc(qarr.data, qarr.count, STAT_FROM, STAT_TO, &st) == 0) {
                    statistics_print(&st);
                }
                qarray_free(&qarr);
            }
            break;

        case 2:
            puts("\nВведите значения X по одному в строке. Для завершения введите q.");
            rc = process_stream(stdin, &settings, 1);
            break;

        case 3:
            rc = process_file("data.txt", &settings);
            break;

        case 4:
            printf("Введите имя файла (по умолчанию data.txt): ");
            if (fgets(fname, sizeof(fname), stdin) == NULL) {
                fname[0] = '\0';
            }
            fname[strcspn(fname, "\r\n")] = '\0';
            rc = process_file((fname[0] != '\0') ? fname : "data.txt", &settings);
            break;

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
