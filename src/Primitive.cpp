#include "Primitive.h"
#include "Exception.h"
#include "Utility.h"

#include <algorithm>
#include <numeric>

using namespace Datum_Utility;
using namespace Math_Utility;

namespace
{
    bool is_numberDatum(const Datum &datum)
    {
        return datum.getType() == Datum_Type::D_Rational || datum.getType() == Datum_Type::D_Integer;
    }

    bool is_pairDatum(const Datum &datum)
    {
        return datum.getType() == Datum_Type::D_Pair;
    }

    bool is_numberDatums(const std::vector<Datum> &datums)
    {
        for (const auto &datum : datums)
            if (!is_numberDatum(datum))
                return false;
        return true;
    }

    bool is_pairDatums(const std::vector<Datum> &datums)
    {
        for (const auto &datum : datums)
            if (!is_pairDatum(datum))
                return false;
        return true;
    }

    Rational get_rationalNumber(Datum datum)
    {
        if (datum.getType() == Datum_Type::D_Rational)
        {
            auto r = std::static_pointer_cast<RationalNumberDatum>(datum.base)->value;
            return {r.first, r.second};
        }
        else if (datum.getType() == Datum_Type::D_Integer)
            return {std::static_pointer_cast<IntegerDatum>(datum.base)->value, 1};
        else
            throw SchemeException::Evaluator_Error("Using get_rationalNumber for wrong datum");
    }

    Datum make_numberDatum(Rational num)
    {
        num = canceling(num);
        if (!isInt(num.numerator) || !isInt(num.denominator))
            throw SchemeException::Evaluator_Error("Out of the range of int32");
        if (num.denominator == 1)
            return make_datum<int, Datum_Type::D_Integer>(static_cast<int>(num.numerator));
        return make_datum<std::pair<int, int>, Datum_Type::D_Rational>({num.numerator, num.denominator});
    }

}
namespace Primitive
{
    Datum arithmetic_add(const std::vector<Datum> &datums)
    {
        if (!is_numberDatums(datums))
            throw SchemeException::Unexpected_Type("Arguments for + must be number");

        Rational sum = {0, 1};
        for (const auto &datum : datums)
            sum = sum + get_rationalNumber(datum);
        return make_numberDatum(sum);
    }

    Datum arithmetic_minus(const std::vector<Datum> &datums)
    {
        if (datums.empty())
            throw SchemeException::Evaluator_Error("- expects at least one argument");
        if (!is_numberDatums(datums))
            throw SchemeException::Unexpected_Type("Arguments for - must be number");

        Rational dif = get_rationalNumber(datums[0]);
        if (datums.size() == 1) // 单元特殊处理
            return make_numberDatum(-dif);

        for (size_t index = 1; index < datums.size(); index++)
            dif = dif - get_rationalNumber(datums[index]);
        return make_numberDatum(dif);
    }

    Datum arithmetic_multiple(const std::vector<Datum> &datums)
    {
        if (!is_numberDatums(datums))
            throw SchemeException::Unexpected_Type("Arguments for * must be number");

        Rational mul = {1, 1};
        for (const auto &datum : datums)
            mul = mul * get_rationalNumber(datum);

        return make_numberDatum(mul);
    }

    Datum arithmetic_divide(const std::vector<Datum> &datums)
    {
        if (datums.empty())
            throw SchemeException::Evaluator_Error("/ expects at least one argument");
        if (!is_numberDatums(datums))
            throw SchemeException::Unexpected_Type("Arguments for / must be number");

        Rational div = get_rationalNumber(datums[0]);
        if (datums.size() == 1)
        {
            if (div == 0)
                throw SchemeException::Evaluator_Error("Divisor can't be zero");
            return make_numberDatum(1 / div);
        }

        for (size_t index = 1; index < datums.size(); index++)
        {
            if (get_rationalNumber(datums[index]) == 0)
                throw SchemeException::Evaluator_Error("Divisor can't be zero");
            div = div / get_rationalNumber(datums[index]);
        }
        return make_numberDatum(div);
    }

    Datum compare_equal(const std::vector<Datum> &datums)
    {
        if (datums.size() < 2)
            throw SchemeException::Unexpected_Type("= expects at least two arguments");
        if (!is_numberDatums(datums))
            throw SchemeException::Unexpected_Type("Arguments for = must be number");

        Rational num = get_rationalNumber(datums[0]);
        for (size_t index = 1; index < datums.size(); index++)
        {
            if (!(num == get_rationalNumber(datums[index])))
                return make_datum<bool, Datum_Type::D_Boolean>(false);
        }
        return make_datum<bool, Datum_Type::D_Boolean>(true);
    }

    Datum compare_lesser(const std::vector<Datum> &datums)
    {
        if (datums.size() < 2)
            throw SchemeException::Unexpected_Type("< expects at least two arguments");
        if (!is_numberDatums(datums))
            throw SchemeException::Unexpected_Type("Arguments for < must be number");

        Rational num = get_rationalNumber(datums[0]);
        for (size_t index = 1; index < datums.size(); index++)
        {
            if (!(num < get_rationalNumber(datums[index])))
                return make_datum<bool, Datum_Type::D_Boolean>(false);
        }
        return make_datum<bool, Datum_Type::D_Boolean>(true);
    }

    Datum compare_greater(const std::vector<Datum> &datums)
    {
        if (datums.size() < 2)
            throw SchemeException::Unexpected_Type("> expects at least two arguments");
        if (!is_numberDatums(datums))
            throw SchemeException::Unexpected_Type("Arguments for > must be number");

        Rational num = get_rationalNumber(datums[0]);
        for (size_t index = 1; index < datums.size(); index++)
        {
            if (!(num > get_rationalNumber(datums[index])))
                return make_datum<bool, Datum_Type::D_Boolean>(false);
        }
        return make_datum<bool, Datum_Type::D_Boolean>(true);
    }

    Datum compare_nogreater(const std::vector<Datum> &datums)
    {
        if (datums.size() < 2)
            throw SchemeException::Unexpected_Type("<= expects at least two arguments");
        if (!is_numberDatums(datums))
            throw SchemeException::Unexpected_Type("Arguments for <= must be number");

        Rational num = get_rationalNumber(datums[0]);
        for (size_t index = 1; index < datums.size(); index++)
        {
            if (!(num <= get_rationalNumber(datums[index])))
                return make_datum<bool, Datum_Type::D_Boolean>(false);
        }
        return make_datum<bool, Datum_Type::D_Boolean>(true);
    }

    Datum compare_nolesser(const std::vector<Datum> &datums)
    {
        if (datums.size() < 2)
            throw SchemeException::Unexpected_Type(">= expects at least two arguments");
        if (!is_numberDatums(datums))
            throw SchemeException::Unexpected_Type("Arguments for >= must be number");

        Rational num = get_rationalNumber(datums[0]);
        for (size_t index = 1; index < datums.size(); index++)
        {
            if (!(num >= get_rationalNumber(datums[index])))
                return make_datum<bool, Datum_Type::D_Boolean>(false);
        }
        return make_datum<bool, Datum_Type::D_Boolean>(true);
    }

    Datum list_cons(const std::vector<Datum> &datums)
    {
        if(datums.size()!=2)
            throw SchemeException::Unexpected_Type("cons expects exactly two arguments");
        return make_pairDatum(datums[0],datums[1]);
    }

    Datum list_car(const std::vector<Datum> &datums)
    {
        if(datums.size()!=1)
            throw SchemeException::Unexpected_Type("car expects exactly one argument");
        if(!is_pairDatum(datums[0]))
            throw SchemeException::Unexpected_Type("argument of car must be pair");
        return Get_Pair(datums[0]).first;
    }

    Datum list_cdr(const std::vector<Datum> &datums)
    {
        if(datums.size()!=1)
            throw SchemeException::Unexpected_Type("cdr expects exactly one argument");
        if(!is_pairDatum(datums[0]))
            throw SchemeException::Unexpected_Type("argument of cdr must be pair");
        return Get_Pair(datums[0]).second;
    }

    Datum list_list(const std::vector<Datum> &datums)
    {
        return make_proper_list(datums);
    }

    

}
