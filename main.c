#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef TEST_MODE
#include <termios.h>
#include <unistd.h>
#endif

#define INPUT_MAX 2048
#define EPS 1e-12L

typedef struct {
    long double a2;  // coefficient of x^2
    long double a1;  // coefficient of x
    long double a0;  // constant term
    int valid;
} Poly;

typedef struct {
    const char *s;
    size_t pos;
    const char *err;
    size_t err_pos;
} Parser;

static void skip_spaces(Parser *p) {
    while (isspace((unsigned char)p->s[p->pos])) {
        p->pos++;
    }
}

static void set_error(Parser *p, const char *msg) {
    if (p->err == NULL) {
        p->err = msg;
        p->err_pos = p->pos;
    }
}

static Poly make_poly(long double a2, long double a1, long double a0) {
    Poly v;
    v.a2 = a2;
    v.a1 = a1;
    v.a0 = a0;
    v.valid = 1;
    return v;
}

static Poly make_invalid(void) {
    Poly v;
    v.a2 = 0.0L;
    v.a1 = 0.0L;
    v.a0 = 0.0L;
    v.valid = 0;
    return v;
}

static int nearly_zero(long double x) {
    return fabsl(x) < EPS;
}

static Poly poly_add(Poly l, Poly r) {
    if (!l.valid || !r.valid) return make_invalid();
    return make_poly(l.a2 + r.a2, l.a1 + r.a1, l.a0 + r.a0);
}

static Poly poly_sub(Poly l, Poly r) {
    if (!l.valid || !r.valid) return make_invalid();
    return make_poly(l.a2 - r.a2, l.a1 - r.a1, l.a0 - r.a0);
}

static Poly poly_mul(Poly l, Poly r) {
    if (!l.valid || !r.valid) return make_invalid();

    long double c4 = l.a2 * r.a2;
    long double c3 = l.a2 * r.a1 + l.a1 * r.a2;
    if (!nearly_zero(c4) || !nearly_zero(c3)) {
        return make_invalid();
    }

    long double c2 = l.a2 * r.a0 + l.a1 * r.a1 + l.a0 * r.a2;
    long double c1 = l.a1 * r.a0 + l.a0 * r.a1;
    long double c0 = l.a0 * r.a0;

    return make_poly(c2, c1, c0);
}

static Poly poly_div(Poly l, Poly r) {
    if (!l.valid || !r.valid) return make_invalid();

    if (!nearly_zero(r.a2) || !nearly_zero(r.a1)) {
        return make_invalid();
    }
    if (nearly_zero(r.a0)) {
        return make_invalid();
    }

    return make_poly(l.a2 / r.a0, l.a1 / r.a0, l.a0 / r.a0);
}

static Poly parse_expr(Parser *p);

static int accept(Parser *p, char ch) {
    skip_spaces(p);
    if (p->s[p->pos] == ch) {
        p->pos++;
        return 1;
    }
    return 0;
}

static Poly parse_number(Parser *p) {
    skip_spaces(p);
    char *end = NULL;
    long double val = strtold(p->s + p->pos, &end);
    if (end == p->s + p->pos) {
        set_error(p, "这里需要一个数字");
        return make_invalid();
    }
    p->pos = (size_t)(end - p->s);
    return make_poly(0.0L, 0.0L, val);
}

static Poly parse_primary(Parser *p) {
    skip_spaces(p);

    char c = p->s[p->pos];
    if (c == '\0') {
        set_error(p, "表达式意外结束");
        return make_invalid();
    }

    if (c == '(') {
        p->pos++;
        Poly in = parse_expr(p);
        if (!in.valid) return in;
        if (!accept(p, ')')) {
            set_error(p, "缺少右括号 ')'");
            return make_invalid();
        }
        return in;
    }

    if (c == 'x' || c == 'X') {
        p->pos++;
        return make_poly(0.0L, 1.0L, 0.0L);
    }

    if (isdigit((unsigned char)c) || c == '.') {
        return parse_number(p);
    }

    set_error(p, "无法识别的字符");
    return make_invalid();
}

static Poly parse_factor(Parser *p) {
    skip_spaces(p);
    if (accept(p, '+')) {
        return parse_factor(p);
    }
    if (accept(p, '-')) {
        Poly v = parse_factor(p);
        if (!v.valid) return v;
        return make_poly(-v.a2, -v.a1, -v.a0);
    }
    return parse_primary(p);
}

static Poly parse_term(Parser *p) {
    Poly left = parse_factor(p);
    if (!left.valid) return left;

    while (1) {
        if (accept(p, '*')) {
            size_t op_pos = p->pos - 1;
            Poly right = parse_factor(p);
            left = poly_mul(left, right);
            if (!left.valid) {
                p->pos = op_pos;
                set_error(p, "出现三次及以上项，当前仅支持二次方程");
                return left;
            }
            continue;
        }
        if (accept(p, '/')) {
            size_t op_pos = p->pos - 1;
            Poly right = parse_factor(p);
            left = poly_div(left, right);
            if (!left.valid) {
                p->pos = op_pos;
                set_error(p, "除法非法（分母含 x 或为 0）");
                return left;
            }
            continue;
        }
        break;
    }

    return left;
}

static Poly parse_expr(Parser *p) {
    Poly left = parse_term(p);
    if (!left.valid) return left;

    while (1) {
        if (accept(p, '+')) {
            Poly right = parse_term(p);
            left = poly_add(left, right);
            continue;
        }
        if (accept(p, '-')) {
            Poly right = parse_term(p);
            left = poly_sub(left, right);
            continue;
        }
        break;
    }

    return left;
}

static int parse_equation(const char *input, Poly *lhs, Poly *rhs, const char **err, size_t *err_pos) {
    Parser p;
    p.s = input;
    p.pos = 0;
    p.err = NULL;
    p.err_pos = 0;

    *lhs = parse_expr(&p);
    if (!lhs->valid) {
        *err = p.err ? p.err : "左侧表达式解析失败";
        *err_pos = p.err_pos;
        return 0;
    }

    if (!accept(&p, '=')) {
        char c = p.s[p.pos];
        if (c == 'x' || c == 'X' || c == '(' || isdigit((unsigned char)c) || c == '.') {
            set_error(&p, "缺少运算符（例如 2x 请写成 2*x）");
        } else {
            set_error(&p, "等式中必须包含 '='");
        }
        *err = p.err;
        *err_pos = p.err_pos;
        return 0;
    }

    *rhs = parse_expr(&p);
    if (!rhs->valid) {
        *err = p.err ? p.err : "右侧表达式解析失败";
        *err_pos = p.err_pos;
        return 0;
    }

    skip_spaces(&p);
    if (p.s[p.pos] != '\0' && p.s[p.pos] != '\n') {
        set_error(&p, "等式尾部存在无法解析的内容");
        *err = p.err;
        *err_pos = p.err_pos;
        return 0;
    }

    return 1;
}

static const char *hint_for_error(const char *err) {
    if (strcmp(err, "等式中必须包含 '='") == 0) {
        return "请补上 '='，例如: 2*x+3 = 11";
    }
    if (strcmp(err, "缺少运算符（例如 2x 请写成 2*x）") == 0) {
        return "请在数字与 x、括号之间写 '*'，如 2*x、3*(x+1)。";
    }
    if (strcmp(err, "缺少右括号 ')'") == 0) {
        return "检查括号是否成对出现。";
    }
    if (strcmp(err, "无法识别的字符") == 0) {
        return "仅支持数字、x、+ - * /、括号和等号。";
    }
    if (strcmp(err, "出现三次及以上项，当前仅支持二次方程") == 0) {
        return "请改写为一元一次或一元二次方程。";
    }
    if (strcmp(err, "除法非法（分母含 x 或为 0）") == 0) {
        return "分母必须是常数且不能为 0，例如可写成 (x+1)/2。";
    }
    if (strcmp(err, "表达式意外结束") == 0) {
        return "检查是否缺少数字、x 或右括号。";
    }
    if (strcmp(err, "这里需要一个数字") == 0) {
        return "数字示例: 3、-2、0.5。";
    }
    if (strcmp(err, "等式尾部存在无法解析的内容") == 0) {
        return "删除等式末尾多余字符。";
    }
    return "请检查输入格式后重试。";
}

static void print_error_context(const char *input, size_t err_pos) {
    size_t len = 0;
    while (input[len] != '\0' && input[len] != '\n') {
        len++;
    }
    if (err_pos > len) {
        err_pos = len;
    }

    fprintf(stderr, "输入: %.*s\n", (int)len, input);
    fprintf(stderr, "      ");
    for (size_t i = 0; i < err_pos; i++) {
        fputc(' ', stderr);
    }
    fprintf(stderr, "^\n");
    fprintf(stderr, "位置: 第 %zu 个字符附近\n", err_pos + 1);
}

#ifndef TEST_MODE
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
#endif

#ifndef TEST_MODE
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
#endif

static void solve_equation(const char *input) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    if (!parse_equation(input, &lhs, &rhs, &err, &err_pos)) {
        const char *msg = err ? err : "未知错误";
        fprintf(stderr, "输入有误: %s\n", msg);
        print_error_context(input, err_pos);
        fprintf(stderr, "建议: %s\n", hint_for_error(msg));
        return;
    }

    long double A = lhs.a2 - rhs.a2;
    long double B = lhs.a1 - rhs.a1;
    long double C = lhs.a0 - rhs.a0;

    if (nearly_zero(A)) {
        if (nearly_zero(B) && nearly_zero(C)) {
            printf("结果: 方程有无穷多解\n");
            return;
        }

        if (nearly_zero(B) && !nearly_zero(C)) {
            printf("结果: 方程无解\n");
            return;
        }

        long double x = -C / B;
        printf("结果: x = %.12Lf\n", x);
        return;
    }

    long double D = B * B - 4.0L * A * C;
    long double denom = 2.0L * A;

    if (D > EPS) {
        long double sqrtD = sqrtl(D);
        long double x1 = (-B + sqrtD) / denom;
        long double x2 = (-B - sqrtD) / denom;
        printf("结果: x1 = %.12Lf, x2 = %.12Lf\n", x1, x2);
        return;
    }

    if (nearly_zero(D)) {
        long double x = -B / denom;
        printf("结果: x1 = x2 = %.12Lf\n", x);
        return;
    }

    long double real = -B / denom;
    long double imag = fabsl(sqrtl(-D) / denom);
    printf("结果: 无实数解，复数解 x1 = %.12Lf + %.12Lfi, x2 = %.12Lf - %.12Lfi\n", real, imag, real, imag);
}

#ifndef TEST_MODE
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
#endif
