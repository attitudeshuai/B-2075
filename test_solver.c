#ifndef TEST_MODE
#define TEST_MODE
#endif
#include "main.c"

#include <assert.h>
#include <math.h>
#include <string.h>

#define FEPS 1e-9L
#define CAPTURE_BUF_SIZE 1024

static int ld_feq(long double a, long double b) {
    return fabsl(a - b) < FEPS;
}

static void capture_solve_to_buf(const char *input, char *buf, size_t bufsz) {
    const char *tmppath = "_test_out_tmp.txt";
    buf[0] = '\0';

    fflush(stdout);
    FILE *f = freopen(tmppath, "w", stdout);
    if (!f) return;
    solve_equation(input);
    fflush(stdout);
    freopen("CON", "w", stdout);

    FILE *rf = fopen(tmppath, "r");
    if (rf) {
        size_t n = fread(buf, 1, bufsz - 1, rf);
        buf[n] = '\0';
        fclose(rf);
    }
    remove(tmppath);
}

static int buf_contains(const char *buf, const char *needle) {
    return strstr(buf, needle) != NULL;
}

static int buf_extract_x(const char *buf, long double *x) {
    const char *p = strstr(buf, "x1 = x2 = ");
    if (p) {
        p += strlen("x1 = x2 = ");
        char *end = NULL;
        *x = strtold(p, &end);
        return end != p;
    }
    p = strstr(buf, "x = ");
    if (p) {
        p = strchr(p, '=');
        if (p) {
            p++;
            char *end = NULL;
            *x = strtold(p, &end);
            return end != p;
        }
    }
    return 0;
}

static int buf_extract_two_x(const char *buf, long double *x1, long double *x2) {
    const char *p = strstr(buf, "x1 = ");
    if (!p) return 0;
    p = strchr(p, '=');
    if (!p) return 0;
    p++;
    char *end = NULL;
    *x1 = strtold(p, &end);
    if (end == p) return 0;

    const char *q = strstr(end, "x2 = ");
    if (!q) return 0;
    q = strchr(q, '=');
    if (!q) return 0;
    q++;
    *x2 = strtold(q, &end);
    return end != q;
}

static void test_parse_linear_integer(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int ok = parse_equation("2*x + 3 = 11", &lhs, &rhs, &err, &err_pos);
    assert(ok == 1);
    assert(lhs.valid && rhs.valid);
    assert(ld_feq(lhs.a2, 0.0L));
    assert(ld_feq(lhs.a1, 2.0L));
    assert(ld_feq(lhs.a0, 3.0L));
    assert(ld_feq(rhs.a2, 0.0L));
    assert(ld_feq(rhs.a1, 0.0L));
    assert(ld_feq(rhs.a0, 11.0L));
}

static void test_parse_linear_rational(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int ok = parse_equation("0.5*x = 1.5", &lhs, &rhs, &err, &err_pos);
    assert(ok == 1);
    assert(lhs.valid && rhs.valid);
    assert(ld_feq(lhs.a1, 0.5L));
    assert(ld_feq(rhs.a0, 1.5L));
}

static void test_parse_quadratic_integer(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int ok = parse_equation("x*x - 5*x + 6 = 0", &lhs, &rhs, &err, &err_pos);
    assert(ok == 1);
    assert(lhs.valid && rhs.valid);
    assert(ld_feq(lhs.a2, 1.0L));
    assert(ld_feq(lhs.a1, -5.0L));
    assert(ld_feq(lhs.a0, 6.0L));
    assert(ld_feq(rhs.a0, 0.0L));
}

static void test_parse_quadratic_rational(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int ok = parse_equation("0.5*x*x + 1.5*x - 1 = 0", &lhs, &rhs, &err, &err_pos);
    assert(ok == 1);
    assert(lhs.valid && rhs.valid);
    assert(ld_feq(lhs.a2, 0.5L));
    assert(ld_feq(lhs.a1, 1.5L));
    assert(ld_feq(lhs.a0, -1.0L));
}

static void test_parse_with_parentheses(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int ok = parse_equation("(x+1)*(x-2) = 0", &lhs, &rhs, &err, &err_pos);
    assert(ok == 1);
    assert(lhs.valid && rhs.valid);
    assert(ld_feq(lhs.a2, 1.0L));
    assert(ld_feq(lhs.a1, -1.0L));
    assert(ld_feq(lhs.a0, -2.0L));
}

static void test_parse_negative_coefficients(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int ok = parse_equation("-x*x + -3*x + -2 = 0", &lhs, &rhs, &err, &err_pos);
    assert(ok == 1);
    assert(lhs.valid);
    assert(ld_feq(lhs.a2, -1.0L));
    assert(ld_feq(lhs.a1, -3.0L));
    assert(ld_feq(lhs.a0, -2.0L));
}

static void test_parse_division(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int ok = parse_equation("(x+2)/2 = 3", &lhs, &rhs, &err, &err_pos);
    assert(ok == 1);
    assert(lhs.valid && rhs.valid);
    assert(ld_feq(lhs.a1, 0.5L));
    assert(ld_feq(lhs.a0, 1.0L));
    assert(ld_feq(rhs.a0, 3.0L));
}

static void test_parse_rhs_has_x(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int ok = parse_equation("x*x + 2*x + 1 = x*x + 3", &lhs, &rhs, &err, &err_pos);
    assert(ok == 1);
    assert(lhs.valid && rhs.valid);
    assert(ld_feq(lhs.a2, 1.0L));
    assert(ld_feq(rhs.a2, 1.0L));
    assert(ld_feq(rhs.a0, 3.0L));
}

static void test_solve_equation_linear_integer(void) {
    char buf[CAPTURE_BUF_SIZE];
    capture_solve_to_buf("2*x + 3 = 11", buf, sizeof(buf));
    long double x = 0;
    assert(buf_extract_x(buf, &x));
    assert(ld_feq(x, 4.0L));
}

static void test_solve_equation_linear_rational(void) {
    char buf[CAPTURE_BUF_SIZE];
    capture_solve_to_buf("0.5*x = 1.5", buf, sizeof(buf));
    long double x = 0;
    assert(buf_extract_x(buf, &x));
    assert(ld_feq(x, 3.0L));
}

static void test_solve_equation_linear_negative_root(void) {
    char buf[CAPTURE_BUF_SIZE];
    capture_solve_to_buf("3*x = -9", buf, sizeof(buf));
    long double x = 0;
    assert(buf_extract_x(buf, &x));
    assert(ld_feq(x, -3.0L));
}

static void test_solve_equation_quadratic_two_integer_roots(void) {
    char buf[CAPTURE_BUF_SIZE];
    capture_solve_to_buf("x*x - 5*x + 6 = 0", buf, sizeof(buf));
    long double x1 = 0, x2 = 0;
    assert(buf_extract_two_x(buf, &x1, &x2));
    assert((ld_feq(x1, 3.0L) && ld_feq(x2, 2.0L)) ||
           (ld_feq(x1, 2.0L) && ld_feq(x2, 3.0L)));
}

static void test_solve_equation_quadratic_rational_roots(void) {
    char buf[CAPTURE_BUF_SIZE];
    capture_solve_to_buf("2*x*x - 3*x + 1 = 0", buf, sizeof(buf));
    long double x1 = 0, x2 = 0;
    assert(buf_extract_two_x(buf, &x1, &x2));
    assert((ld_feq(x1, 1.0L) && ld_feq(x2, 0.5L)) ||
           (ld_feq(x1, 0.5L) && ld_feq(x2, 1.0L)));
}

static void test_solve_equation_quadratic_repeated_root(void) {
    char buf[CAPTURE_BUF_SIZE];
    capture_solve_to_buf("x*x - 2*x + 1 = 0", buf, sizeof(buf));
    assert(buf_contains(buf, "x1 = x2 = "));
    long double x = 0;
    assert(buf_extract_x(buf, &x));
    assert(ld_feq(x, 1.0L));
}

static void test_solve_equation_quadratic_repeated_root_nontrivial(void) {
    char buf[CAPTURE_BUF_SIZE];
    capture_solve_to_buf("4*x*x + 4*x + 1 = 0", buf, sizeof(buf));
    assert(buf_contains(buf, "x1 = x2 = "));
    long double x = 0;
    assert(buf_extract_x(buf, &x));
    assert(ld_feq(x, -0.5L));
}

static void test_solve_equation_quadratic_no_real_roots(void) {
    char buf[CAPTURE_BUF_SIZE];
    capture_solve_to_buf("x*x + 1 = 0", buf, sizeof(buf));
    assert(buf_contains(buf, "无实数解"));
}

static void test_solve_equation_quadratic_no_real_roots_nontrivial(void) {
    char buf[CAPTURE_BUF_SIZE];
    capture_solve_to_buf("x*x + 2*x + 5 = 0", buf, sizeof(buf));
    assert(buf_contains(buf, "无实数解"));
    assert(buf_contains(buf, "-1.000000000000"));
    assert(buf_contains(buf, "2.000000000000"));
}

static void test_solve_equation_identity_infinite(void) {
    char buf[CAPTURE_BUF_SIZE];
    capture_solve_to_buf("x = x", buf, sizeof(buf));
    assert(buf_contains(buf, "无穷多解"));
}

static void test_solve_equation_contradiction_no_solution(void) {
    char buf[CAPTURE_BUF_SIZE];
    capture_solve_to_buf("0 = 5", buf, sizeof(buf));
    assert(buf_contains(buf, "无解"));
}

static void test_solve_equation_rhs_x_move(void) {
    char buf[CAPTURE_BUF_SIZE];
    capture_solve_to_buf("x*x + 2*x + 1 = x*x + 3", buf, sizeof(buf));
    long double x = 0;
    assert(buf_extract_x(buf, &x));
    assert(ld_feq(x, 1.0L));
}

static void test_solve_equation_error_no_equals(void) {
    char buf[CAPTURE_BUF_SIZE];
    capture_solve_to_buf("2*x + 3", buf, sizeof(buf));
    assert(buf[0] == '\0');
}

static void test_error_no_equals(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int ok = parse_equation("2*x + 3", &lhs, &rhs, &err, &err_pos);
    assert(ok == 0);
    assert(err != NULL);
}

static void test_error_missing_operator(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int ok = parse_equation("2x = 4", &lhs, &rhs, &err, &err_pos);
    assert(ok == 0);
    assert(err != NULL);
}

static void test_error_unrecognized_char(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int ok = parse_equation("x + # = 3", &lhs, &rhs, &err, &err_pos);
    assert(ok == 0);
    assert(err != NULL);
}

static void test_error_cubic_rejected(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int ok = parse_equation("x*x*x = 8", &lhs, &rhs, &err, &err_pos);
    assert(ok == 0);
    assert(err != NULL);
}

static void test_error_div_by_zero(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int ok = parse_equation("x / 0 = 3", &lhs, &rhs, &err, &err_pos);
    assert(ok == 0);
    assert(err != NULL);
}

static void test_error_div_by_x(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int ok = parse_equation("1 / x = 2", &lhs, &rhs, &err, &err_pos);
    assert(ok == 0);
    assert(err != NULL);
}

static void test_error_missing_closing_paren(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int ok = parse_equation("(x + 1 = 3", &lhs, &rhs, &err, &err_pos);
    assert(ok == 0);
    assert(err != NULL);
}

static void test_error_empty_input(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int ok = parse_equation("= 5", &lhs, &rhs, &err, &err_pos);
    assert(ok == 0);
    assert(err != NULL);
}

static void test_error_trailing_content(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int ok = parse_equation("x = 1 abc", &lhs, &rhs, &err, &err_pos);
    assert(ok == 0);
    assert(err != NULL);
}

static void test_poly_add_normal(void) {
    Poly a = make_poly(1.0L, 2.0L, 3.0L);
    Poly b = make_poly(4.0L, 5.0L, 6.0L);
    Poly r = poly_add(a, b);

    assert(r.valid);
    assert(ld_feq(r.a2, 5.0L));
    assert(ld_feq(r.a1, 7.0L));
    assert(ld_feq(r.a0, 9.0L));
}

static void test_poly_add_invalid_operand(void) {
    Poly a = make_poly(1.0L, 2.0L, 3.0L);
    Poly b = make_invalid();
    Poly r = poly_add(a, b);

    assert(!r.valid);
}

static void test_poly_sub_normal(void) {
    Poly a = make_poly(5.0L, 3.0L, 7.0L);
    Poly b = make_poly(2.0L, 1.0L, 4.0L);
    Poly r = poly_sub(a, b);

    assert(r.valid);
    assert(ld_feq(r.a2, 3.0L));
    assert(ld_feq(r.a1, 2.0L));
    assert(ld_feq(r.a0, 3.0L));
}

static void test_poly_mul_quadratic_result(void) {
    Poly a = make_poly(0.0L, 1.0L, 2.0L);
    Poly b = make_poly(0.0L, 1.0L, -3.0L);
    Poly r = poly_mul(a, b);

    assert(r.valid);
    assert(ld_feq(r.a2, 1.0L));
    assert(ld_feq(r.a1, -1.0L));
    assert(ld_feq(r.a0, -6.0L));
}

static void test_poly_mul_cubic_rejected(void) {
    Poly a = make_poly(1.0L, 0.0L, 0.0L);
    Poly b = make_poly(1.0L, 0.0L, 0.0L);
    Poly r = poly_mul(a, b);

    assert(!r.valid);
}

static void test_poly_div_by_constant(void) {
    Poly a = make_poly(0.0L, 2.0L, 4.0L);
    Poly b = make_poly(0.0L, 0.0L, 2.0L);
    Poly r = poly_div(a, b);

    assert(r.valid);
    assert(ld_feq(r.a1, 1.0L));
    assert(ld_feq(r.a0, 2.0L));
}

static void test_poly_div_by_x_rejected(void) {
    Poly a = make_poly(0.0L, 1.0L, 0.0L);
    Poly b = make_poly(0.0L, 1.0L, 0.0L);
    Poly r = poly_div(a, b);

    assert(!r.valid);
}

static void test_nearly_zero_small_value(void) {
    assert(nearly_zero(0.0L));
    assert(nearly_zero(1e-13L));
    assert(!nearly_zero(1e-11L));
}

static void test_nearly_zero_small_negative(void) {
    assert(nearly_zero(-1e-13L));
    assert(!nearly_zero(-1e-11L));
}

static void test_make_poly_normal(void) {
    Poly p = make_poly(2.0L, 3.0L, 4.0L);
    assert(p.valid == 1);
    assert(ld_feq(p.a2, 2.0L));
    assert(ld_feq(p.a1, 3.0L));
    assert(ld_feq(p.a0, 4.0L));
}

static void test_make_invalid_zeroed(void) {
    Poly p = make_invalid();
    assert(p.valid == 0);
    assert(ld_feq(p.a2, 0.0L));
    assert(ld_feq(p.a1, 0.0L));
    assert(ld_feq(p.a0, 0.0L));
}

static void test_hint_for_error_all_known_errors(void) {
    assert(hint_for_error("等式中必须包含 '='") != NULL);
    assert(hint_for_error("缺少运算符（例如 2x 请写成 2*x）") != NULL);
    assert(hint_for_error("缺少右括号 ')'") != NULL);
    assert(hint_for_error("无法识别的字符") != NULL);
    assert(hint_for_error("出现三次及以上项，当前仅支持二次方程") != NULL);
    assert(hint_for_error("除法非法（分母含 x 或为 0）") != NULL);
    assert(hint_for_error("表达式意外结束") != NULL);
    assert(hint_for_error("这里需要一个数字") != NULL);
    assert(hint_for_error("等式尾部存在无法解析的内容") != NULL);
}

static void test_hint_for_error_unknown_fallback(void) {
    assert(hint_for_error("some unknown error") != NULL);
}

int main(void) {
    printf("=== Running unit tests for equation solver ===\n\n");

    printf("[parse] basic parsing tests\n");
    test_parse_linear_integer();
    test_parse_linear_rational();
    test_parse_quadratic_integer();
    test_parse_quadratic_rational();
    test_parse_with_parentheses();
    test_parse_negative_coefficients();
    test_parse_division();
    test_parse_rhs_has_x();
    printf("  all passed\n");

    printf("[solve_equation] end-to-end tests via output capture\n");
    test_solve_equation_linear_integer();
    test_solve_equation_linear_rational();
    test_solve_equation_linear_negative_root();
    test_solve_equation_quadratic_two_integer_roots();
    test_solve_equation_quadratic_rational_roots();
    test_solve_equation_quadratic_repeated_root();
    test_solve_equation_quadratic_repeated_root_nontrivial();
    test_solve_equation_quadratic_no_real_roots();
    test_solve_equation_quadratic_no_real_roots_nontrivial();
    test_solve_equation_identity_infinite();
    test_solve_equation_contradiction_no_solution();
    test_solve_equation_rhs_x_move();
    test_solve_equation_error_no_equals();
    printf("  all passed\n");

    printf("[error] parse error tests\n");
    test_error_no_equals();
    test_error_missing_operator();
    test_error_unrecognized_char();
    test_error_cubic_rejected();
    test_error_div_by_zero();
    test_error_div_by_x();
    test_error_missing_closing_paren();
    test_error_empty_input();
    test_error_trailing_content();
    printf("  all passed\n");

    printf("[poly] polynomial arithmetic tests\n");
    test_poly_add_normal();
    test_poly_add_invalid_operand();
    test_poly_sub_normal();
    test_poly_mul_quadratic_result();
    test_poly_mul_cubic_rejected();
    test_poly_div_by_constant();
    test_poly_div_by_x_rejected();
    printf("  all passed\n");

    printf("[util] utility function tests\n");
    test_nearly_zero_small_value();
    test_nearly_zero_small_negative();
    test_make_poly_normal();
    test_make_invalid_zeroed();
    test_hint_for_error_all_known_errors();
    test_hint_for_error_unknown_fallback();
    printf("  all passed\n");

    printf("\n=== All tests passed! ===\n");
    return 0;
}
