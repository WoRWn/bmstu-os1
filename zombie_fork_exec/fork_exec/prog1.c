#include <stdio.h>

int main(void)
{
    double eps;

    printf("Введите точность вычисления ряда (0 < eps < 1): ");
    fflush(stdout);

    if (scanf("%lf", &eps) != 1) {
        fprintf(stderr, "Input error.\n");
        return 1;
    }

    if (eps <= 0.0 || eps >= 1.0) {
        fprintf(stderr, "Input error.\n");
        return 1;
    }

    double sum = 1.0;
    double term = 1.0;
    int n = 1;

    do {
        term /= n;
        sum += term;
        n++;
    } while (term >= eps);

    printf("Сумма ряда = %.10f\n", sum);
    printf("Количество учтенных членов = %d\n", n);

    return 0;
}
