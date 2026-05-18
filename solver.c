#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "solver.h"

void skip_spaces(Parser *p) {
    while (isspace((unsigned char)p->s[p->pos])) {
        p->pos++;
    }
}

void set_error(Parser *p, const char *msg) {
    if (p->err == NULL) {
        p->err = msg;
        p->err_pos = p->pos;
    }
}

Poly make_poly(long double a2, long double a1, long double a0) {
    Poly v;
    v.a2 = a2;
    v.a1 = a1;
    v.a0 = a0;
    v.valid = 1;
    return v;
}

Poly make_invalid(void) {
    Poly v;
    v.a2 = 0.0L;
    v.a1 = 0.0L;
    v.a0 = 0.0L;
    v.valid = 0;
    return v;
}

int nearly_zero(long double x) {
    return fabsl(x) < EPS;
}

Poly poly_add(Poly l, Poly r) {
    if (!l.valid || !r.valid) return make_invalid();
    return make_poly(l.a2 + r.a2, l.a1 + r.a1, l.a0 + r.a0);
}

Poly poly_sub(Poly l, Poly r) {
    if (!l.valid || !r.valid) return make_invalid();
    return make_poly(l.a2 - r.a2, l.a1 - r.a1, l.a0 - r.a0);
}

Poly poly_mul(Poly l, Poly r) {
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

Poly poly_div(Poly l, Poly r) {
    if (!l.valid || !r.valid) return make_invalid();

    if (!nearly_zero(r.a2) || !nearly_zero(r.a1)) {
        return make_invalid();
    }
    if (nearly_zero(r.a0)) {
        return make_invalid();
    }

    return make_poly(l.a2 / r.a0, l.a1 / r.a0, l.a0 / r.a0);
}

int accept(Parser *p, char ch) {
    skip_spaces(p);
    if (p->s[p->pos] == ch) {
        p->pos++;
        return 1;
    }
    return 0;
}

Poly parse_number(Parser *p) {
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

Poly parse_primary(Parser *p) {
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

Poly parse_factor(Parser *p) {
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

Poly parse_term(Parser *p) {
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

Poly parse_expr(Parser *p) {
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

int parse_equation(const char *input, Poly *lhs, Poly *rhs, const char **err, size_t *err_pos) {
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

const char *hint_for_error(const char *err) {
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

void solve_equation(const char *input) {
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
