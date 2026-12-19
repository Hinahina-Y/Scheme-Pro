#ifndef SCHEME_PRO_PRIMITIVE_H
#define SCHEME_PRO_PRIMITIVE_H

#include "Datum.h"
#include "Evaluator.h"

namespace Primitive
{
    Datum arithmetic_add(const std::vector<Datum> &);
    Datum arithmetic_minus(const std::vector<Datum> &);
    Datum arithmetic_multiple(const std::vector<Datum> &);
    Datum arithmetic_divide(const std::vector<Datum> &);

    Datum compare_equal(const std::vector<Datum> &);
    Datum compare_lesser(const std::vector<Datum> &);
    Datum compare_greater(const std::vector<Datum> &);
    Datum compare_nogreatFer(const std::vector<Datum> &);
    Datum compare_nolesser(const std::vector<Datum> &);

    Datum list_cons(const std::vector<Datum> &);
    Datum list_car(const std::vector<Datum> &);
    Datum list_cdr(const std::vector<Datum> &);
    Datum list_list(const std::vector<Datum> &);
}

#endif