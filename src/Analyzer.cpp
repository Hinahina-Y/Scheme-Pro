#include "Analyzer.h"
#include "Exception.h"

#include <utility>

using Datum = Datum_Utility::Datum;
using Datum_Type = Datum_Utility::Datum_Type;
namespace AST
{

    ASTNode make_literalNode(Datum literal_datum)
    {
        return ASTNode(std::make_shared<LiteralNode>(literal_datum));
    }

    ASTNode make_variableNode(std::pair<int, int> variant_address)
    {
        return ASTNode(std::make_shared<VariableNode>(variant_address));
    }

    ASTNode make_ifNode(Datum if_test, Datum if_consequent, Datum if_alternative, Frame::CompileEnv &environment)
    {
        return ASTNode(std::make_shared<IfNode>(Analyzer::analyze(if_test, environment),
                                                Analyzer::analyze(if_consequent, environment),
                                                Analyzer::analyze(if_alternative, environment)));
    }
    ASTNode make_ifNode(Datum if_test, Datum if_consequent, Frame::CompileEnv &environment)
    {
        return ASTNode(std::make_shared<IfNode>(Analyzer::analyze(if_test, environment),
                                                Analyzer::analyze(if_consequent, environment)));
    }

    std::vector<ASTNode> expression_produce(const std::vector<Datum> &expression_datums, Frame::CompileEnv &environment)
    {
        std::vector<ASTNode> expressions;
        for (const auto &datum : expression_datums)
        {
            if (datum.getType() != Datum_Type::D_NIL)
                expressions.push_back(Analyzer::analyze(datum, environment));
        }
        return expressions;
    }

    std::vector<ASTNode> expression_produce(Datum datum, Frame::CompileEnv &environment)
    {
        return expression_produce(Datum_Utility::divide_list(datum), environment);
    }

    ASTNode make_beginNode(const std::vector<Datum> &expression_datums, Frame::CompileEnv &environment)
    {
        return ASTNode(std::make_shared<BeginNode>(expression_produce(expression_datums, environment)));
    }

    ASTNode make_defineNode(std::pair<int, int> define_address, ASTNode define_value)
    {
        return ASTNode(std::make_shared<DefineNode>(define_address, define_value));
    }

    ASTNode make_setNode(std::pair<int, int> set_address, ASTNode set_value)
    {
        return ASTNode(std::make_shared<SetNode>(set_address, set_value));
    }

    ASTNode make_lambdaNode(const std::vector<std::string> &lambda_parameters,
                            std::optional<std::string> lambda_rest_parameter,
                            const std::vector<ASTNode> &lambda_body)
    {
        return ASTNode(std::make_shared<LambdaNode>(lambda_parameters, lambda_rest_parameter, lambda_body));
    }

    ASTNode::ASTNode(ASTNodeBase *value) : root(value) {}
    ASTNode::ASTNode(std::shared_ptr<ASTNodeBase> value) : root(std::move(value)) {}
    ASTNodeBase *ASTNode::operator->() const { return root.get(); }
    ASTNodeBase &ASTNode::operator*() const { return *root; }
    ASTNodeBase *ASTNode::get() const { return root.get(); }

}

namespace Analyzer
{

    int find_keyWord(const std::string &name) // 找到keyword,返回其在我们设定数组中的下标
    {
        std::string keywords[] = {"quote", "if", "begin", "define", "set!", "lambda"};
        for (size_t i = 0; i < 6; i++)
            if (keywords[i] == name)
                return i;
        return -1;
    }

    AST::ASTNode analyze_keyWord(int key_index, Datum datum, Frame::CompileEnv &environment) // 处理关键字，如果语法错误抛出错误，是关键字返回true，不是返回false
    {
        Frame::CompileEnv local_enviorment(&environment, {});
        switch (key_index)
        {
        case 0: // quote
            return AST::make_literalNode(datum);
        case 1: // if
        {
            if (datum.getType() != Datum_Type::D_Pair)
                throw SchemeException::Incorrect_Form("Lacking argument for if", SchemeException::Position::Analyzer);

            auto datum_pair = Datum_Utility::Get_Pair(datum);

            datum = datum_pair.first; // test
            if (datum_pair.second.getType() == Datum_Type::D_NIL)
                throw SchemeException::Incorrect_Form("Lacking argument for if", SchemeException::Position::Analyzer);

            if (datum_pair.second.getType() != Datum_Type::D_Pair)
                return AST::make_ifNode(datum, datum_pair.second, local_enviorment);

            datum_pair = Datum_Utility::Get_Pair(datum_pair.second);

            if (datum_pair.second.getType() == Datum_Type::D_NIL)
                return AST::make_ifNode(datum, datum_pair.first, local_enviorment);

            return AST::make_ifNode(datum, datum_pair.first, datum_pair.second, local_enviorment);
        }
        case 2: // begin
            return AST::make_beginNode(Datum_Utility::divide_list(datum), local_enviorment);
        case 3: // define
        {
            if (!environment.is_global()) // 并非顶层环境
                throw SchemeException::Incorrect_Form("Not in global enviorment for define");
            std::string name;
            if (datum.getType() != Datum_Type::D_Pair)
                throw SchemeException::Incorrect_Form("Lacking expression for define");
            auto datum_pair = Datum_Utility::Get_Pair(datum);
            if (datum_pair.first.getType() == Datum_Type::D_Pair) // lambda简写,展开简写处理
            {
                datum = datum_pair.first; // 得到名字+参数表
                datum_pair.second = Datum_Utility::make_lambdaExpression(Datum_Utility::Get_Pair(datum).second, datum_pair.second);
                datum_pair.first = Datum_Utility::Get_Pair(datum).first;
            }
            if (datum_pair.first.getType() == Datum_Type::D_Symbol) // 定义符号
            {
                name = Datum_Utility::Get_Symbol(datum_pair.first);
                if (environment.resolve(name) != std::pair<int, int>(-1, -1))
                    throw SchemeException::Double_Definition("Double definition for define");
                AST::ASTNode value = analyze(datum_pair.second, local_enviorment);
                // 分析成功，则加入顶层环境
                return AST::make_setNode(environment.add(name), value);
            }
            else // 非符号
                throw SchemeException::Incorrect_Form("Illegal name for define");
        }
        case 4: // set!
        {
            std::string name;
            if (datum.getType() != Datum_Type::D_Pair)
                throw SchemeException::Incorrect_Form("Lacking expression for set");

            auto datum_pair = Datum_Utility::Get_Pair(datum);
            if (datum_pair.first.getType() != Datum_Type::D_Symbol)
                throw SchemeException::Incorrect_Form("Illegal name for set");
            name = Datum_Utility::Get_Symbol(datum_pair.first);
            if (environment.resolve(name) == std::pair<int, int>(-1, -1))
                throw SchemeException::Incorrect_Form("Undefined variant for set");
            return AST::make_setNode(environment.resolve(name), analyze(datum_pair.second, local_enviorment));
        }
        case 5: // lambda
        {
            if (datum.getType() != Datum_Type::D_Pair)
                throw SchemeException::Incorrect_Form("Illegal form for lambda");

            std::vector<std::string> paraments;
            auto datum_pair = Datum_Utility::Get_Pair(datum);
            if (datum_pair.first.getType() == Datum_Type::D_NIL) // 无参数
                return AST::make_lambdaNode({}, std::nullopt, AST::expression_produce(datum_pair.second, local_enviorment));
            if (datum_pair.first.getType() == Datum_Type::D_Pair)
            {
                auto all_paraments = Datum_Utility::divide_list(datum_pair.first);
                for (size_t i = 0; i + 1 < paraments.size(); i++) // 检查除了最后一个外的其他变量
                {
                    if (all_paraments[i].getType() != Datum_Type::D_Symbol)
                        throw SchemeException::Incorrect_Form("Illegal form for lambda");
                    paraments.push_back(Datum_Utility::Get_Symbol(all_paraments[i]));
                    local_enviorment.add(paraments[paraments.size() - 1]);
                }
                if (all_paraments[all_paraments.size() - 1].getType() == Datum_Type::D_NIL) // 定量参数
                    return AST::make_lambdaNode(paraments, std::nullopt, AST::expression_produce(datum_pair.second, local_enviorment));
                else if (all_paraments[all_paraments.size() - 1].getType() == Datum_Type::D_Symbol &&
                         Datum_Utility::Get_Symbol(all_paraments[all_paraments.size() - 1]) == "rest") // rest
                {
                    local_enviorment.add("rest");
                    return AST::make_lambdaNode(paraments, "rest", AST::expression_produce(datum_pair.second, local_enviorment));
                }
                        }
            else if (datum_pair.first.getType() == Datum_Type::D_Symbol)
            {
                if (Datum_Utility::Get_Symbol(datum_pair.first) != "args")
                    throw SchemeException::Incorrect_Form("Illegal form for 'lambda'");
                local_enviorment.add("args");
                return AST::make_lambdaNode({}, "args", AST::expression_produce(datum_pair.second, local_enviorment));
            }
            // 错误情况
            throw SchemeException::Incorrect_Form("Illegal form for 'lambda'");
        }

        default:
            throw SchemeException::Fatal_Error("analyze keyWord has an unknown error");
        }
    }

    AST::ASTNode analyze(const Datum &datum, Frame::CompileEnv &environment)
    {
        // TODO Analyzer: design the AST and analyze the core language.
        switch (datum.getType())
        {
        case Datum_Type::D_Boolean:
        case Datum_Type::D_Character:
        case Datum_Type::D_Integer:
        case Datum_Type::D_Rational:
        case Datum_Type::D_String:
            return AST::make_literalNode(datum); // 字面量
        case Datum_Type::D_NIL:
            throw SchemeException::Incorrect_Form("Illegal for ()"); // 单独的空表需要拒绝
        case Datum_Type::D_Symbol:
        {
            std::string name = Datum_Utility::Get_Symbol(datum);
            std::pair<int, int> address = environment.resolve(name);
            if (address == std::pair<int, int>(-1, -1))
                throw SchemeException::Incorrect_Form("Undefined variant");
            return AST::make_variableNode(address);
        }
        case Datum_Type::D_Pair:
        {
            auto datum_pair = Datum_Utility::Get_Pair(datum);
            if (datum_pair.first.getType() != Datum_Type::D_Symbol)
                throw SchemeException::Incorrect_Form("Unvalid expression", SchemeException::Position::Analyzer);

            std::string name = Datum_Utility::Get_Symbol(datum_pair.first);
            if (find_keyWord(name) != -1) // 是关键字
                return analyze_keyWord(find_keyWord(name), datum_pair.second, environment);

            std::pair<int, int> address = environment.resolve(name);
            if (address == std::make_pair(-1, -1))
                throw SchemeException::Incorrect_Form("Undefined operator", SchemeException::Position::Analyzer);
        }

        default:
            break;
        }
    }
}
