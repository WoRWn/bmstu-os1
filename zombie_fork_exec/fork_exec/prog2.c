#include <stdio.h>

#define MAX_SIZE 10

int main(void)
{
    int n;

    printf("Введите размер матрицы для заполнения улиткой (1..10): ");
    fflush(stdout);

    if (scanf("%d", &n) != 1) {
        fprintf(stderr, "Input error.\n");
        return 1;
    }

    if (n < 1 || n > MAX_SIZE) {
        fprintf(stderr, "Input error.\n");
        return 1;
    }

    int matrix[MAX_SIZE][MAX_SIZE];

    int top = 0;
    int bottom = n - 1;
    int left = 0;
    int right = n - 1;
    int value = 1;

    while (top <= bottom && left <= right) {

        for (int j = left; j <= right; j++) {
            matrix[top][j] = value++;
        }
        top++;

        for (int i = top; i <= bottom; i++) {
            matrix[i][right] = value++;
        }
        right--;

        if (top <= bottom) {
            for (int j = right; j >= left; j--) {
                matrix[bottom][j] = value++;
            }
            bottom--;
        }

        if (left <= right) {
            for (int i = bottom; i >= top; i--) {
                matrix[i][left] = value++;
            }
            left++;
        }
    }

    printf("Матрица:\n");

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            printf("%4d", matrix[i][j]);
        }
        printf("\n");
    }

    return 0;
}
