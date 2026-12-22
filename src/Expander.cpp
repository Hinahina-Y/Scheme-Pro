#include "Expander.h"
#include "Exception.h"
#include "Formal.h"
#include "Utility.h"
#include "Marco.h"

using namespace Datum_Utility;
using namespace Marco_Utility;

namespace Expander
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
            return String_Utility::find(symbol_name, {"define-syntax", "syntax-rules", "else", "=>"});
        }

        std::vector<Datum> make_let_datums(std::pair<Datum, Datum> binding, Datum expression) // 返回let语句
        {
            return {make_symbolDatum("let"), make_proper_list({make_proper_list({binding.first, binding.second})}), expression};
        }

        Datum value_at_path(Datum value, const std::vector<size_t> &path)
        {
            for (const auto &index : path)
            {
                auto list = divide_proper_list(value);
                if (!list || index >= list->size())
                    throw SchemeException::Expander_Error("Illegal path for template");
                value = list->at(index);
            }
            return value;
        }
        // 将datum中所有非自由标识符收集
        void collect_identifiers(const Datum &datum, const Marco_Instantiation &instantiation, std::vector<std::string> &names)
        {
            if (datum.getType() == Datum_Type::D_Symbol)
            {
                std::string name = get_symbol(datum);
                if (instantiation.identifiers.find(name) != instantiation.identifiers.end())
                    names.push_back(name);
                return;
            }
            if (datum.getType() == Datum_Type::D_Pair)
            {
                auto [car, cdr] = get_pair(datum);
                collect_identifiers(car, instantiation, names);
                collect_identifiers(cdr, instantiation, names);
            }
        }
        // 根据datum中的非自由标识符匹配的片段个数，决定当前位置...的重复次数
        size_t repeat_count(const Datum &datum, const Marco_Instantiation &instantiation, const std::vector<size_t> &path)
        {
            std::vector<std::string> names;
            collect_identifiers(datum, instantiation, names);

            bool found = false;
            size_t count = 0;
            for (const auto &name : names)
            {
                auto [value, depth] = instantiation.identifiers.at(name);
                if (depth == 0)
                    continue;
                if (depth <= path.size())
                    throw SchemeException::Expander_Error("Illegal depth for template");
                auto list = divide_proper_list(value_at_path(value, path));
                if (!list)
                    throw SchemeException::Expander_Error("Illegal repeat count for template");
                if (!found)
                {
                    found = true;
                    count = list->size();
                }
                else if (count != list->size())
                    throw SchemeException::Expander_Error("Different repeat counts for template");
            }
            if (!found)
                throw SchemeException::Expander_Error("No repeat variable for template");
            return count;
        }

        std::string get_local_alias(std::string origin_name, int64_t alias_id)
        {
            return "#" + origin_name + "#" + std::to_string(alias_id);
        }
    }
    struct Expander::Impl
    {
        // TODO Expander: design persistent macro, definition-section and hygiene state.
        int64_t global_alias_id = 0;                              // 记录当前可用的顶层别名id,实际上等于global_alias.size()
        int64_t local_alias_id = 0;                               // 非顶层别名id,这些不需要加入 compile environment
        std::vector<std::string> global_alias;                    // 所有顶层别名的本名
        std::unordered_map<std::string, size_t> global_alias_map; // 便于通过名字查询别名
        std::unordered_map<std::string, Marco> marcos;            // 宏名到宏
        bool in_definition_section = true;

        void new_global_alias(const std::string &);
        std::string get_global_alias(int64_t alias_id);

        void register_locals(const Formal::Formals &, std::unordered_map<std::string, size_t> &);

        Datum_Utility::Datum expand_template(const Datum &, const Marco_Instantiation &,
                                             std::vector<size_t> &, const std::unordered_map<std::string, size_t> &);
        Datum_Utility::Datum expand_template(const Datum &, const Marco_Instantiation &);

        Datum_Utility::Datum expand_let(const std::vector<Datum> &);
        Datum_Utility::Datum expand_letrec(const std::vector<Datum> &);
        Datum_Utility::Datum expand_cond(const std::vector<Datum> &);

        void define_marco(const std::vector<Datum> &);

        Datum_Utility::Datum expand_marco(const std::vector<Datum> &);
        Datum_Utility::Datum expand_derived(const std::vector<Datum> &);
        Datum_Utility::Datum expand_keyword(const std::vector<Datum> &);
        Datum_Utility::Datum expand(const std::vector<Datum> &); // 逐项进行非顶层展开,返回合并的结果
        Datum_Utility::Datum expand(const Datum &);              // 进行非顶层展开
    };

    std::string Expander::Impl::get_global_alias(int64_t alias_id)
    {
        if (alias_id >= global_alias.size())
            throw SchemeException::Fatal_Error("Wrong attempt when get alias");
        return "##" + global_alias[alias_id] + "#" + std::to_string(alias_id);
    }

    void Expander::Impl::new_global_alias(const std::string &origin_name)
    {
        std::string alias = "##" + origin_name + "#" + std::to_string(global_alias_id);
        global_alias.push_back(origin_name);
        global_alias_map[origin_name] = global_alias_id;
        global_alias_id++;
    }

    void Expander::Impl::register_locals(const Formal::Formals &formal, std::unordered_map<std::string, size_t> &local_alias)
    {
        for (const auto &parameter : formal.parameters)
        {
            if (local_alias.find(parameter) == local_alias.end())
            {
                local_alias.insert_or_assign(parameter, local_alias_id);
                local_alias_id++;
            }
        }
        if (formal.rest_parameter)
        {
            if (local_alias.find(formal.rest_parameter.value()) == local_alias.end())
            {
                local_alias.insert_or_assign(formal.rest_parameter.value(), local_alias_id);
                local_alias_id++;
            }
        }
    }

    Datum Expander::Impl::expand_template(const Datum &datum, const Marco_Instantiation &instantiation,
                                          std::vector<size_t> &path, const std::unordered_map<std::string, size_t> &locals)
    {
        switch (datum.getType())
        {
        case Datum_Type::D_Pair:
        {
            auto list = divide_proper_list(datum);
            if (list)
            {
                std::unordered_map<std::string, size_t> local_alias{locals};
                // 判断是否需要更改局部绑定名
                if (!list->empty() && list->at(0).getType() == Datum_Type::D_Symbol) // 对于表达式，我们额外判断是否有局部绑定
                {
                    std::string symbol_name = get_symbol(list->at(0));
                    // let和letrec转成lambda处理
                    if (symbol_name == "let")
                        return expand_template(expand_let(list.value()), instantiation, path, locals);
                    if (symbol_name == "letrec")
                        return expand_template(expand_letrec(list.value()), instantiation, path, locals);
                    // lambda将局部绑定记录在local_alias中,再逐个展开
                    if (symbol_name == "lambda")
                    {
                        if (list->size() < 2)
                            throw SchemeException::Expander_Error("lambda expects formals and at least one body expression");
                        auto formal_info = Formal::parse_formals(list->at(1));
                        register_locals(formal_info, local_alias);
                    }
                }

                std::vector<Datum> expand_datums;
                for (size_t index = 0; index < list->size(); index++)
                {
                    // if (equal_to_symbol(list->at(index), "..."))
                    //     throw SchemeException::Expander_Error("Illegal ... for template");
                    if (index + 1 < list->size() && equal_to_symbol(list->at(index + 1), "..."))
                    {
                        size_t count = repeat_count(list->at(index), instantiation, path);
                        for (size_t i = 0; i < count; i++)
                        {
                            path.push_back(i);
                            expand_datums.push_back(expand_template(list->at(index), instantiation, path, local_alias));
                            path.pop_back();
                        }
                        index++;
                    }
                    else
                        expand_datums.push_back(expand_template(list->at(index), instantiation, path, local_alias));
                }
                return make_proper_list(expand_datums);
            }
            return make_pairDatum(expand_template(get_pair(datum).first, instantiation, path, locals),
                                  expand_template(get_pair(datum).second, instantiation, path, locals));
        }
        case Datum_Type::D_Symbol:
        {
            auto symbol_name = get_symbol(datum);
            if (symbol_name == "...")
                throw SchemeException::Expander_Error("Illegal ... for template");
            auto it = instantiation.identifiers.find(symbol_name);
            if (it != instantiation.identifiers.end())
            {
                if (it->second.second == 0)
                    return it->second.first;
                if (path.size() != it->second.second)
                    throw SchemeException::Expander_Error("Illegal depth for template");
                return value_at_path(it->second.first, path);
            }
            if (find_keyword(symbol_name) == -1 &&
                find_derived(symbol_name) == -1 &&
                find_syntaxword(symbol_name) == -1 &&
                marcos.find(symbol_name) == marcos.end()) // 自由标识符
            {
                if (locals.find(symbol_name) != locals.end()) // 有local改名
                    return make_symbolDatum(get_local_alias(symbol_name, locals.at(symbol_name)));
                if (global_alias_map.find(symbol_name) == global_alias_map.end())
                    new_global_alias(symbol_name);
                return make_symbolDatum(get_global_alias(global_alias_map[symbol_name]));
            }
            return datum;
        }
        default:
            return datum;
        }
    }

    Datum_Utility::Datum Expander::Impl::expand_template(const Datum &datum, const Marco_Instantiation &instantiation)
    {
        std::vector<size_t> path;
        return expand_template(datum, instantiation, path, {});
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
        for (size_t index = 2; index < define_list.value().size(); index++)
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

    Datum_Utility::Datum Expander::Impl::expand_marco(const std::vector<Datum> &datums) // 已知第一个为已经存在的宏名
    {
        auto marco = marcos[get_symbol(datums[0])];
        auto marco_istantiation = marco.matching(datums);
        if (!marco_istantiation) // 没找到对应规则
            throw SchemeException::Expander_Error("No matching macro rule");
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
                auto tmp = make_symbolDatum(get_local_alias("tmp", local_alias_id));
                local_alias_id++;
                cond_datum = expand_derived(make_let_datums({tmp, clause->at(0)},
                                                            make_proper_list({make_symbolDatum("if"), tmp, tmp, cond_datum})));
                continue;
            }
            if (equal_to_symbol(clause->at(1), "=>")) //(test => proc)
            {
                if (clause->size() != 3)
                    throw SchemeException::Expander_Error("test => for cond expects extactly one arguments");
                auto tmp = make_symbolDatum(get_local_alias("tmp", local_alias_id));
                local_alias_id++;
                cond_datum = expand_derived(make_let_datums({tmp, clause->at(0)},
                                                            make_proper_list({make_symbolDatum("if"), tmp, make_proper_list({clause->at(2), tmp}), cond_datum})));
                continue;
            }
            cond_datum = make_proper_list({make_symbolDatum("if"), clause->at(0),
                                           make_pairDatum(make_symbolDatum("begin"), make_proper_list(clause.value(), 1)),
                                           cond_datum});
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
                auto tmp = make_symbolDatum(get_local_alias("tmp", local_alias_id));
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
                auto tmp = make_symbolDatum(get_local_alias("tmp", local_alias_id));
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
                return expand(expand_marco(datums.value())); // expand_marco只保证该宏内容展开,无法保证递归
            if (find_keyword(symbol_name) != -1)
                return expand_keyword(datums.value());
            if (find_derived(symbol_name) != -1)
                return expand(expand_derived(datums.value())); // 同expand_marco
            return expand(datums.value());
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
                if (!impl_->in_definition_section)
                    throw SchemeException::Expander_Error("define-syntax must appear before expressions");
                impl_->define_marco(datums.value());
                return std::nullopt;
            }
        }
        impl_->in_definition_section = false;
        return impl_->expand(datum);
    }

    void Expander::register_aliases(Frame::CompileEnv &compile_environment) const
    {
        for (int index = impl_->global_alias_id - 1; index >= 0; index--)
        {
            if (compile_environment.resolve(impl_->get_global_alias(index)) != std::make_pair(-1, -1)) // 防止每次都全部遍历
                return;
            compile_environment.add_alias(impl_->get_global_alias(index), impl_->global_alias[index]);
        }
    }
}
