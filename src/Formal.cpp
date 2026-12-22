#include "Formal.h"
#include "Exception.h"

#include <unordered_set>

using namespace Datum_Utility;

namespace Formal
{

    [[noreturn]] void analyzer_error(const std::string &message)
    {
        throw SchemeException::Incorrect_Form(message, SchemeException::Position::Analyzer);
    }

     // 解析 lambda 参数表：固定参数、dotted rest 参数和 rest-only 参数。
    Formals parse_formals(const Datum &formals)
    {
        Formals result;

        if (formals.getType() == Datum_Type::D_NIL)
            return result;

        if (formals.getType() == Datum_Type::D_Symbol)
        {
            result.rest_parameter = Datum_Utility::get_symbol(formals);
            return result;
        }

        if (formals.getType() != Datum_Type::D_Pair)
            analyzer_error("Illegal lambda formals");

        Datum current = formals;
        while (current.getType() == Datum_Type::D_Pair)
        {
            auto [car, cdr] = Datum_Utility::get_pair(current);
            if (car.getType() != Datum_Type::D_Symbol)
                analyzer_error("Lambda parameter must be a symbol");
            result.parameters.push_back(Datum_Utility::get_symbol(car));
            current = cdr;
        }

        if (current.getType() == Datum_Type::D_Symbol)
            result.rest_parameter = Datum_Utility::get_symbol(current);
        else if (current.getType() != Datum_Type::D_NIL)
            analyzer_error("Illegal dotted tail in lambda formals");

        std::unordered_set<std::string> seen;
        for (const auto &parameter : result.parameters)
            if (!seen.insert(parameter).second)
                throw SchemeException::Double_Definition("Duplicate lambda parameter", SchemeException::Position::Analyzer);
        if (result.rest_parameter && !seen.insert(*result.rest_parameter).second)
            throw SchemeException::Double_Definition("Duplicate lambda rest parameter", SchemeException::Position::Analyzer);

        return result;
    }




} // namespace Formal
