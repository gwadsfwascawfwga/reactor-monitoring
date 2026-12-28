#include "calculations.h"
#include <math.h>

int calculate_q(double x, double* q) {
    double d;

    if (q == NULL || !isfinite(x)) {
        return 1;
    }

    if (x < X_NORM_LO) {
        d = x - X_NORM_LO + 2.0;   /* ln(X - 35 + 2) = ln(X - 33), как в задании */
        if (d <= 0.0) {
            return 1;
        }
        *q = 4.0 * log(d) + 15.0;
    } else if (x <= X_NORM_HI) {
        d = x - 50.0;
        *q = (d * d) / 8.0 + 45.0;
    } else {
        *q = 2.0 * (x - X_NORM_HI) + 60.0;
    }

    return 0;
}

int is_x_valid(double x, const Settings* settings) {
    double log_arg;

    if (settings == NULL || !isfinite(x)) {
        return 0;
    }
    if (x < settings->x_min || x > settings->x_max) {
        return 0;
    }

    log_arg = x - X_NORM_LO + 2.0;   /* аргумент ln на левой ветви: X - 33 */
    if (x < X_NORM_LO && log_arg <= 0.0) {
        return 0;
    }

    return 1;
}

state_t classify_state(double x, double q, const Settings* settings) {
    if (settings == NULL) {
        return STATE_ALARM;
    }
    if (q < settings->lcl) {
        return STATE_ALARM;
    }
    if (x < settings->norm_lo || x > settings->norm_hi) {
        return STATE_WARNING;
    }
    return STATE_NORMAL;
}

void fill_grid(double x[], int n, double x_min, double x_max) {
    int i;
    double step;

    if (x == NULL || n <= 0) {
        return;
    }

    step = (n > 1) ? (x_max - x_min) / (double)(n - 1) : 0.0;
    for (i = 0; i < n; i++) {
        x[i] = x_min + (double)i * step;
    }
}

const char* state_name(state_t state) {
    switch (state) {
    case STATE_NORMAL:
        return "ШТАТНЫЙ РЕЖИМ";
    case STATE_WARNING:
        return "ОТКЛОНЕНИЕ ТЕХНОЛОГИИ";
    case STATE_ALARM:
        return "ТРЕВОГА (Q < LCL)";
    default:
        return "НЕИЗВЕСТНО";
    }
}
