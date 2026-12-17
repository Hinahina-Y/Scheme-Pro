#ifndef SCHEME_PRO_ANALYZER_H
#define SCHEME_PRO_ANALYZER_H

#include "Datum.h"
#include "Evaluator.h"
#include "Frame.h"

#include <memory>

namespace AST
{

    enum class ASTNode_Type
    {
        A_Literal,
        A_Variable,
        A_Call,
        A_If,
        A_Begin,
        A_Define,
        A_Set,
        A_Lambda,
    };
    class ASTNodeBase
    {
    public:
        ASTNode_Type type;
        virtual ~ASTNodeBase() = default;
        virtual Evaluator::EvalResult eval(Frame::Env &, bool tail_position) const = 0;
    };

    class ASTNode
    {
    public:
        std::shared_ptr<ASTNodeBase> root;
        ASTNode(ASTNodeBase *);
        explicit ASTNode(std::shared_ptr<ASTNodeBase>);
        ASTNodeBase *operator->() const;
        ASTNodeBase &operator*() const;
        [[nodiscard]] ASTNodeBase *get() const;
    };

    class LiteralNode : public ASTNodeBase // 字面量node,包括常量和quote
    {
    private:
        Datum_Utility::Datum datum;

    public:
        LiteralNode(Datum_Utility::Datum literal_datum) : datum(literal_datum) {};
        Evaluator::EvalResult eval(Frame::Env &, bool tail_position) const override;
    };

    class VariableNode : public ASTNodeBase // 一个可变的node，因为对于变量需要根据运行期调整实值
    {
    private:
        std::pair<int, int> address; // 存储depth,index
    public:
        VariableNode(std::pair<int, int> variant_address) : address(variant_address) {};
        Evaluator::EvalResult eval(Frame::Env &, bool tail_position) const override;
    };

    class CallNode : public ASTNodeBase // 负责执行过程的语法node
    {
    private:
        ASTNode function;               // 函数体/过程
        std::vector<ASTNode> arguments; // 参数
    public:
        CallNode(ASTNode call_function, const std::vector<ASTNode> &call_arguments) : function(call_function), arguments(call_arguments) {};
        Evaluator::EvalResult eval(Frame::Env &, bool tail_position) const override;
    };

    class IfNode : public ASTNodeBase
    {
    private:
        ASTNode test;
        ASTNode consequent;
        std::optional<ASTNode> alternative;

    public:
        IfNode(ASTNode if_test, ASTNode if_consequent, ASTNode if_alternative) : test(if_test), consequent(if_consequent), alternative(if_alternative) {};
        IfNode(ASTNode if_test, ASTNode if_consequent) : test(if_test), consequent(if_consequent), alternative(std::nullopt) {};
        Evaluator::EvalResult eval(Frame::Env &, bool tail_position) const override;
    };

    class BeginNode : public ASTNodeBase
    {
    private:
        std::vector<ASTNode> expressions; // 表达式
    public:
        BeginNode(const std::vector<ASTNode> &begin_expressions) : expressions(begin_expressions) {};
        Evaluator::EvalResult eval(Frame::Env &, bool tail_position) const override;
    };

    class DefineNode : public ASTNodeBase
    {
    private:
        std::string name;
        ASTNode value;

    public:
        DefineNode(const std::string &define_name, ASTNode define_value) : name(define_name), value(define_value) {};
        Evaluator::EvalResult eval(Frame::Env &, bool tail_position) const override;
    };
    class SetNode : public ASTNodeBase
    {
    private:
        std::pair<int, int> address; // 存储变量depth,index
        ASTNode value;

    public:
        SetNode(std::pair<int, int> set_address, ASTNode set_value) : address(set_address), value(set_value) {};
        Evaluator::EvalResult eval(Frame::Env &, bool tail_position) const override;
    };

    class LambdaNode : public ASTNodeBase
    {
    private:
        std::vector<std::string> parameters;
        std::optional<std::string> rest_parameter; // 参照闭包设置的,参数以及传参类型
        ASTNode body;                              // 单过程或多过程，可以完全等效于begin
    public:
        LambdaNode(const std::vector<std::string> &lambda_parameters, ASTNode lambda_body) : parameters(lambda_parameters), body(lambda_body) {};
        LambdaNode(const std::vector<std::string> &lambda_parameters, const std::string lambda_rest_parameter, ASTNode lambda_body) : parameters(lambda_parameters), rest_parameter(lambda_rest_parameter), body(lambda_body) {};
        Evaluator::EvalResult eval(Frame::Env &, bool tail_position) const override;
    };
}

namespace Analyzer
{
    AST::ASTNode analyze(const Datum_Utility::Datum &, Frame::CompileEnv &);
}

#endif
