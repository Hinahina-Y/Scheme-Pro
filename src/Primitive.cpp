#include "Primitive.h"
#include "Exception.h"
#include "Utility.h"

#include <algorithm>
#include <numeric>

using namespace Math_Utility;
using namespace Datum_Utility;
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
            num = get_rationalNumber(datums[index]);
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
            num = get_rationalNumber(datums[index]);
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
            num = get_rationalNumber(datums[index]);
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
            num = get_rationalNumber(datums[index]);
        }
        return make_datum<bool, Datum_Type::D_Boolean>(true);
    }

    Datum list_cons(const std::vector<Datum> &datums)
    {
        if (datums.size() != 2)
            throw SchemeException::Unexpected_Type("cons expects exactly two arguments");
        return make_pairDatum(datums[0], datums[1]);
    }

    Datum list_car(const std::vector<Datum> &datums)
    {
        if (datums.size() != 1)
            throw SchemeException::Unexpected_Type("car expects exactly one argument");
        if (!is_pairDatum(datums[0]))
            throw SchemeException::Unexpected_Type("argument of car must be pair");
        return get_pair(datums[0]).first;
    }

    Datum list_cdr(const std::vector<Datum> &datums)
    {
        if (datums.size() != 1)
            throw SchemeException::Unexpected_Type("cdr expects exactly one argument");
        if (!is_pairDatum(datums[0]))
            throw SchemeException::Unexpected_Type("argument of cdr must be pair");
        return get_pair(datums[0]).second;
    }

    Datum list_list(const std::vector<Datum> &datums)
    {
        return make_proper_list(datums);
    }

    Datum predicate_pair(const std::vector<Datum> &datums)
    {
        if (datums.size() != 1)
            throw SchemeException::Unexpected_Type("pair? expects exactly one argument");
        return make_datum<bool, Datum_Type::D_Boolean>(is_pairDatum(datums[0]));
    }

    Datum predicate_null(const std::vector<Datum> &datums)
    {
        if (datums.size() != 1)
            throw SchemeException::Unexpected_Type("null? expects exactly one argument");
        return make_datum<bool, Datum_Type::D_Boolean>(datums[0].getType() == Datum_Type::D_NIL);
    }

    Datum predicate_list(const std::vector<Datum> &datums)
    {
        if (datums.size() != 1)
            throw SchemeException::Unexpected_Type("list? expects exactly one argument");
        return make_datum<bool, Datum_Type::D_Boolean>(divide_proper_list(datums[0]).has_value());
    }

    Datum predicate_not(const std::vector<Datum> &datums)
    {
        if (datums.size() != 1)
            throw SchemeException::Unexpected_Type("not expects exactly one argument");
        return make_datum<bool, Datum_Type::D_Boolean>(!(datums[0]));
    }

    Datum predicate_boolean(const std::vector<Datum> &datums)
    {
        if (datums.size() != 1)
            throw SchemeException::Unexpected_Type("boolean? expects exactly one argument");
        return make_datum<bool, Datum_Type::D_Boolean>(datums[0].getType() == Datum_Type::D_Boolean);
    }

    Datum predicate_number(const std::vector<Datum> &datums)
    {
        if (datums.size() != 1)
            throw SchemeException::Unexpected_Type("number? expects exactly one argument");
        return make_datum<bool, Datum_Type::D_Boolean>(is_numberDatum(datums[0]));
    }

    Datum predicate_symbol(const std::vector<Datum> &datums)
    {
        if (datums.size() != 1)
            throw SchemeException::Unexpected_Type("symbol? expects exactly one argument");
        return make_datum<bool, Datum_Type::D_Boolean>(datums[0].getType() == Datum_Type::D_Symbol);
    }

    Datum predicate_eq(const std::vector<Datum> &datums)
    {
        if (datums.size() != 2)
            throw SchemeException::Unexpected_Type("eq? expects exactly two arguments");

        if (datums[0].getType() != datums[1].getType())
            return make_datum<bool, Datum_Type::D_Boolean>(false);

        switch (datums[0].getType())
        {
        case Datum_Type::D_Integer:
            return make_datum<bool, Datum_Type::D_Boolean>(
                std::static_pointer_cast<IntegerDatum>(datums[0].base)->value ==
                std::static_pointer_cast<IntegerDatum>(datums[1].base)->value);
        case Datum_Type::D_Boolean:
            return make_datum<bool, Datum_Type::D_Boolean>(
                std::static_pointer_cast<BooleanDatum>(datums[0].base)->value ==
                std::static_pointer_cast<BooleanDatum>(datums[1].base)->value);
        case Datum_Type::D_Symbol:
            return make_datum<bool, Datum_Type::D_Boolean>(
                std::static_pointer_cast<SymbolDatum>(datums[0].base)->value ==
                std::static_pointer_cast<SymbolDatum>(datums[1].base)->value);

        default:
            return make_datum<bool, Datum_Type::D_Boolean>(datums[0].get() == datums[1].get());
        }
    }

    Datum predicate_equal(const std::vector<Datum> &datums)
    {
        if (datums.size() != 2)
            throw SchemeException::Unexpected_Type("equal? expects exactly two arguments");

        if (is_numberDatums(datums))
            return compare_equal(datums);

        if (datums[0].getType() != datums[1].getType())
            return make_datum<bool, Datum_Type::D_Boolean>(false);

        switch (datums[0].getType())
        {
        case Datum_Type::D_Integer:
        case Datum_Type::D_Rational:
            return compare_equal(datums);
        case Datum_Type::D_Boolean:
            return make_datum<bool, Datum_Type::D_Boolean>(
                std::static_pointer_cast<BooleanDatum>(datums[0].base)->value ==
                std::static_pointer_cast<BooleanDatum>(datums[1].base)->value);
        case Datum_Type::D_Symbol:
            return make_datum<bool, Datum_Type::D_Boolean>(
                std::static_pointer_cast<SymbolDatum>(datums[0].base)->value ==
                std::static_pointer_cast<SymbolDatum>(datums[1].base)->value);
        case Datum_Type::D_Character:
            return make_datum<bool, Datum_Type::D_Boolean>(
                std::static_pointer_cast<CharacterDatum>(datums[0].base)->value ==
                std::static_pointer_cast<CharacterDatum>(datums[1].base)->value);
        case Datum_Type::D_String:
            return make_datum<bool, Datum_Type::D_Boolean>(
                std::static_pointer_cast<StringDatum>(datums[0].base)->value ==
                std::static_pointer_cast<StringDatum>(datums[1].base)->value);
        case Datum_Type::D_Pair:
        {
            auto [car0, cdr0] = std::static_pointer_cast<PairDatum>(datums[0].base)->value;
            auto [car1, cdr1] = std::static_pointer_cast<PairDatum>(datums[1].base)->value;
            return make_datum<bool, Datum_Type::D_Boolean>(predicate_equal(std::vector<Datum>{car0, car1}) &&
                                                           predicate_equal(std::vector<Datum>{cdr0, cdr1}));
        }
        default:
            return make_datum<bool, Datum_Type::D_Boolean>(datums[0].get() == datums[1].get());
        }
    }

    Datum output_write(const std::vector<Datum> &datums)
    {
        if (datums.size() != 1)
            throw SchemeException::Unexpected_Type("write expects exactly one argument");
        datums[0]->write(std::cout);
        return Datum(std::make_shared<VoidDatum>());
    }

    Datum output_newline(const std::vector<Datum> &datums)
    {
        if (!datums.empty())
            throw SchemeException::Unexpected_Type("newline expects exactly no argument");
        std::cout<<'\n';
        return Datum(std::make_shared<VoidDatum>());
    }
}
