#include <assert.h>
#include <stdio.h>
#include <math.h>

#include "solver.h"

#define TEST_EPS 1e-6L

static int nearly_equal(long double a, long double b) {
    return fabsl(a - b) < TEST_EPS;
}

static void test_linear_integer_solution(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int rc = parse_equation("2*x + 3 = 7", &lhs, &rhs, &err, &err_pos);
    assert(rc == 1);
    assert(err == NULL);

    long double A = lhs.a2 - rhs.a2;
    long double B = lhs.a1 - rhs.a1;
    long double C = lhs.a0 - rhs.a0;

    assert(nearly_zero(A));
    assert(nearly_equal(B, 2.0L));
    assert(nearly_equal(C, -4.0L));

    long double x = -C / B;
    assert(nearly_equal(x, 2.0L));
}

static void test_linear_rational_solution(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int rc = parse_equation("3*x = 2", &lhs, &rhs, &err, &err_pos);
    assert(rc == 1);
    assert(err == NULL);

    long double A = lhs.a2 - rhs.a2;
    long double B = lhs.a1 - rhs.a1;
    long double C = lhs.a0 - rhs.a0;

    assert(nearly_zero(A));
    long double x = -C / B;
    assert(nearly_equal(x, 2.0L / 3.0L));
}

static void test_linear_negative_coefficient(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int rc = parse_equation("-5*x + 10 = 0", &lhs, &rhs, &err, &err_pos);
    assert(rc == 1);

    long double B = lhs.a1 - rhs.a1;
    long double C = lhs.a0 - rhs.a0;
    long double x = -C / B;
    assert(nearly_equal(x, 2.0L));
}

static void test_linear_coefficient_b_is_zero_no_solution(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int rc = parse_equation("0*x + 5 = 3", &lhs, &rhs, &err, &err_pos);
    assert(rc == 1);

    long double A = lhs.a2 - rhs.a2;
    long double B = lhs.a1 - rhs.a1;
    long double C = lhs.a0 - rhs.a0;

    assert(nearly_zero(A));
    assert(nearly_zero(B));
    assert(!nearly_zero(C));
}

static void test_linear_coefficient_b_is_zero_infinite_solutions(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int rc = parse_equation("0*x + 4 = 4", &lhs, &rhs, &err, &err_pos);
    assert(rc == 1);

    long double A = lhs.a2 - rhs.a2;
    long double B = lhs.a1 - rhs.a1;
    long double C = lhs.a0 - rhs.a0;

    assert(nearly_zero(A));
    assert(nearly_zero(B));
    assert(nearly_zero(C));
}

static void test_quadratic_integer_solutions(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int rc = parse_equation("x*x - 5*x + 6 = 0", &lhs, &rhs, &err, &err_pos);
    assert(rc == 1);
    assert(err == NULL);

    long double A = lhs.a2 - rhs.a2;
    long double B = lhs.a1 - rhs.a1;
    long double C = lhs.a0 - rhs.a0;

    assert(nearly_equal(A, 1.0L));
    assert(nearly_equal(B, -5.0L));
    assert(nearly_equal(C, 6.0L));

    long double D = B * B - 4.0L * A * C;
    assert(D > EPS);

    long double sqrtD = sqrtl(D);
    long double denom = 2.0L * A;
    long double x1 = (-B + sqrtD) / denom;
    long double x2 = (-B - sqrtD) / denom;

    assert(nearly_equal(x1, 3.0L));
    assert(nearly_equal(x2, 2.0L));
}

static void test_quadratic_rational_solutions(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int rc = parse_equation("2*x*x - 5*x + 2 = 0", &lhs, &rhs, &err, &err_pos);
    assert(rc == 1);

    long double A = lhs.a2 - rhs.a2;
    long double B = lhs.a1 - rhs.a1;
    long double C = lhs.a0 - rhs.a0;

    long double D = B * B - 4.0L * A * C;
    assert(D > EPS);

    long double sqrtD = sqrtl(D);
    long double denom = 2.0L * A;
    long double x1 = (-B + sqrtD) / denom;
    long double x2 = (-B - sqrtD) / denom;

    assert(nearly_equal(x1, 2.0L));
    assert(nearly_equal(x2, 0.5L));
}

static void test_quadratic_repeated_root(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int rc = parse_equation("x*x - 4*x + 4 = 0", &lhs, &rhs, &err, &err_pos);
    assert(rc == 1);

    long double A = lhs.a2 - rhs.a2;
    long double B = lhs.a1 - rhs.a1;
    long double C = lhs.a0 - rhs.a0;

    long double D = B * B - 4.0L * A * C;
    assert(nearly_zero(D));

    long double x = -B / (2.0L * A);
    assert(nearly_equal(x, 2.0L));
}

static void test_quadratic_no_real_roots(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int rc = parse_equation("x*x + x + 1 = 0", &lhs, &rhs, &err, &err_pos);
    assert(rc == 1);

    long double A = lhs.a2 - rhs.a2;
    long double B = lhs.a1 - rhs.a1;
    long double C = lhs.a0 - rhs.a0;

    long double D = B * B - 4.0L * A * C;
    assert(D < -EPS);
}

static void test_quadratic_leading_coefficient_zero(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int rc = parse_equation("0*x*x + 3*x + 6 = 0", &lhs, &rhs, &err, &err_pos);
    assert(rc == 1);

    long double A = lhs.a2 - rhs.a2;
    long double B = lhs.a1 - rhs.a1;
    long double C = lhs.a0 - rhs.a0;

    assert(nearly_zero(A));
    assert(!nearly_zero(B));
    long double x = -C / B;
    assert(nearly_equal(x, -2.0L));
}

static void test_invalid_missing_equals(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int rc = parse_equation("2*x + 3", &lhs, &rhs, &err, &err_pos);
    assert(rc == 0);
    assert(err != NULL);
}

static void test_invalid_cubic_term(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int rc = parse_equation("x*x*x - 1 = 0", &lhs, &rhs, &err, &err_pos);
    assert(rc == 0);
    assert(err != NULL);
}

static void test_invalid_division_by_x(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int rc = parse_equation("1/x = 2", &lhs, &rhs, &err, &err_pos);
    assert(rc == 0);
    assert(err != NULL);
}

static void test_invalid_division_by_zero(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int rc = parse_equation("x/0 = 1", &lhs, &rhs, &err, &err_pos);
    assert(rc == 0);
    assert(err != NULL);
}

static void test_invalid_unrecognized_char(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int rc = parse_equation("2*x + $ = 5", &lhs, &rhs, &err, &err_pos);
    assert(rc == 0);
    assert(err != NULL);
}

static void test_invalid_missing_parenthesis(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int rc = parse_equation("(x + 1 = 3", &lhs, &rhs, &err, &err_pos);
    assert(rc == 0);
    assert(err != NULL);
}

static void test_invalid_empty_expression(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int rc = parse_equation("= 5", &lhs, &rhs, &err, &err_pos);
    assert(rc == 0);
    assert(err != NULL);
}

static void test_invalid_trailing_content(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int rc = parse_equation("x = 2 abc", &lhs, &rhs, &err, &err_pos);
    assert(rc == 0);
    assert(err != NULL);
}

static void test_linear_with_parentheses(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int rc = parse_equation("2*(x + 3) = 10", &lhs, &rhs, &err, &err_pos);
    assert(rc == 1);

    long double B = lhs.a1 - rhs.a1;
    long double C = lhs.a0 - rhs.a0;
    long double x = -C / B;
    assert(nearly_equal(x, 2.0L));
}

static void test_quadratic_with_parentheses(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int rc = parse_equation("(x - 2)*(x - 3) = 0", &lhs, &rhs, &err, &err_pos);
    assert(rc == 1);

    long double A = lhs.a2 - rhs.a2;
    long double B = lhs.a1 - rhs.a1;
    long double C = lhs.a0 - rhs.a0;

    long double D = B * B - 4.0L * A * C;
    long double sqrtD = sqrtl(D);
    long double denom = 2.0L * A;
    long double x1 = (-B + sqrtD) / denom;
    long double x2 = (-B - sqrtD) / denom;

    assert(nearly_equal(x1, 3.0L) || nearly_equal(x1, 2.0L));
    assert(nearly_equal(x2, 3.0L) || nearly_equal(x2, 2.0L));
}

static void test_linear_with_fraction(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int rc = parse_equation("x/2 + 1 = 3", &lhs, &rhs, &err, &err_pos);
    assert(rc == 1);

    long double B = lhs.a1 - rhs.a1;
    long double C = lhs.a0 - rhs.a0;
    long double x = -C / B;
    assert(nearly_equal(x, 4.0L));
}

static void test_quadratic_negative_discriminant(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int rc = parse_equation("2*x*x + 3*x + 2 = 0", &lhs, &rhs, &err, &err_pos);
    assert(rc == 1);

    long double A = lhs.a2 - rhs.a2;
    long double B = lhs.a1 - rhs.a1;
    long double C = lhs.a0 - rhs.a0;

    long double D = B * B - 4.0L * A * C;
    assert(D < -EPS);
}

static void test_linear_decimal_coefficients(void) {
    Poly lhs, rhs;
    const char *err = NULL;
    size_t err_pos = 0;

    int rc = parse_equation("0.5*x + 1.5 = 2.5", &lhs, &rhs, &err, &err_pos);
    assert(rc == 1);

    long double B = lhs.a1 - rhs.a1;
    long double C = lhs.a0 - rhs.a0;
    long double x = -C / B;
    assert(nearly_equal(x, 2.0L));
}

int main(void) {
    printf("Running unit tests for equation solver...\n\n");

    test_linear_integer_solution();
    printf("✓ test_linear_integer_solution passed\n");

    test_linear_rational_solution();
    printf("✓ test_linear_rational_solution passed\n");

    test_linear_negative_coefficient();
    printf("✓ test_linear_negative_coefficient passed\n");

    test_linear_coefficient_b_is_zero_no_solution();
    printf("✓ test_linear_coefficient_b_is_zero_no_solution passed\n");

    test_linear_coefficient_b_is_zero_infinite_solutions();
    printf("✓ test_linear_coefficient_b_is_zero_infinite_solutions passed\n");

    test_quadratic_integer_solutions();
    printf("✓ test_quadratic_integer_solutions passed\n");

    test_quadratic_rational_solutions();
    printf("✓ test_quadratic_rational_solutions passed\n");

    test_quadratic_repeated_root();
    printf("✓ test_quadratic_repeated_root passed\n");

    test_quadratic_no_real_roots();
    printf("✓ test_quadratic_no_real_roots passed\n");

    test_quadratic_leading_coefficient_zero();
    printf("✓ test_quadratic_leading_coefficient_zero passed\n");

    test_invalid_missing_equals();
    printf("✓ test_invalid_missing_equals passed\n");

    test_invalid_cubic_term();
    printf("✓ test_invalid_cubic_term passed\n");

    test_invalid_division_by_x();
    printf("✓ test_invalid_division_by_x passed\n");

    test_invalid_division_by_zero();
    printf("✓ test_invalid_division_by_zero passed\n");

    test_invalid_unrecognized_char();
    printf("✓ test_invalid_unrecognized_char passed\n");

    test_invalid_missing_parenthesis();
    printf("✓ test_invalid_missing_parenthesis passed\n");

    test_invalid_empty_expression();
    printf("✓ test_invalid_empty_expression passed\n");

    test_invalid_trailing_content();
    printf("✓ test_invalid_trailing_content passed\n");

    test_linear_with_parentheses();
    printf("✓ test_linear_with_parentheses passed\n");

    test_quadratic_with_parentheses();
    printf("✓ test_quadratic_with_parentheses passed\n");

    test_linear_with_fraction();
    printf("✓ test_linear_with_fraction passed\n");

    test_quadratic_negative_discriminant();
    printf("✓ test_quadratic_negative_discriminant passed\n");

    test_linear_decimal_coefficients();
    printf("✓ test_linear_decimal_coefficients passed\n");

    printf("\n========================================\n");
    printf("All 23 tests passed successfully!\n");
    printf("========================================\n");

    return 0;
}
