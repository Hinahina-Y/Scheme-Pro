#include "Exception.h"
#include "Primitive.h"
#include "Utility.h"
#include "Marco.h"

using namespace Datum_Utility;
using namespace Marco_Utility;

namespace
{
    namespace
    {
        int find_derived(const std::string &symbol_name)
        {
            return String_Utility::find(symbol_name, {"let", "letrec", "cond", "and", "or"});
        }

        int find_keyword(const std::string &symbol_name)
        {
            return String_Utility::find(symbol_name, {"quote", "if", "begin", "define", "set!", "lambda"});
        }

        int find_syntaxword(const std::string &symbol_name) // 一个symbol name是其他关键语法，为了防止判断冲突，本项目不允许这些作为宏名
        {
            return String_Utility::find(symbol_name, {"define-syntax", "syntax-rules"});
        }

        std::vector<Datum> make_let_datums(std::pair<Datum, Datum> binding, Datum expression) // 返回let语句
        {
            return {make_symbolDatum("let"), make_proper_list({binding.first, binding.second}), expression};
        }

    }
}

namespace Marco_Utility
{
    bool Marco_Instantiation::different_identifiers(const std::string &pattern_name, Datum datum, size_t depth) const
    {
        if (depth != identifiers.at(pattern_name).second) // 深度不同，非法pattern,此处直接结束
            return false;
        return (bool)Primitive::predicate_equal({identifiers.at(pattern_name).first, datum});
    }

    void Marco_Instantiation::adding(const Marco_Instantiation &adding_inst)
    {
        for (const auto &[pattern_name, bindings] : adding_inst.identifiers)
        {
            if (identifiers.find(pattern_name) == identifiers.end())
                identifiers[pattern_name] = {bindings.first, bindings.second};
            else
                identifiers[pattern_name] = {make_pairDatum(identifiers[pattern_name].first, bindings.first), bindings.second};
            ;
        }
    }

    bool Marco_Instantiation::merging(const Marco_Instantiation &merging_inst)
    {
        for (const auto &[pattern_name, bindings] : merging_inst.identifiers)
        {
            if (identifiers.find(pattern_name) == identifiers.end())
                identifiers[pattern_name] = bindings;
            else if (!different_identifiers(pattern_name, bindings.first, bindings.second))
                return false;
        }
        return true;
    }

    bool Marco_Instantiation::matching(Datum pattern, Datum datum, const std::vector<std::string> &literal_identifiers, int depth)
    {
        switch (pattern.getType())
        {
        case Datum_Type::D_Integer:
        case Datum_Type::D_Rational:
        case Datum_Type::D_Character:
        case Datum_Type::D_String:
            return (bool)Primitive::predicate_equal({pattern, datum});
        case Datum_Type::D_Symbol:
        {
            std::string pattern_name = get_symbol(pattern);
            if (String_Utility::find(pattern_name, literal_identifiers) != -1)
                return equal_to_symbol(datum, pattern_name);

            if (find_keyword(pattern_name) != -1 || find_derived(pattern_name) != -1 || find_syntaxword(pattern_name) != -1)
                return equal_to_symbol(datum, pattern_name);

            if (pattern_name == "...")
                throw SchemeException::Expander_Error("... for no datum");

            if (pattern_name == "_")
                return true;
            if (identifiers.find(pattern_name) != identifiers.end()) // 重复
                return different_identifiers(pattern_name, datum, depth);

            identifiers[pattern_name] = {datum, depth};
            return true;
        }
        case Datum_Type::D_Pair:
        {
            if (datum.getType() != Datum_Type::D_Pair)
                return false;
            auto pattern_list = divide_proper_list(pattern);
            auto datum_list = divide_proper_list(datum);
            if (pattern_list && !pattern_list->empty() && equal_to_symbol(pattern_list->back(), "...")) //...
            {
                if (pattern_list->size() == 1)
                    throw SchemeException::Expander_Error("... for no datum");
                if (!datum_list || datum_list->size() < pattern_list->size() - 2)
                    return false;
                for (size_t index = 0; index + 2 < pattern_list->size(); index++)
                    if (!matching(pattern_list.value()[index], datum_list.value()[index], literal_identifiers, depth))
                        return false;

                Marco_Instantiation repeat(NilAccessor::nil_datum());
                for (size_t index = pattern_list->size() - 2; index < datum_list->size(); index++)
                {
                    Marco_Instantiation temporary_instantiation(NilAccessor::nil_datum());
                    if (!temporary_instantiation.matching(pattern_list.value()[pattern_list->size() - 2], datum_list.value()[index], literal_identifiers, depth + 1))
                        return false;
                    repeat.adding(temporary_instantiation);
                }
                return merging(repeat); // merging后收集的结果是个dotted list
            }
            return matching(get_pair(pattern).first, get_pair(datum).first, literal_identifiers, depth) &&
                   matching(get_pair(pattern).second, get_pair(datum).second, literal_identifiers, depth);
        }
        default:
            return (bool)Primitive::predicate_equal({pattern, datum});
        }
    }

    std::optional<Marco_Instantiation> Marco::matching(const std::vector<Datum> &datums)
    {
        for (size_t index = 0; index < rules.size(); index++)
        {
            Marco_Instantiation marco_instantiation{rules[index].second};
            if (marco_instantiation.matching(rules[index].first, make_proper_list(datums, 1), literal_identifiers)) // 匹配上了
            {
                return marco_instantiation;
            }
        }
        return std::nullopt;
    }
}