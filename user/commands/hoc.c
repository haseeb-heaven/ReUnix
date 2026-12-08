/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 subset of the Research Unix V10 hoc calculator. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HOC_INPUT_CAPACITY 1024

static const char *hoc_input;
static size_t hoc_position;
static int hoc_error;
static double hoc_variables[26];

static void hoc_skip_space(void)
{
    while (hoc_input[hoc_position] == ' ' || hoc_input[hoc_position] == '\t') {
        hoc_position++;
    }
}

static int hoc_peek(void)
{
    hoc_skip_space();
    return (unsigned char)hoc_input[hoc_position];
}

static int hoc_take(int expected)
{
    if (hoc_peek() == expected) {
        hoc_position++;
        return 1;
    }
    return 0;
}

static double hoc_expression(void);

static double hoc_number(void)
{
    double value = 0.0;
    double scale = 0.1;
    int digits = 0;

    while (hoc_input[hoc_position] >= '0' && hoc_input[hoc_position] <= '9') {
        value = value * 10.0 + (double)(hoc_input[hoc_position] - '0');
        hoc_position++;
        digits++;
    }
    if (hoc_input[hoc_position] == '.') {
        hoc_position++;
        while (hoc_input[hoc_position] >= '0' && hoc_input[hoc_position] <= '9') {
            value += (double)(hoc_input[hoc_position] - '0') * scale;
            scale /= 10.0;
            hoc_position++;
            digits++;
        }
    }
    if (digits == 0) {
        hoc_error = 1;
    }
    return value;
}

static double hoc_sqrt(double value)
{
    double guess;

    if (value <= 0.0) {
        return 0.0;
    }
    guess = value > 1.0 ? value / 2.0 : 1.0;
    for (int i = 0; i < 24; i++) {
        guess = (guess + value / guess) / 2.0;
    }
    return guess;
}

static double hoc_call(const char *name)
{
    double argument = 0.0;

    if (hoc_take('(')) {
        argument = hoc_expression();
        (void)hoc_take(')');
    }
    if (strcmp(name, "sqrt") == 0) return hoc_sqrt(argument);
    if (strcmp(name, "abs") == 0) return argument < 0.0 ? -argument : argument;
    if (strcmp(name, "int") == 0) return (double)(long)argument;
    if (strcmp(name, "floor") == 0) {
        long truncated = (long)argument;
        return (argument < 0.0 && (double)truncated != argument) ? (double)(truncated - 1) : (double)truncated;
    }
    hoc_error = 1;
    return 0.0;
}

static double hoc_primary(void)
{
    int ch = hoc_peek();

    if (ch == '(') {
        double value;
        hoc_position++;
        value = hoc_expression();
        if (!hoc_take(')')) {
            hoc_error = 1;
        }
        return value;
    }
    if ((ch >= '0' && ch <= '9') || ch == '.') {
        return hoc_number();
    }
    if (ch >= 'a' && ch <= 'z') {
        char name[8];
        int length = 0;
        while ((hoc_input[hoc_position] >= 'a' && hoc_input[hoc_position] <= 'z') &&
               length < (int)sizeof(name) - 1) {
            name[length++] = hoc_input[hoc_position++];
        }
        name[length] = '\0';
        if (length == 1) {
            int index = name[0] - 'a';
            if (hoc_take('=')) {
                hoc_variables[index] = hoc_expression();
            }
            return hoc_variables[index];
        }
        return hoc_call(name);
    }
    hoc_error = 1;
    return 0.0;
}

static double hoc_unary(void)
{
    if (hoc_take('-')) {
        return -hoc_unary();
    }
    if (hoc_take('+')) {
        return hoc_unary();
    }
    return hoc_primary();
}

static double hoc_power(void)
{
    double base = hoc_unary();
    if (hoc_take('^')) {
        double exponent = hoc_power();
        double result = 1.0;
        int whole = (int)exponent;
        for (int i = 0; i < whole; i++) {
            result *= base;
        }
        if ((double)whole != exponent) {
            hoc_error = 1;
        }
        return result;
    }
    return base;
}

static double hoc_term(void)
{
    double value = hoc_power();
    for (;;) {
        if (hoc_take('*')) {
            value *= hoc_power();
        } else if (hoc_take('/')) {
            double divisor = hoc_power();
            if (divisor == 0.0) {
                hoc_error = 1;
                return 0.0;
            }
            value /= divisor;
        } else if (hoc_take('%')) {
            double divisor = hoc_power();
            if (divisor == 0.0) {
                hoc_error = 1;
                return 0.0;
            }
            value = (double)((long)value % (long)divisor);
        } else {
            return value;
        }
    }
}

static double hoc_expression(void)
{
    double value = hoc_term();
    for (;;) {
        if (hoc_take('+')) {
            value += hoc_term();
        } else if (hoc_take('-')) {
            value -= hoc_term();
        } else {
            return value;
        }
    }
}

static void hoc_print(double value)
{
    long whole;
    double fraction;

    if (value < 0.0) {
        putchar('-');
        value = -value;
    }
    whole = (long)value;
    fraction = value - (double)whole;
    printf("%ld", whole);
    if (fraction > 0.000001) {
        int digits = 0;
        putchar('.');
        while (fraction > 0.000001 && digits < 6) {
            int digit;
            fraction *= 10.0;
            digit = (int)fraction;
            putchar('0' + digit);
            fraction -= (double)digit;
            digits++;
        }
    }
    putchar('\n');
}

static int hoc_is_assignment(void)
{
    size_t position = hoc_position;

    while (hoc_input[position] == ' ' || hoc_input[position] == '\t') {
        position++;
    }
    if (hoc_input[position] < 'a' || hoc_input[position] > 'z') {
        return 0;
    }
    position++;
    if (hoc_input[position] >= 'a' && hoc_input[position] <= 'z') {
        return 0;
    }
    while (hoc_input[position] == ' ' || hoc_input[position] == '\t') {
        position++;
    }
    return hoc_input[position] == '=';
}

static void hoc_statement(void)
{
    hoc_skip_space();
    if (hoc_input[hoc_position] == '\0' || hoc_input[hoc_position] == ';') {
        if (hoc_input[hoc_position] == ';') {
            hoc_position++;
        }
        return;
    }
    if (strncmp(hoc_input + hoc_position, "print", 5) == 0) {
        hoc_position += 5;
        hoc_print(hoc_expression());
    } else {
        int assignment = hoc_is_assignment();
        double value = hoc_expression();

        if (!assignment) {
            hoc_print(value);
        }
    }
    if (hoc_error) {
        printf("error at column %d\n", (int)hoc_position);
        hoc_position = (size_t)strlen(hoc_input);
    }
    hoc_skip_space();
    if (hoc_input[hoc_position] == ';') {
        hoc_position++;
    }
}

static int hoc_run(FILE *fp)
{
    char line[HOC_INPUT_CAPACITY];

    while (fgets(line, (int)sizeof(line), fp) != NULL) {
        hoc_input = line;
        hoc_position = 0;
        hoc_error = 0;
        while (line[hoc_position] != '\0' && line[hoc_position] != '\n') {
            size_t before = hoc_position;
            hoc_statement();
            if (hoc_position == before) {
                break;
            }
        }
    }
    return 0;
}

int main(int argc, char **argv)
{
    int status = 0;

    if (argc <= 1) {
        return hoc_run(stdin);
    }
    for (int i = 1; i < argc; i++) {
        FILE *fp = fopen(argv[i], "r");
        if (fp == NULL) {
            fprintf(stderr, "hoc: cannot open %s\n", argv[i]);
            status = 1;
            continue;
        }
        (void)hoc_run(fp);
        fclose(fp);
    }
    return status;
}
