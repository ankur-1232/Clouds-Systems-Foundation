#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <windows.h>

#define ROWS 10000000

typedef struct {
    int user_id;
    int region;
    int amount;
} Row;

double get_time() {
    static LARGE_INTEGER freq;
    LARGE_INTEGER counter;
    if (!freq.QuadPart)
        QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart / freq.QuadPart;
}

int main() {

    srand(time(NULL));

    // Row-based storage
    Row* table = malloc(sizeof(Row) * ROWS);

    // Column-based storage
    int* col_user = malloc(sizeof(int) * ROWS);
    int* col_region = malloc(sizeof(int) * ROWS);
    int* col_amount = malloc(sizeof(int) * ROWS);

    for (int i = 0; i < ROWS; i++) {
        int uid = rand() % 1000;
        int region = rand() % 10;
        int amount = rand() % 100;

        table[i].user_id = uid;
        table[i].region = region;
        table[i].amount = amount;

        col_user[i] = uid;
        col_region[i] = region;
        col_amount[i] = amount;
    }

    // Query: sum(amount) where region == 3

    double start = get_time();
    long long sum_row = 0;
    for (int i = 0; i < ROWS; i++) {
        if (table[i].region == 3)
            sum_row += table[i].amount;
    }
    double end = get_time();

    printf("Row store time: %f sec\n", end - start);

    start = get_time();
    long long sum_col = 0;
    for (int i = 0; i < ROWS; i++) {
        if (col_region[i] == 3)
            sum_col += col_amount[i];
    }
    end = get_time();

    printf("Column store time: %f sec\n", end - start);

    printf("Row sum: %lld | Column sum: %lld\n",
           sum_row, sum_col);

    free(table);
    free(col_user);
    free(col_region);
    free(col_amount);

    return 0;
}
