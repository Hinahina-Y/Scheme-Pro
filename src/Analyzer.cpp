#include "Analyzer.h"
#include "Exception.h"

#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace AST
{
    ASTNode::ASTNode(ASTNodeBase *value) : root(value) {}
    ASTNode::ASTNode(std::shared_ptr<ASTNodeBase> value) : root(std::move(value)) {}
    ASTNodeBase *ASTNode::operator->() const { return root.get(); }
    ASTNodeBase &ASTNode::operator*() const { return *root; }
    ASTNodeBase *ASTNode::get() const { return root.get(); }
}

namespace Analyzer
{
    using Datum = Datum_Utility::Datum;
    using Datum_Type = Datum_Utility::Datum_Type;

    namespace
    {
        struct Formals
        {
            std::vector<std::string> parameters;
            std::optional<std::string> rest_parameter;
        };

        [[noreturn]] void analyzer_error(const std::string &message)
        {
            throw SchemeException::Incorrect_Form(message, SchemeException::Position::Analyzer);
        }

        int find_keyword(const std::string &name)
        {
            static const std::string keywords[] = {"quote", "if", "begin", "define", "set!", "lambda"};
            for (int i = 0; i < 6; ++i)
                if (keywords[i] == name)
                    return i;
            return -1;
        }

        // 把 proper list 拆成元素；末尾不是 NIL 就报错。
        std::vector<Datum> proper_list_elements(const Datum &list)
        {
            std::vector<Datum> elements;
            Datum current = list;
            while (current.getType() == Datum_Type::D_Pair)
            {
                auto [car, cdr] = Datum_Utility::Get_Pair(current);
                elements.push_back(car);
                current = cdr;
            }
            if (current.getType() != Datum_Type::D_NIL)
                analyzer_error("Improper list in expression");
            return elements;
        }

        Datum make_proper_list(const std::vector<Datum> &elements)
        {
            Datum result = Datum_Utility::NilAccessor::nil_datum();
            for (auto it = elements.rbegin(); it != elements.rend(); ++it)
                result = Datum_Utility::make_pairDatum(*it, result);
            return result;
        }

        // 解析 lambda 参数表：固定参数、dotted rest 参数和 rest-only 参数。
        Formals parse_formals(const Datum &formals)
        {
            Formals result;

            if (formals.getType() == Datum_Type::D_NIL)
                return result;

            if (formals.getType() == Datum_Type::D_Symbol)
            {
                result.rest_parameter = Datum_Utility::Get_Symbol(formals);
                return result;
            }

            if (formals.getType() != Datum_Type::D_Pair)
                analyzer_error("Illegal lambda formals");

            Datum current = formals;
            while (current.getType() == Datum_Type::D_Pair)
            {
                auto [car, cdr] = Datum_Utility::Get_Pair(current);
                if (car.getType() != Datum_Type::D_Symbol)
                    analyzer_error("Lambda parameter must be a symbol");
                result.parameters.push_back(Datum_Utility::Get_Symbol(car));
                current = cdr;
            }

            if (current.getType() == Datum_Type::D_Symbol)
                result.rest_parameter = Datum_Utility::Get_Symbol(current);
            else if (current.getType() != Datum_Type::D_NIL)
                analyzer_error("Illegal dotted tail in lambda formals");

            std::unordered_set<std::string> seen;
            for (const auto &parameter : result.parameters)
                if (!seen.insert(parameter).second)
                    throw SchemeException::Double_Definition("Duplicate lambda parameter",SchemeException::Position::Analyzer);
            if (result.rest_parameter && !seen.insert(*result.rest_parameter).second)
                throw SchemeException::Double_Definition("Duplicate lambda rest parameter",SchemeException::Position::Analyzer);

            return result;
        }

        AST::ASTNode analyze_impl(const Datum &datum, Frame::CompileEnv &environment, bool top_level);

        AST::ASTNode analyze_lambda(const Datum &formals,
                                    const std::vector<Datum> &body_datums,
                                    Frame::CompileEnv &environment)
        {
            if (body_datums.empty())
                analyzer_error("Lambda body must not be empty");

            const Formals formals_info = parse_formals(formals);//获得参数名，验证是否符合规则

            Frame::CompileEnv child_environment(&environment, {});
            for (const auto &parameter : formals_info.parameters)
                child_environment.add(parameter);
            if (formals_info.rest_parameter)
                child_environment.add(*formals_info.rest_parameter);

            std::vector<AST::ASTNode> body;
            body.reserve(body_datums.size());
            for (const auto &expression : body_datums)
                body.push_back(analyze_impl(expression, child_environment, false));

            return AST::ASTNode(std::make_shared<AST::LambdaNode>(
                formals_info.parameters, formals_info.rest_parameter, body));
        }

        AST::ASTNode analyze_special_form(int keyword,
                                          const std::vector<Datum> &args,
                                          Frame::CompileEnv &environment,
                                          bool top_level)
        {
            switch (keyword)
            {
            case 0: // (quote datum)
            {
                if (args.size() != 1)
                    analyzer_error("quote expects exactly one datum");
                return AST::ASTNode(std::make_shared<AST::LiteralNode>(args[0]));
            }
            case 1: // (if test consequent [alternative])
            {
                if (args.size() != 2 && args.size() != 3)
                    analyzer_error("if expects two or three arguments");

                AST::ASTNode test = analyze_impl(args[0], environment, false);
                AST::ASTNode consequent = analyze_impl(args[1], environment, false);
                if (args.size() == 2)
                    return AST::ASTNode(std::make_shared<AST::IfNode>(test, consequent));

                AST::ASTNode alternative = analyze_impl(args[2], environment, false);
                return AST::ASTNode(std::make_shared<AST::IfNode>(test, consequent, alternative));
            }
            case 2: // (begin expression ...)
            {
                if (args.empty())
                    analyzer_error("begin expects at least one expression");

                std::vector<AST::ASTNode> expressions;
                expressions.reserve(args.size());
                for (const auto &expression : args)
                    expressions.push_back(analyze_impl(expression, environment, top_level));

                return AST::ASTNode(std::make_shared<AST::BeginNode>(expressions));
            }
            case 3: // (define name value) / (define (name formals...) body...)
            {
                if (!top_level || !environment.is_global())
                    analyzer_error("define is only allowed at top level");

                if (args.empty())
                    analyzer_error("define expects a target");

                const Datum &target = args[0];
                std::string name;
                Datum initializer = Datum_Utility::NilAccessor::nil_datum();

                if (target.getType() == Datum_Type::D_Pair)
                {
                    // 函数简写
                    auto [target_head, target_tail] = Datum_Utility::Get_Pair(target);
                    if (target_head.getType() != Datum_Type::D_Symbol)
                        analyzer_error("Illegal function name in define");
                    if (args.size() < 2)
                        analyzer_error("define function expects at least one body expression");

                    name = Datum_Utility::Get_Symbol(target_head);
                    std::vector<Datum> body_datums(args.begin() + 1, args.end());
                    initializer = Datum_Utility::make_lambdaExpression(
                        target_tail, make_proper_list(body_datums));
                }
                else
                {
                    if (target.getType() != Datum_Type::D_Symbol)
                        analyzer_error("Illegal name in define");
                    if (args.size() != 2)
                        analyzer_error("define expects exactly one initializer");
                    name = Datum_Utility::Get_Symbol(target);
                    initializer = args[1];
                }

                if (environment.resolve(name) != std::pair<int, int>{-1, -1})
                    throw SchemeException::Double_Definition("Double definition for define");

                // 先预留名字，使初始化表达式里的递归引用可以解析。
                const std::pair<int, int> address = environment.add(name);
                AST::ASTNode value = [&]() {
                    try
                    {
                        return analyze_impl(initializer, environment, false);
                    }
                    catch (...)
                    {
                        environment.remove_last();
                        throw;
                    }
                }();

                return AST::ASTNode(std::make_shared<AST::DefineNode>(address, value));
            }
            case 4: // (set! name expression)
            {
                if (args.size() != 2)
                    analyzer_error("set! expects a name and a value");
                if (args[0].getType() != Datum_Type::D_Symbol)
                    analyzer_error("Illegal name in set!");

                const std::string name = Datum_Utility::Get_Symbol(args[0]);
                const std::pair<int, int> address = environment.resolve(name);
                if (address == std::pair<int, int>{-1, -1})
                    analyzer_error("Undefined variable in set!");

                AST::ASTNode value = analyze_impl(args[1], environment, false);
                return AST::ASTNode(std::make_shared<AST::SetNode>(address, value));
            }
            case 5: // (lambda formals body ...)
            {
                if (args.size() < 2)
                    analyzer_error("lambda expects formals and at least one body expression");

                std::vector<Datum> body_datums(args.begin() + 1, args.end());
                return analyze_lambda(args[0], body_datums, environment);
            }
            default:
                throw SchemeException::Fatal_Error("Unknown special form",SchemeException::Position::Analyzer);
            }
        }
        //单独分出impl,主要是为了处理是否是顶层语句,处理在顶层if或lambda里define的错误情形
        AST::ASTNode analyze_impl(const Datum &datum, Frame::CompileEnv &environment, bool top_level)
        {
            switch (datum.getType())
            {
            case Datum_Type::D_Boolean:
            case Datum_Type::D_Character:
            case Datum_Type::D_Integer:
            case Datum_Type::D_Rational:
            case Datum_Type::D_String:
                return AST::ASTNode(std::make_shared<AST::LiteralNode>(datum));

            case Datum_Type::D_NIL:
                analyzer_error("The empty list is not a valid expression");

            case Datum_Type::D_Symbol:
            {
                const std::string name = Datum_Utility::Get_Symbol(datum);
                const std::pair<int, int> address = environment.resolve(name);
                if (address == std::pair<int, int>{-1, -1})
                    analyzer_error("Undefined variable: " + name);
                return AST::ASTNode(std::make_shared<AST::VariableNode>(address));
            }

            case Datum_Type::D_Pair:
            {
                auto [head, tail] = Datum_Utility::Get_Pair(datum);

                // 只有列表头部是核心关键字时才是特殊形式。
                if (head.getType() == Datum_Type::D_Symbol)
                {
                    const std::string name = Datum_Utility::Get_Symbol(head);
                    const int keyword = find_keyword(name);
                    if (keyword != -1)
                    {
                        std::vector<Datum> args = proper_list_elements(tail);
                        return analyze_special_form(keyword, args, environment, top_level);
                    }
                }

                // 其余 proper list 都是调用表达式.先分析head对应的表达式，结果作为function
                std::vector<Datum> items = proper_list_elements(datum);
                AST::ASTNode function = analyze_impl(items[0], environment, false);

                std::vector<AST::ASTNode> arguments;
                arguments.reserve(items.size() - 1);
                for (std::size_t i = 1; i < items.size(); ++i)
                    arguments.push_back(analyze_impl(items[i], environment, false));

                return AST::ASTNode(std::make_shared<AST::CallNode>(function, arguments));
            }

            default:
                analyzer_error("Expression type is not supported");
            }
        }
    }

    AST::ASTNode analyze(const Datum &datum, Frame::CompileEnv &environment)
    {
        return analyze_impl(datum, environment, true);
    }
}