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
    Datum *Datum::operator->() { return this; }
    Datum &Datum::operator*() { return *this; }
    Datum *Datum::get() { return this; }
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
        while (current.base->getType() == Datum_Type::D_Pair)
        {
            auto listDatum = std::static_pointer_cast<PairDatum>(current.base);
            listDatum->value.first.base->write(out);
            current = listDatum->value.second;
            if (current.base->getType() == Datum_Type::D_Pair)
            {
                out << " ";
            }
        }
        if (current.base->getType() != Datum_Type::D_NIL)
        {
            out << " . ";
            current.base->write(out);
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

    Datum make_lambdaExpression(Datum parament,Datum expression)//包装成lambda表达式
    {
        return make_pairDatum(make_symbolDatum("lambda"),make_pairDatum(parament,expression));
    }

    std::string Get_Symbol(const Datum& datum)
    {
        return std::static_pointer_cast<Datum_Utility::SymbolDatum>(datum.base)->value;
    }

    std::pair<Datum, Datum> Get_Pair(const Datum& datum)
    {
        return std::static_pointer_cast<PairDatum>(datum.base)->value;
    }

    std::vector<Datum> divide_list(Datum datum) // 将list datum平展
    {
        std::vector<Datum> datums;
        while (datum.getType() == Datum_Type::D_Pair)
        {
            auto datum_pair=Get_Pair(datum);
            datums.push_back(datum_pair.first);
            datum=datum_pair.second;
        }
        datums.push_back(datum);
        return datums;
    }
}
