#ifndef SOLVER_H
#define SOLVER_H

#include <stddef.h>

#define INPUT_MAX 2048
#define EPS 1e-12L

typedef struct {
    long double a2;
    long double a1;
    long double a0;
    int valid;
} Poly;

typedef struct {
    const char *s;
    size_t pos;
    const char *err;
    size_t err_pos;
} Parser;

void skip_spaces(Parser *p);
void set_error(Parser *p, const char *msg);
Poly make_poly(long double a2, long double a1, long double a0);
Poly make_invalid(void);
int nearly_zero(long double x);
Poly poly_add(Poly l, Poly r);
Poly poly_sub(Poly l, Poly r);
Poly poly_mul(Poly l, Poly r);
Poly poly_div(Poly l, Poly r);
int accept(Parser *p, char ch);
Poly parse_number(Parser *p);
Poly parse_primary(Parser *p);
Poly parse_factor(Parser *p);
Poly parse_term(Parser *p);
Poly parse_expr(Parser *p);
int parse_equation(const char *input, Poly *lhs, Poly *rhs, const char **err, size_t *err_pos);
const char *hint_for_error(const char *err);
void solve_equation(const char *input);

#endif
