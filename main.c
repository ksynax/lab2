#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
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

int isLetter(char c) {
    return c >= 'A' && c <= 'Z';
}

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
        } 
        else if (isLetter(c)) {
            int index = c - 'A';
            if (seen[index] == 0) {
                p->letters[p->letterCount] = c;
                p->letterCount++;
                seen[index] = 1;
            }
        } 
        
        //printf("c: %c, isLetter: %d\n", c, isLetter(c));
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
            if (isLetter(c)) {
                p->first[c - 'A'] = 1;
            }
        }
    }

    //printf("p->count: %d\n", p->count);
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
    if (isLetter(c)) {
        return p->digits[c - 'A'];
    }
    return c - '0';
}

int check(struct Puzzle *p) {
    int carry = 0;
    for (int column = 0; column < p->maxLength; column++) {
        int sum = carry;
        for (int row = 0; row < p->count - 1; row++) {
            sum += getDigit(p, getChar(p, row, column));
        }


        //printf("summa %d\n", sum);


        int digit = getDigit(p, getChar(p, p->count - 1, column));
        //printf("digit %d\n", digit);

        if (sum % 10 != digit) {
            return 0;
        }
        carry = sum / 10;
    }
    bool Flag;
    if (carry == 0){
        Flag = true;
    }

    else{
        Flag = false;
    }

    return Flag;
}

int search(struct Puzzle *p, int pos) {
    /* 
    if (pos == p->letterCount) {
        return 1;
    }
    */

    if (pos == p->letterCount) {
        return check(p);
    }

    int index = p->letters[pos] - 'A';
    for (int digit = 0; digit < 10; digit++) {
        if (p->used[digit] || (digit == 0 && p->first[index])) {
            continue;
        }


        p->digits[index] = digit;
        //printf("p->digits[%d] = %d\n", index, digit);

        p->used[digit] = 1;
        if (search(p, pos + 1)) {
            return 1;
        }
        
        //printf("p->digits[%d] = %d\n", index, digit);

        //Отмена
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


    if (!parse(copy, &p)) {
        free(copy);
        return NULL;
    }
    if (!search(&p, 0)) {
        free(copy);
        return NULL;
    }


    char *result = strdup(str);//создание копии

    for (int i = 0; result[i] != '\0'; i++) {
        if (isLetter(result[i])) {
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
