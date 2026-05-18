#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#include "solver.h"

static int streq_ignore_case(const char *a, const char *b) {
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return 0;
        }
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

static int is_blank_line(const char *s) {
    for (; *s != '\0'; s++) {
        if (!isspace((unsigned char)*s)) return 0;
    }
    return 1;
}

static void trim_newline(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) {
        s[n - 1] = '\0';
        n--;
    }
}

static void redraw_line(const char *prompt, const char *buf, size_t len, size_t cursor) {
    printf("\r%s%s", prompt, buf);
    printf("\x1b[K");
    if (len > cursor) {
        printf("\x1b[%zuD", len - cursor);
    }
    fflush(stdout);
}

static int read_line_interactive(const char *prompt, char *buf, size_t cap) {
    if (cap == 0) return -1;

    if (!isatty(STDIN_FILENO)) {
        printf("%s", prompt);
        fflush(stdout);
        if (!fgets(buf, cap, stdin)) return 0;
        trim_newline(buf);
        return 1;
    }

    struct termios oldt;
    if (tcgetattr(STDIN_FILENO, &oldt) != 0) {
        return -1;
    }
    struct termios raw = oldt;
    raw.c_lflag &= ~(ICANON | ECHO);
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) != 0) {
        return -1;
    }

    size_t len = 0;
    size_t cursor = 0;
    buf[0] = '\0';
    redraw_line(prompt, buf, len, cursor);

    while (1) {
        unsigned char c = 0;
        ssize_t nread = read(STDIN_FILENO, &c, 1);
        if (nread <= 0) {
            tcsetattr(STDIN_FILENO, TCSAFLUSH, &oldt);
            return 0;
        }

        if (c == '\n' || c == '\r') {
            buf[len] = '\0';
            printf("\n");
            tcsetattr(STDIN_FILENO, TCSAFLUSH, &oldt);
            return 1;
        }

        if (c == 4) {
            if (len == 0) {
                printf("\n");
                tcsetattr(STDIN_FILENO, TCSAFLUSH, &oldt);
                return 0;
            }
            continue;
        }

        if (c == 3) {
            printf("^C\n");
            tcsetattr(STDIN_FILENO, TCSAFLUSH, &oldt);
            return 0;
        }

        if (c == 127 || c == 8) {
            if (cursor > 0) {
                memmove(&buf[cursor - 1], &buf[cursor], len - cursor + 1);
                cursor--;
                len--;
                redraw_line(prompt, buf, len, cursor);
            }
            continue;
        }

        if (c == 27) {
            unsigned char seq1 = 0, seq2 = 0;
            if (read(STDIN_FILENO, &seq1, 1) <= 0) continue;
            if (read(STDIN_FILENO, &seq2, 1) <= 0) continue;
            if (seq1 == '[') {
                if (seq2 == 'D') {
                    if (cursor > 0) {
                        cursor--;
                        redraw_line(prompt, buf, len, cursor);
                    }
                } else if (seq2 == 'C') {
                    if (cursor < len) {
                        cursor++;
                        redraw_line(prompt, buf, len, cursor);
                    }
                }
            }
            continue;
        }

        if (isprint(c)) {
            if (len + 1 >= cap) continue;
            memmove(&buf[cursor + 1], &buf[cursor], len - cursor + 1);
            buf[cursor] = (char)c;
            cursor++;
            len++;
            redraw_line(prompt, buf, len, cursor);
        }
    }
}

int main(void) {
    char input[INPUT_MAX];

    printf("请输入包含 x 的等式（支持 + - * / 括号 分式，可解一元一次/二次方程）\n");
    printf("输入 exit / quit / q 退出程序。\n");

    while (1) {
        int rc = read_line_interactive("> ", input, sizeof(input));
        if (rc <= 0) {
            printf("已退出。\n");
            break;
        }

        if (is_blank_line(input)) {
            continue;
        }

        if (streq_ignore_case(input, "exit") || streq_ignore_case(input, "quit") ||
            streq_ignore_case(input, "q")) {
            printf("已退出。\n");
            break;
        }

        solve_equation(input);
    }

    return 0;
}
