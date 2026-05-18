#define TESTING
#include "main.c"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#define TOL 1e-9L

typedef enum {
    SOL_PARSE_ERROR,
    SOL_INFINITE,
    SOL_NONE,
    SOL_LINEAR,
    SOL_QUADRATIC_REAL,
    SOL_QUADRATIC_COMPLEX
} SolType;

typedef struct {
    SolType type;
    long double x1;
    long double x2;
    long double imag;
    const char *error_msg;
    size_t error_pos;
} SolResult;

static int ld_eq(long double a, long double b) {
    long double d = a - b;
    if (d < 0) d = -d;
    return d < TOL;
}

static int solve(const char *input, SolResult *r) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    r->type = SOL_PARSE_ERROR;
    r->x1 = 0.0L;
    r->x2 = 0.0L;
    r->imag = 0.0L;
    r->error_msg = NULL;
    r->error_pos = 0;

    if (!parse_equation(input, &lhs, &rhs, &err, &err_pos)) {
        r->error_msg = err ? err : "未知错误";
        r->error_pos = err_pos;
        return 0;
    }

    long double A = lhs.a2 - rhs.a2;
    long double B = lhs.a1 - rhs.a1;
    long double C = lhs.a0 - rhs.a0;

    if (nearly_zero(A)) {
        if (nearly_zero(B) && nearly_zero(C)) {
            r->type = SOL_INFINITE;
            return 1;
        }
        if (nearly_zero(B) && !nearly_zero(C)) {
            r->type = SOL_NONE;
            return 1;
        }
        r->type = SOL_LINEAR;
        r->x1 = -C / B;
        return 1;
    }

    long double D = B * B - 4.0L * A * C;
    long double denom = 2.0L * A;

    if (D > EPS) {
        long double sqrtD = sqrtl(D);
        r->type = SOL_QUADRATIC_REAL;
        r->x1 = (-B + sqrtD) / denom;
        r->x2 = (-B - sqrtD) / denom;
        return 1;
    }

    if (nearly_zero(D)) {
        r->type = SOL_QUADRATIC_REAL;
        r->x1 = -B / denom;
        r->x2 = r->x1;
        return 1;
    }

    r->type = SOL_QUADRATIC_COMPLEX;
    r->x1 = -B / denom;
    r->imag = fabsl(sqrtl(-D) / denom);
    return 1;
}

static void test_linear_integer_solution(void) {
    SolResult r;
    int ok = solve("2*x+3=7", &r);
    assert(ok);
    assert(r.type == SOL_LINEAR);
    assert(ld_eq(r.x1, 2.0L));
    printf("PASS: test_linear_integer_solution  (2*x+3=7 -> x=2)\n");
}

static void test_linear_rational_solution(void) {
    SolResult r;
    int ok = solve("2*x+1=0", &r);
    assert(ok);
    assert(r.type == SOL_LINEAR);
    assert(ld_eq(r.x1, -0.5L));
    printf("PASS: test_linear_rational_solution  (2*x+1=0 -> x=-0.5)\n");
}

static void test_linear_negative_solution(void) {
    SolResult r;
    int ok = solve("-x+5=8", &r);
    assert(ok);
    assert(r.type == SOL_LINEAR);
    assert(ld_eq(r.x1, -3.0L));
    printf("PASS: test_linear_negative_solution  (-x+5=8 -> x=-3)\n");
}

static void test_linear_decimal_coeff(void) {
    SolResult r;
    int ok = solve("0.5*x+1=0", &r);
    assert(ok);
    assert(r.type == SOL_LINEAR);
    assert(ld_eq(r.x1, -2.0L));
    printf("PASS: test_linear_decimal_coeff  (0.5*x+1=0 -> x=-2)\n");
}

static void test_quadratic_two_integer_roots(void) {
    SolResult r;
    int ok = solve("x*x-3*x+2=0", &r);
    assert(ok);
    assert(r.type == SOL_QUADRATIC_REAL);
    assert(ld_eq(r.x1, 2.0L));
    assert(ld_eq(r.x2, 1.0L));
    printf("PASS: test_quadratic_two_integer_roots  (x*x-3*x+2=0 -> x1=2,x2=1)\n");
}

static void test_quadratic_rational_roots(void) {
    SolResult r;
    int ok = solve("2*x*x-3*x+1=0", &r);
    assert(ok);
    assert(r.type == SOL_QUADRATIC_REAL);
    assert(ld_eq(r.x1, 1.0L));
    assert(ld_eq(r.x2, 0.5L));
    printf("PASS: test_quadratic_rational_roots  (2*x*x-3*x+1=0 -> x1=1,x2=0.5)\n");
}

static void test_quadratic_irrational_roots(void) {
    SolResult r;
    int ok = solve("x*x-2=0", &r);
    assert(ok);
    assert(r.type == SOL_QUADRATIC_REAL);
    assert(ld_eq(r.x1, sqrtl(2.0L)));
    assert(ld_eq(r.x2, -sqrtl(2.0L)));
    printf("PASS: test_quadratic_irrational_roots  (x*x-2=0 -> x1=sqrt(2),x2=-sqrt(2))\n");
}

static void test_boundary_a_zero_degenerate_linear(void) {
    SolResult r;
    int ok = solve("0*x*x+2*x=10", &r);
    assert(ok);
    assert(r.type == SOL_LINEAR);
    assert(ld_eq(r.x1, 5.0L));
    printf("PASS: test_boundary_a_zero_degenerate_linear  (0*x*x+2*x=10 -> x=5)\n");
}

static void test_boundary_no_solution(void) {
    SolResult r;
    int ok = solve("0*x+0=5", &r);
    assert(ok);
    assert(r.type == SOL_NONE);
    printf("PASS: test_boundary_no_solution  (0*x+0=5 -> 无解)\n");
}

static void test_boundary_infinite_solution(void) {
    SolResult r;
    int ok = solve("0*x+0=0", &r);
    assert(ok);
    assert(r.type == SOL_INFINITE);
    printf("PASS: test_boundary_infinite_solution  (0*x+0=0 -> 无穷多解)\n");
}

static void test_boundary_same_expr_both_sides(void) {
    SolResult r;
    int ok = solve("x+1=x+1", &r);
    assert(ok);
    assert(r.type == SOL_INFINITE);
    printf("PASS: test_boundary_same_expr_both_sides  (x+1=x+1 -> 无穷多解)\n");
}

static void test_boundary_discriminant_zero(void) {
    SolResult r;
    int ok = solve("x*x-4*x+4=0", &r);
    assert(ok);
    assert(r.type == SOL_QUADRATIC_REAL);
    assert(ld_eq(r.x1, 2.0L));
    assert(ld_eq(r.x2, 2.0L));
    printf("PASS: test_boundary_discriminant_zero  (x*x-4*x+4=0 -> x1=x2=2)\n");
}

static void test_boundary_discriminant_negative(void) {
    SolResult r;
    int ok = solve("x*x+2*x+5=0", &r);
    assert(ok);
    assert(r.type == SOL_QUADRATIC_COMPLEX);
    assert(ld_eq(r.x1, -1.0L));
    assert(ld_eq(r.imag, 2.0L));
    printf("PASS: test_boundary_discriminant_negative  (x*x+2*x+5=0 -> x=-1+2i)\n");
}

static void test_error_no_equals_sign(void) {
    SolResult r;
    int ok = solve("2*x+3", &r);
    assert(!ok);
    assert(r.type == SOL_PARSE_ERROR);
    assert(strcmp(r.error_msg, "等式中必须包含 '='") == 0);
    printf("PASS: test_error_no_equals_sign  (2*x+3 -> 缺少=号)\n");
}

static void test_error_empty_input(void) {
    SolResult r;
    int ok = solve("", &r);
    assert(!ok);
    assert(r.type == SOL_PARSE_ERROR);
    printf("PASS: test_error_empty_input  (\"\" -> 解析错误)\n");
}

static void test_error_unbalanced_paren(void) {
    SolResult r;
    int ok = solve("(2*x+3=5", &r);
    assert(!ok);
    assert(r.type == SOL_PARSE_ERROR);
    assert(strcmp(r.error_msg, "缺少右括号 ')'") == 0);
    printf("PASS: test_error_unbalanced_paren  ((2*x+3=5 -> 括号不匹配)\n");
}

static void test_error_non_numeric_char(void) {
    SolResult r;
    int ok = solve("a+b=0", &r);
    assert(!ok);
    assert(r.type == SOL_PARSE_ERROR);
    assert(strcmp(r.error_msg, "无法识别的字符") == 0);
    printf("PASS: test_error_non_numeric_char  (a+b=0 -> 无法识别的字符)\n");
}

static void test_error_division_by_zero(void) {
    SolResult r;
    int ok = solve("x/0=1", &r);
    assert(!ok);
    assert(r.type == SOL_PARSE_ERROR);
    assert(strcmp(r.error_msg, "除法非法（分母含 x 或为 0）") == 0);
    printf("PASS: test_error_division_by_zero  (x/0=1 -> 分母为0)\n");
}

static void test_error_missing_operator(void) {
    SolResult r;
    int ok = solve("2x+3=5", &r);
    assert(!ok);
    assert(r.type == SOL_PARSE_ERROR);
    assert(strcmp(r.error_msg, "缺少运算符（例如 2x 请写成 2*x）") == 0);
    printf("PASS: test_error_missing_operator  (2x+3=5 -> 缺少运算符)\n");
}

static void test_error_cubic_term(void) {
    SolResult r;
    int ok = solve("x*x*x=8", &r);
    assert(!ok);
    assert(r.type == SOL_PARSE_ERROR);
    assert(strcmp(r.error_msg, "出现三次及以上项，当前仅支持二次方程") == 0);
    printf("PASS: test_error_cubic_term  (x*x*x=8 -> 三次项错误)\n");
}

static void test_rhs_expression(void) {
    SolResult r;
    int ok = solve("x+1=2+3", &r);
    assert(ok);
    assert(r.type == SOL_LINEAR);
    assert(ld_eq(r.x1, 4.0L));
    printf("PASS: test_rhs_expression  (x+1=2+3 -> x=4)\n");
}

int main(void) {
    printf("Running unit tests for equation solver...\n\n");

    test_linear_integer_solution();
    test_linear_rational_solution();
    test_linear_negative_solution();
    test_linear_decimal_coeff();

    test_quadratic_two_integer_roots();
    test_quadratic_rational_roots();
    test_quadratic_irrational_roots();

    test_boundary_a_zero_degenerate_linear();
    test_boundary_no_solution();
    test_boundary_infinite_solution();
    test_boundary_same_expr_both_sides();
    test_boundary_discriminant_zero();
    test_boundary_discriminant_negative();

    test_error_no_equals_sign();
    test_error_empty_input();
    test_error_unbalanced_paren();
    test_error_non_numeric_char();
    test_error_division_by_zero();
    test_error_missing_operator();
    test_error_cubic_term();
    test_rhs_expression();

    printf("\nAll 21 tests passed!\n");
    return 0;
}
