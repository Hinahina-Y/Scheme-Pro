//
// Created by Albus on 2026/11/29.
//
#include "Datum.h"

namespace Datum_Utility
{
    void DatumBase::write(std::ostream &) const
    {
        throw std::logic_error("Writing is not supported for this datum type");
    }

    Datum::Datum(DatumBase *datum) : base(datum) {}
    Datum::Datum(std::shared_ptr<DatumBase> datum) : base(std::move(datum)) {}
    DatumBase *Datum::operator->() const { return base.get(); }
    DatumBase &Datum::operator*() const { return *base; }
    DatumBase *Datum::get() const { return base.get(); }
    Datum_Type Datum::getType() const { return base->getType(); }

    Datum::operator bool() const
    {
        return getType() != Datum_Type::D_Boolean || std::static_pointer_cast<BooleanDatum>(base)->value;
    }

    template <>
    void BooleanDatum::write(std::ostream &out) const
    {
        out << (value ? "#t" : "#f");
    }

    template <>
    void CharacterDatum::write(std::ostream &out) const
    {
        out << "#\\" << value;
    }

    template <>
    void StringDatum::write(std::ostream &out) const
    {
        out << "\"" << value << "\"";
    }

    template <>
    void SymbolDatum::write(std::ostream &out) const
    {
        out << value;
    }

    template <>
    void IntegerDatum::write(std::ostream &out) const
    {
        out << value;
    }

    template <>
    void RationalNumberDatum::write(std::ostream &out) const
    {
        out << value.first << "/" << value.second;
    }

    template <>
    void PairDatum::write(std::ostream &out) const
    {
        out << "(";
        Datum current = Datum(new PairDatum(value));
        while (current->getType() == Datum_Type::D_Pair)
        {
            auto listDatum = std::static_pointer_cast<PairDatum>(current.base);
            listDatum->value.first->write(out);
            current = listDatum->value.second;
            if (current->getType() == Datum_Type::D_Pair)
            {
                out << " ";
            }
        }
        if (current->getType() != Datum_Type::D_NIL)
        {
            out << " . ";
            current->write(out);
        }
        out << ")";
    }

    void VoidDatum::write(std::ostream &out) const
    {
        out << "#<void>";
    }

    void NilDatum::write(std::ostream &out) const
    {
        out << "()";
    }

    Datum make_pairDatum(Datum car, Datum cdr) // 一个简单的包装函数，包装pair
    {
        return make_datum<std::pair<Datum, Datum>, Datum_Type::D_Pair>({car, cdr});
    }

    Datum make_rationalDatum(std::pair<int, int> number)
    {
        return make_datum<std::pair<int, int>, Datum_Type::D_Rational>(number);
    }

    Datum make_symbolDatum(std::string s) // 一个简单的包装函数，包装符号
    {
        return make_datum<std::string, Datum_Type::D_Symbol>(s);
    }

    Datum make_boolDatum(bool value)
    {
        return make_datum<bool, Datum_Type::D_Boolean>(value);
    }

    Datum make_lambdaExpression(Datum parament, Datum expression) // 包装成lambda表达式.这里的expression默认是一个proper list
    {
        return make_pairDatum(make_symbolDatum("lambda"), make_pairDatum(parament, expression));
    }

    Datum make_setExpression(Datum variant, Datum value)
    {
        return make_proper_list({make_symbolDatum("set!"), variant, value});
    }

    std::string get_symbol(const Datum &datum)
    {
        return std::static_pointer_cast<SymbolDatum>(datum.base)->value;
    }

    std::pair<Datum, Datum> get_pair(const Datum &datum)
    {
        return std::static_pointer_cast<PairDatum>(datum.base)->value;
    }

    Datum make_proper_list(const std::vector<Datum> &proper_list, size_t start_index)
    {
        Datum result = NilAccessor::nil_datum();
        for (size_t i = proper_list.size(); i > start_index; i--)
            result = make_pairDatum(proper_list[i - 1], result);
        return result;
    }

    std::optional<std::vector<Datum>> divide_proper_list(const Datum &list)
    {
        std::vector<Datum> datums;
        Datum current = list;
        while (current.getType() == Datum_Type::D_Pair)
        {
            auto [car, cdr] = Datum_Utility::get_pair(current);
            datums.push_back(car);
            current = cdr;
        }
        if (current.getType() != Datum_Type::D_NIL)
            return std::nullopt;
        return datums;
    }

    bool equal_to_symbol(const Datum &datum, const std::string &symbol_name)
    {
        return datum.getType() == Datum_Type::D_Symbol && get_symbol(datum) == symbol_name;
    }
}
