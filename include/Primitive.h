#ifndef SCHEME_PRO_PRIMITIVE_H
#define SCHEME_PRO_PRIMITIVE_H

#include "Datum.h"
#include "Evaluator.h"




namespace Primitive
{
    using namespace Datum_Utility;

    Datum arithmetic_add(const std::vector<Datum> &);
    Datum arithmetic_minus(const std::vector<Datum> &);
    Datum arithmetic_multiple(const std::vector<Datum> &);
    Datum arithmetic_divide(const std::vector<Datum> &);

    Datum compare_equal(const std::vector<Datum> &);
    Datum compare_lesser(const std::vector<Datum> &);
    Datum compare_greater(const std::vector<Datum> &);
    Datum compare_nogreater(const std::vector<Datum> &);
    Datum compare_nolesser(const std::vector<Datum> &);

    Datum list_cons(const std::vector<Datum> &);
    Datum list_car(const std::vector<Datum> &);
    Datum list_cdr(const std::vector<Datum> &);
    Datum list_list(const std::vector<Datum> &);

    Datum predicate_pair(const std::vector<Datum> &);
    Datum predicate_null(const std::vector<Datum> &);
    Datum predicate_list(const std::vector<Datum> &);
    Datum predicate_not(const std::vector<Datum> &);
    Datum predicate_boolean(const std::vector<Datum> &);
    Datum predicate_number(const std::vector<Datum> &);
    Datum predicate_symbol(const std::vector<Datum> &);
    Datum predicate_eq(const std::vector<Datum> &);
    Datum predicate_equal(const std::vector<Datum> &);

    Datum output_write(const std::vector<Datum> &);
    Datum output_newline(const std::vector<Datum> &);
}

#endif