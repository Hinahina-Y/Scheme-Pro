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

    Datum make_lambdaExpression(Datum parament, Datum expression) // 包装成lambda表达式
    {
        return make_pairDatum(make_symbolDatum("lambda"), make_pairDatum(parament, expression));
    }

    std::string Get_Symbol(const Datum &datum)
    {
        return std::static_pointer_cast<SymbolDatum>(datum.base)->value;
    }

    std::pair<Datum, Datum> Get_Pair(const Datum &datum)
    {
        return std::static_pointer_cast<PairDatum>(datum.base)->value;
    }

    Datum make_proper_list(const std::vector<Datum> &proper_list)
    {
        Datum result = Datum_Utility::NilAccessor::nil_datum();
        for (auto it = proper_list.rbegin(); it != proper_list.rend(); ++it)
            result = Datum_Utility::make_pairDatum(*it, result);
        return result;
    }

    std::optional<std::vector<Datum>> divide_proper_list(const Datum &list)
    {
        std::vector<Datum> datums;
        Datum current = list;
        while (current.getType() == Datum_Type::D_Pair)
        {
            auto [car, cdr] = Datum_Utility::Get_Pair(current);
            datums.push_back(car);
            current = cdr;
        }
        if (current.getType() != Datum_Type::D_NIL)
            return std::nullopt;
        return datums;
    }

    Datum::operator bool() const
    {
        return getType() != Datum_Type::D_Boolean || std::static_pointer_cast<BooleanDatum>(base)->value;
    }
}
