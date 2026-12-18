#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <x86intrin.h>

struct Puzzle {
    char *words[8]; //указатели на слова по отдельности
    int length[8];
    int count;
    int maxLength;
    int digits[26];
    int used[10]; //занятые
    int first[26]; // первые буквы слова (0 присваивать нельзя)
    char letters[26];
    int letterCount;
};

int parse(char *str, struct Puzzle *p) {
    int seen[26] = {0};
    int n = 0;
    int equal = 0;
    p->words[0] = str;

    for (int i = 0; i < 26; i++) {
        p->digits[i] = -1;
    }

    for (int i = 0; str[i] != '\0'; i++) {
        char c = str[i];
        //printf("c: %c, isLetter: %d\n", c, (c >= 'A' && c <= 'Z'));
        if (c == '+' || c == '=') {
            if (equal || n == 7) {
                return 0;
            }
            if (c == '=') {
                equal = 1;
            }
            str[i] = '\0';
            n++;
            p->words[n] = str + i + 1;
            //printf("word %d: %s\n", n, p->words[n]);
        } 
        else if (c >= 'A' && c <= 'Z') {
            int index = c - 'A';
            if (seen[index] == 0) {
                p->letters[p->letterCount] = c;
                p->letterCount++;
                seen[index] = 1;
                //printf("letter %c, index %d\n", c, index);
            }
        }

        else if (c < '0' || c > '9') {
            return 0;
        }
    }
    p->count = n + 1;

    if (!equal || p->count < 3 || p->letterCount > 10) {
        return 0;
    }

    for (int i = 0; i < p->count; i++) {
        p->length[i] = strlen(p->words[i]);
        //printf("%s\n", p->words[i]);

        if (p->length[i] == 0) {
            return 0;
        }
        if (p->length[i] > p->maxLength) {
            p->maxLength = p->length[i];
        }
        //printf("p->length[%d]: %d\n", i, p->length[i]);
        char c = p->words[i][0];
        if (p->length[i] > 1) {
            if (c == '0') {
                return 0;
            }
            if (c >= 'A' && c <= 'Z') {
                p->first[c - 'A'] = 1;
            }
        }
    }
    //printf("p->count: %d\n", p->count);
    //printf("letterCount %d, maxLength %d\n", p->letterCount, p->maxLength);
    return 1;
}

char getChar(struct Puzzle *p, int word, int column) {
    int index = p->length[word] - 1 - column;
    if (index < 0) {
        return '0';
    }
    //printf("p->words[%d][%d]: %c\n", word, index, p->words[word][index]);
    return p->words[word][index];
}

int getDigit(struct Puzzle *p, char c) {
    if (c >= 'A' && c <= 'Z') {
        return p->digits[c - 'A'];
    }
    return c - '0';
}

int search(struct Puzzle *p, int column, int row, int sum) {
    //printf("column %d, row %d, sum %d\n", column, row, sum);

    /* 
    if (column == p->maxLength) {
        return 1;
    }
    */
    if (column == p->maxLength) {
        return sum == 0;
    }

    char c = getChar(p, row, column);
    int value = getDigit(p, c);
    //printf("c: %c, value: %d\n", c, value);

    // известные цифры складываем без рекурсии
    while (row < p->count - 1 && value != -1) {
        sum += value;
        row++;
        c = getChar(p, row, column);
        value = getDigit(p, c);
        //printf("row %d, sum %d, value %d\n", row, sum, value);
    }

    
    if (row == p->count - 1) {
        /* 
        int digit = sum % 10;
        int carry = 0;
        */

        //printf("summa %d\n", sum);
        int digit = sum % 10;
        int carry = sum / 10;
        //printf("digit %d\n", digit);
        //printf("carry %d\n", carry);

        /* 
        if (value != -1) {
            return search(p, column + 1, 0, carry);
        }
        */

        if (value != -1) {
            if (value != digit) {
                //printf("value %d != digit %d\n", value, digit);
                return 0;
            }
            return search(p, column + 1, 0, carry);
        }

        int index = c - 'A';
        if (p->used[digit] || (digit == 0 && p->first[index])) {
            return 0;
        }
        p->digits[index] = digit;
        //printf("p->digits[%d] = %d\n", index, digit);
        p->used[digit] = 1;
        if (search(p, column + 1, 0, carry)) {
            return 1;
        }
        //Отмена
        //printf("reset %c = %d\n", c, digit);
        p->digits[index] = -1;
        p->used[digit] = 0;
        return 0;
    }

    /* 
    if (value != -1) {
        return search(p, column + 1, 0, value);
    }
    */

    /*  для сравнения
    if (value != -1) {
        return search(p, column, row + 1, sum + value);
    }
    */

    int index = c - 'A';
    for (int digit = 0; digit < 10; digit++) {
        if (p->used[digit] || (digit == 0 && p->first[index])) {
            continue;
        }
        p->digits[index] = digit;
        //printf("p->digits[%d] = %d\n", index, digit);
        p->used[digit] = 1;
        if (search(p, column, row + 1, sum + digit)) {
            return 1;
        }
        //Отмена
        //printf("reset %c = %d\n", c, digit);
        p->digits[index] = -1;
        p->used[digit] = 0;
    }
    return 0;
}

char *solve(const char *str) {
    struct Puzzle p = {0};
    char *copy = malloc(strlen(str) + 1);
    int j = 0;
    //убираем пробелы
    for (int i = 0; str[i] != '\0'; i++) {
        if (!isspace((unsigned char)str[i])) {
            copy[j++] = str[i];
        }
    }
    copy[j] = '\0';
    //printf("copy: %s\n", copy);

    if (!parse(copy, &p)) {
        free(copy);
        return NULL;
    }

    //перебираем буквы 
    for (int i = 0; i < p.letterCount; i++) {
        int index = p.letters[i] - 'A';
        int digit;

        for (digit = 0; digit < 10; digit++) {
            if (p.used[digit] || (digit == 0 && p.first[index])) {
                continue;
            }

            struct Puzzle temp = p; //копия структуры
            temp.digits[index] = digit;
            temp.used[digit] = 1;
            //printf("%c = %d\n", p.letters[i], digit);

            /* 
            p.digits[index] = digit;
            p.used[digit] = 1;
            break;
            */

            if (search(&temp, 0, 0, 0)) {
                p.digits[index] = digit;
                p.used[digit] = 1;
                //printf("selected %c = %d\n", p.letters[i], digit);
                break;
            }
            //printf("skip %c = %d\n", p.letters[i], digit);
        }

        if (digit == 10) {
            free(copy);
            return NULL;
        }
    }

    if (!search(&p, 0, 0, 0)) {
        free(copy);
        return NULL;
    }

    char *result = strdup(str);//создание копии

    for (int i = 0; result[i] != '\0'; i++) {
        if (result[i] >= 'A' && result[i] <= 'Z') {
            result[i] = '0' + p.digits[result[i] - 'A'];
            //printf("result %s\n", result);
        }
    }
    free(copy);
    return result;
}

char *readPuzzle(FILE *file) {
    char *line = NULL;
    size_t size = 0;

    if (getline(&line, &size, file) == -1) {
        free(line);
        return NULL;
    }
    line[strcspn(line, "\r\n")] = '\0';
    //printf("line: %s\n", line);
    return line;
}

int main(void) {
    for (int i = 0; i < 10; i++) {
        printf("\nRun %d\n", i + 1);

        FILE *file = fopen("puzzles.txt", "r");
        char *line;

        while ((line = readPuzzle(file)) != NULL) {
            if (line[0] != '\0') {

                _mm_lfence();
                unsigned long long start = __rdtsc();
                _mm_lfence();

                char *result = solve(line);

                _mm_lfence();
                unsigned long long end = __rdtsc();
                _mm_lfence();

                if (result != NULL) {
                    printf("%s\n", result);
                    printf("Ticks: %llu\n", end - start);

                    free(result);
                }
            }
            free(line);
        }
        fclose(file);
    }

    return 0;
}
