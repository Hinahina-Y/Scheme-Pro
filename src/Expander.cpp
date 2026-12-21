#include "Expander.h"
#include "Exception.h"
#include "Utility.h"
#include "Marco.h"

using namespace Datum_Utility;
using namespace Marco_Utility;

namespace Expander
{

    struct Expander::Impl
    {
        // TODO Expander: design persistent macro, definition-section and hygiene state.
        int64_t global_alias_id = 0;                              // 记录当前可用的顶层别名id
        int64_t local_alias_id = 0;                               // 非顶层别名id,这些不需要加入 compile environment
        std::vector<std::string> global_alias;                    // 所有顶层别名的本名
        std::unordered_map<std::string, size_t> global_alias_map; // 便于通过名字查询别名
        std::unordered_map<std::string, Marco> marcos;            // 宏名到宏

        std::string get_global_alias(int64_t alias_id);

        void define_marco(const std::vector<Datum> &);

        Datum_Utility::Datum expand_let(const std::vector<Datum> &);
        Datum_Utility::Datum expand_letrec(const std::vector<Datum> &);
        Datum_Utility::Datum expand_cond(const std::vector<Datum> &);

        std::pair<std::vector<Datum>, size_t> expand_template(const Datum &, const Marco_Instantiation &, size_t);
        Datum_Utility::Datum expand_template(const Datum &, const Marco_Instantiation &);

        Datum_Utility::Datum expand_derived(const std::vector<Datum> &);
        Datum_Utility::Datum expand_marco(const std::vector<Datum> &);
        Datum_Utility::Datum expand_keyword(const std::vector<Datum> &);
        Datum_Utility::Datum expand(const std::vector<Datum> &); // 逐项进行非顶层展开,返回合并的结果
        Datum_Utility::Datum expand(const Datum &);              // 进行非顶层展开
    };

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

        std::vector<Datum> list_proper_lists(const std::vector<std::pair<std::vector<Datum>, size_t>> &elements)
        {
            int def_depth = -1, def_length;
            for (const auto &[datums, depth] : elements)
            {
                if (def_depth == -1)
                    if (depth != 0)
                    {
                        def_depth = depth;
                        def_length = datums.size();
                    }
                if (depth != 0 && depth != def_depth)
                    throw SchemeException::Expander_Error("Different depths for one ... for template");
            }
            std::vector<Datum> proper_lists;
            std::vector<Datum> list;
            for (size_t l = 0; l < def_length; l++)
            {
                list.clear();
                for (size_t index = 0; index < elements.size(); index++)
                    list.push_back((elements[index].second != 0)?(elements[index].first[l]):(elements[index].first[0]));
                proper_lists.push_back(make_proper_list(list));
            }
            return proper_lists;
        }

        std::vector<Datum> list_pairs(const std::pair<std::vector<Datum>, size_t> &car, const std::pair<std::vector<Datum>, size_t> &cdr)
        {
            int def_length;
            if (car.second != 0)
            {
                def_length = car.first.size();
                if (cdr.second != 0 && cdr.second != def_length)
                    throw SchemeException::Expander_Error("Different depths for one ... for template");
            }
            else
                def_length = car.first.size();
            std::vector<Datum> pairs;
            for (size_t l = 0; l < def_length; l++)
                pairs.push_back(make_proper_list({(car.second != 0) ? (car.first[l]) : (car.first[0]),
                                                         (cdr.second != 0) ? (cdr.first[l]) : (cdr.first[0])}));
            return pairs;
        }

    }

    std::string Expander::Impl::get_global_alias(int64_t alias_id)
    {
        if (alias_id >= global_alias.size())
            throw SchemeException::Fatal_Error("Wrong attempt when get alias");
        return "##" + global_alias[alias_id] + "#" + std::to_string(alias_id);
    }

    void Expander::Impl::define_marco(const std::vector<Datum_Utility::Datum> &datums) // 检查宏定义语句的语法
    {

        if (datums.size() != 3)
            throw SchemeException::Expander_Error("define_synatx expects extactly two arguments");
        if (datums[1].getType() != Datum_Type::D_Symbol)
            throw SchemeException::Expander_Error("The name of marco must be a symbol");
        if (datums[2].getType() != Datum_Type::D_Pair)
            throw SchemeException::Expander_Error("The rule of marco must be a list");

        Marco marco;
        std::string marco_name = get_symbol(datums[1]);

        if (find_derived(marco_name) != -1 || find_keyword(marco_name) != -1 ||
            marcos.find(marco_name) != marcos.end() || find_syntaxword(marco_name) != -1)
            throw SchemeException::Expander_Error("Unsupported marco name");
        // 格式检查
        auto define_list = divide_proper_list(datums[2]);
        if (!define_list || define_list->size() < 3)
            throw SchemeException::Expander_Error("Syntax-rules expects at least three arguments");
        if (!equal_to_symbol(define_list.value()[0], "syntax-rules"))
            throw SchemeException::Expander_Error("Illegal form of syntax-rules");
        for (size_t index = 1; index < define_list.value().size(); index++)
            if (define_list->at(index).getType() != Datum_Type::D_Pair)
                throw SchemeException::Expander_Error("Illegal form of one syntax-rule");
        // 查看标识符是否合法,记录标识符
        auto identifiers_list = divide_proper_list(define_list->at(1));
        if (identifiers_list.has_value())
            for (size_t index = 0; index < identifiers_list->size(); index++)
            {
                if (identifiers_list->at(index).getType() != Datum_Type::D_Symbol)
                    throw SchemeException::Expander_Error("Illegal form of syntax-rules literal list");
                marco.literal_identifiers.push_back(get_symbol(identifiers_list.value()[index]));
            }
        // 查看规则格式是否合法，将规则计入rule
        for (size_t index = 2; index < define_list->size(); index++)
        {
            auto rule = divide_proper_list(define_list->at(index));
            if (!rule || rule->size() != 2)
                throw SchemeException::Expander_Error("Illegal form of one syntax-rule");
            auto pattern = divide_proper_list(rule->at(0));
            if (!pattern || pattern->empty() ||
                !equal_to_symbol(pattern->at(0), marco_name))
                throw SchemeException::Expander_Error("Illegal form of one syntax-rule");

            marco.rules.push_back({make_proper_list(pattern.value(), 1), rule.value()[1]});
        }
        // 都合法,则存下宏
        marcos[marco_name] = marco;
    }

    std::pair<std::vector<Datum>, size_t> Expander::Impl::expand_template(const Datum &datum, const Marco_Instantiation &instantiation, size_t depth)
    {
        switch (datum.getType())
        {
        case Datum_Type::D_Pair:
        {
            std::vector<std::pair<std::vector<Datum>, size_t>> expand_datums;
            auto list = divide_proper_list(datum);
            if (list && list->size() > 0) // proper list 查看有没有...
            {
                for (size_t index = 0; index < list->size(); index++)
                {
                    if (index + 1 < list->size() && equal_to_symbol(list->at(index + 1), "..."))
                    {
                        expand_datums.push_back(expand_template(list->at(index), instantiation, depth + 1));
                        index++;
                    }
                    else
                        expand_datums.push_back(expand_template(list->at(index), instantiation, depth));
                }
                return {list_proper_lists(expand_datums), depth};
            }
            // 其余情况，递归展开
            return {list_pairs(expand_template(get_pair(datum).first, instantiation, depth),expand_template(get_pair(datum).second, instantiation, depth)),depth};
        }
        case Datum_Type::D_Symbol:
        {
            auto symbol_name = get_symbol(datum);
            if (symbol_name == "...")
                throw SchemeException::Expander_Error("Illegal ... for template");
            if (instantiation.identifiers.find(symbol_name) != instantiation.identifiers.end())
            {
                if (instantiation.identifiers.at(symbol_name).second != 0 && instantiation.identifiers.at(symbol_name).second < depth)
                    throw SchemeException::Expander_Error("Illegal ... for template");
                return {{instantiation.identifiers.at(symbol_name).first}, depth};
            }

            return {{datum}, depth};
            /*
            if(find_derived(symbol_name)!=-1||find_keyword(symbol_name)!=-1||find_syntaxword(symbol_name)!=-1)
                return datum;

            // 我们对其他认为是顶层自由标识符,起别名处理
            if (global_alias_map.find(symbol_name) != global_alias_map.end())
                return make_symbolDatum(global_alias[global_alias_map[symbol_name]]);
            global_alias.push_back(symbol_name);
            global_alias_map[symbol_name] = global_alias_id;
            global_alias_id++;
            return make_symbolDatum(get_global_alias(global_alias_id - 1));
            */
        }
        default:
            return {{datum}, depth};
        }
    }

    Datum_Utility::Datum Expander::Impl::expand_template(const Datum &datum, const Marco_Instantiation &instantiation)
    {
        return expand_template(datum, instantiation, 0).first[0];
    }

    Datum_Utility::Datum Expander::Impl::expand_marco(const std::vector<Datum> &datums) // 已知第一个为已经存在的宏名
    {
        auto marco = marcos[get_symbol(datums[0])];
        auto marco_istantiation = marco.matching(datums);
        if (!marco_istantiation) // 没找到对应规则
            return make_proper_list(datums);
        return expand_template(marco_istantiation->template_datum, marco_istantiation.value());
    }

    Datum_Utility::Datum Expander::Impl::expand_keyword(const std::vector<Datum> &datums) // 已知第一个为关键字
    {
        int keyword_type = find_keyword(get_symbol(datums[0]));
        std::vector<Datum_Utility::Datum> expand_datums;
        switch (keyword_type)
        {
        case 0:                              // quote
            return make_proper_list(datums); // 不展开,直接返回
        case 1:                              // if
        case 2:                              // begin
            expand_datums.push_back(datums[0]);
            for (size_t index = 1; index < datums.size(); index++)
            {
                expand_datums.push_back(expand(datums[index]));
            }
            return make_proper_list(expand_datums);
        case 3: // define
            if (datums.size() < 3)
                throw SchemeException::Expander_Error("define expects at least one body expression");
        [[fallthrough]]
        case 4: // set!
            if (datums.size() < 3)
                throw SchemeException::Expander_Error("set! expects a name and a value");
        [[fallthrough]]
        case 5: // lambda
            if (datums.size() < 3)
                throw SchemeException::Expander_Error("lambda expects at least one body expression");
            expand_datums.push_back(datums[0]);
            expand_datums.push_back(datums[1]);
            for (size_t index = 2; index < datums.size(); index++)
            {
                expand_datums.push_back(expand(datums[index]));
            }
            return make_proper_list(expand_datums);

        default:
            break;
        }
    }

    Datum_Utility::Datum Expander::Impl::expand_let(const std::vector<Datum_Utility::Datum> &datums)
    {
        if (datums.size() < 3)
            throw SchemeException::Expander_Error("let expects at least two arguments");
        if (datums[1].getType() != Datum_Type::D_Pair)
            throw SchemeException::Expander_Error("The argument for let must be pair");
        // 剩余的不是pair由analyze报错即可
        auto bindings = divide_proper_list(datums[1]);
        std::vector<Datum> paraments;
        std::vector<Datum> arguments;
        if (!bindings)
            throw SchemeException::Expander_Error("Illegal form of bindings for let");
        for (const auto &binding_datum : bindings.value())
        {
            if (binding_datum.getType() != Datum_Type::D_Pair)
                throw SchemeException::Expander_Error("Illegal form of bindings for let");
            auto binding_pair = divide_proper_list(binding_datum);
            if (!binding_pair || binding_pair->size() != 2)
                throw SchemeException::Expander_Error("Illegal form of bindings for let");
            paraments.push_back(binding_pair->at(0));
            arguments.push_back(binding_pair->at(1));
        }

        return make_pairDatum(
            make_lambdaExpression(make_proper_list(paraments), make_proper_list(datums, 2)),
            make_proper_list(arguments));
    }
    // 为了避免重复遍历，letrec在形式处理完后直接自行处理，而不是通过let函数展开
    Datum_Utility::Datum Expander::Impl::expand_letrec(const std::vector<Datum_Utility::Datum> &datums)
    {
        if (datums.size() < 3)
            throw SchemeException::Expander_Error("letrec expects at least two arguments");
        if (datums[1].getType() != Datum_Type::D_Pair)
            throw SchemeException::Expander_Error("The argument for letrec must be pair");
        // 剩余的不是pair由analyze报错即可
        auto bindings = divide_proper_list(datums[1]);
        std::vector<Datum> paraments;
        std::vector<Datum> arguments;
        if (!bindings)
            throw SchemeException::Expander_Error("Illegal form of bindings for letrec");
        for (const auto &binding_datum : bindings.value())
        {
            if (binding_datum.getType() != Datum_Type::D_Pair)
                throw SchemeException::Expander_Error("Illegal form of bindings for let");
            auto binding_pair = divide_proper_list(binding_datum);
            if (!binding_pair || binding_pair->size() != 2)
                throw SchemeException::Expander_Error("Illegal form of bindings for let");
            paraments.push_back(binding_pair->at(0));
            arguments.push_back(binding_pair->at(1));
        }

        std::vector<Datum> lambda_body;
        for (size_t index = 0; index < arguments.size(); index++)
        {
            lambda_body.push_back(make_setExpression(paraments[index], arguments[index]));
            arguments[index] = make_boolDatum(false);
        }
        for (size_t index = 2; index < datums.size(); index++)
            lambda_body.push_back(datums[index]);

        return make_pairDatum(
            make_lambdaExpression(make_proper_list(paraments), make_proper_list(lambda_body)),
            make_proper_list(arguments));
    }

    Datum_Utility::Datum Expander::Impl::expand_cond(const std::vector<Datum_Utility::Datum> &datums)
    {
        Datum cond_datum = make_proper_list({make_symbolDatum("if"), make_boolDatum(false), make_boolDatum(false)});

        for (size_t index = datums.size() - 1; index > 0; index--)
        {
            if (datums[index].getType() != Datum_Type::D_Pair)
                throw SchemeException::Expander_Error("The argument for cond must be pair");
            auto clause = divide_proper_list(datums[index]);
            if (!clause || clause->empty())
                throw SchemeException::Expander_Error("Illegal form of clause for cond");
            // else分支
            if (equal_to_symbol(clause->at(0), "else"))
            {
                if (index + 1 != datums.size())
                    throw SchemeException::Expander_Error("else for cond must be the last clause");
                if (clause->size() == 1)
                    throw SchemeException::Expander_Error("else for cond expects at least one expression");
                clause->at(0) = make_symbolDatum("begin");
                cond_datum = make_proper_list(clause.value());
                continue;
            }
            if (clause->size() == 1) //(test)
            {
                auto tmp = make_symbolDatum("#tmp#" + std::to_string(local_alias_id));
                local_alias_id++;
                cond_datum = expand_derived(make_let_datums({tmp, clause->at(0)},
                                                            make_proper_list({make_symbolDatum("if"), tmp, tmp, cond_datum})));
                continue;
            }
            if (equal_to_symbol(clause->at(1), "=>")) //(test => proc)
            {
                if (clause->size() != 3)
                    throw SchemeException::Expander_Error("test => for cond expects extactly one arguments");
                auto tmp = make_symbolDatum("#tmp#" + std::to_string(local_alias_id));
                local_alias_id++;
                cond_datum = expand_derived(make_let_datums({tmp, clause->at(0)},
                                                            make_proper_list({make_symbolDatum("if"), tmp, make_proper_list({clause->at(2), tmp}), cond_datum})));
                continue;
            }
            cond_datum = make_pairDatum(make_proper_list({make_symbolDatum("if"), clause->at(0),
                                                          make_pairDatum(make_symbolDatum("begin"), make_proper_list(clause.value(), 1))}),
                                        cond_datum);
        }
        return cond_datum;
    }

    Datum_Utility::Datum Expander::Impl::expand_derived(const std::vector<Datum_Utility::Datum> &datums) // 已知第一个为派生语法
    {
        int derived_type = find_derived(get_symbol(datums[0]));
        switch (derived_type)
        {
        case 0: // let
            return expand_let(datums);
        case 1: // letrec
            return expand_letrec(datums);
        case 2: // cond
            return expand_cond(datums);
        case 3: // and
        {
            if (datums.size() == 1)
                return make_boolDatum(true);
            // 类似cond形式处理
            Datum and_datum = datums[datums.size() - 1];

            for (size_t index = datums.size() - 2; index > 0; index--)
            {
                auto tmp = make_symbolDatum("#tmp#" + std::to_string(local_alias_id));
                local_alias_id++;
                and_datum = expand_let(make_let_datums({tmp, datums[index]},
                                                       make_proper_list({make_symbolDatum("if"), tmp, and_datum, tmp})));
            }
            return and_datum;
        }
        case 4: // or
        {
            if (datums.size() == 1)
                return make_boolDatum(false);
            // 类似cond形式处理
            Datum or_datum = datums[datums.size() - 1];

            for (size_t index = datums.size() - 2; index > 0; index--)
            {
                auto tmp = make_symbolDatum("#tmp#" + std::to_string(local_alias_id));
                local_alias_id++;
                or_datum = expand_let(make_let_datums({tmp, datums[index]},
                                                      make_proper_list({make_symbolDatum("if"), tmp, tmp, or_datum})));
            }
            return or_datum;
        }
        default:
            break;
        }
    }

    Datum_Utility::Datum Expander::Impl::expand(const std::vector<Datum_Utility::Datum> &datums) // 逐项进行非顶层展开,返回合并的结果
    {
        std::vector<Datum_Utility::Datum> expand_datums;
        for (const auto &datum : datums)
        {
            expand_datums.push_back(expand(datum));
        }
        return make_proper_list(expand_datums);
    }

    Datum_Utility::Datum Expander::Impl::expand(const Datum_Utility::Datum &datum) // 进行非顶层展开
    {
        if (datum.getType() != Datum_Type::D_Pair)
            return datum;
        auto datums = divide_proper_list(datum);
        if (!datums || (datums->empty()))
            return datum;

        if (datums->at(0).getType() == Datum_Type::D_Symbol)
        {
            std::string symbol_name = get_symbol(datums->at(0));
            if (marcos.find(symbol_name) != marcos.end())
                return expand_marco(datums.value());
            if (find_keyword(symbol_name) != -1)
                return expand_keyword(datums.value());
            if (find_derived(symbol_name) != -1)
                return expand_derived(datums.value());
            return expand(datum);
        }
        else if (datums->at(0).getType() == Datum_Type::D_Pair)
            return expand(datums.value());
        return datum;
    }

    Expander::Expander() : impl_(std::make_unique<Impl>()) {}
    Expander::~Expander() = default;
    Expander::Expander(Expander &&) noexcept = default;
    Expander &Expander::operator=(Expander &&) noexcept = default;

    std::optional<Datum_Utility::Datum>
    Expander::expand_top_level(const Datum_Utility::Datum &datum)
    {
        // TODO Expander: use impl_ to expand one datum or record a macro definition.
        // Default pass-through lets core-only INTEGRATION tests run before Subtask 5.

        if (datum.getType() != Datum_Type::D_Pair)
            return datum;
        auto datums = divide_proper_list(datum);
        if (!datums || (datums.value().empty()))
            return datum;

        if (datums->at(0).getType() == Datum_Type::D_Symbol)
        {
            std::string symbol_name = get_symbol(datums->at(0));
            if (symbol_name == "define-syntax") // 宏定义
            {
                impl_->define_marco(datums.value());
                return std::nullopt;
            }
            if (impl_->marcos.find(symbol_name) != impl_->marcos.end()) // 二次展开是因为展开宏名的过程中我们在处理别名，而没有完整递归展开所有
                return impl_->expand(impl_->expand_marco(datums.value()));
            if (find_keyword(symbol_name) != -1)
                return impl_->expand_keyword(datums.value());
            if (find_derived(symbol_name) != -1)
                return impl_->expand_derived(datums.value());
            return impl_->expand(datum);
        }
        else if (datums->at(0).getType() == Datum_Type::D_Pair)
            return impl_->expand(datums.value());
        return datum;
    }

    void Expander::register_aliases(Frame::CompileEnv &compile_environment) const
    {
        // TODO Expander: register definition-site aliases from impl_ in the compile environment.
        for (int index = impl_->global_alias_id; index >= 0; index--)
        {
            if (compile_environment.resolve(impl_->global_alias[index]) == std::make_pair(-1, -1))
            {
                break;
            }
            compile_environment.add_alias(impl_->global_alias[index], impl_->get_global_alias(index));
        }
    }
}
