#include "Evaluator.h"
#include "Primitive.h"
#include "Analyzer.h"
#include "Exception.h"

#include <ostream>
#include <stdexcept>
#include <utility>
#include <sstream>

namespace
{
    [[noreturn]] void evaluation_not_implemented()
    {
        throw std::logic_error("TODO Evaluation: evaluator is not implemented");
    }
}

namespace Evaluator
{
    EvalResult::EvalResult(Datum value) : result(std::move(value)) {}
    EvalResult::EvalResult(TailCall call) : result(std::move(call)) {}
    EvalResult EvalResult::tail_call(Datum procedure, std::vector<Datum> arguments,
                                     std::shared_ptr<Env> environment)
    {
        return TailCall{std::move(procedure), std::move(arguments), std::move(environment)};
    }

    Datum EvalResult::get_result() const
    {
        if (std::get_if<Datum>(&result) == nullptr)
            throw SchemeException::Evaluator_Error("TailCall not implemented");
        return std::get<Datum>(result);
    }

    ProcedureDatum::ProcedureDatum(Datum_Type type) : DatumBase(type) {}
    void ProcedureDatum::write(std::ostream &output) const { output << "#<procedure>"; }

    PrimitiveProcedure::PrimitiveProcedure(
        std::string name, std::function<Datum(const std::vector<Datum> &)> function)
        : ProcedureDatum(Datum_Type::D_Primitive), name(std::move(name)),
          function(std::move(function)) {}

    EvalResult PrimitiveProcedure::apply(const std::vector<Datum> &arguments, Env &) const
    {
        // 在函数内部检查参数个数.在调用阶段，理论需保证所有argument均为字面量，因此无需env
        return EvalResult(function(arguments));
    }

    ClosureProcedure::ClosureProcedure(std::vector<std::string> parameters,
                                       std::optional<std::string> rest_parameter,
                                       std::vector<ASTNode> body,
                                       std::shared_ptr<Env> captured_environment)
        : ProcedureDatum(Datum_Type::D_Closure), parameters(std::move(parameters)),
          rest_parameter(std::move(rest_parameter)), body(std::move(body)),
          captured_environment(std::move(captured_environment)) {}

    EvalResult ClosureProcedure::apply(const std::vector<Datum> &arguments, Env &) const
    {
        // TODO Evaluation: bind arguments in the captured lexical environment.
        if (!argument_check(arguments.size(), parameters.size(), rest_parameter))
            ;
        throw SchemeException::Unexpected_Type("Incorrect number of arguments");

        std::vector<AST::ASTNode> expressions;
        Frame::Env local_environment(captured_environment);
        // 将固定参数值传入形参,并且在当前frame的注册表里注册
        for (size_t index = 0; index < parameters.size(); index++) 
            expressions.push_back(AST::ASTNode(
                std::make_shared<AST::VariableNode>(local_environment.add(arguments[index]))));
        //参数包
        if (rest_parameter.has_value())
            for (size_t index = parameters.size(); index < arguments.size(); index++)
                expressions.push_back(AST::ASTNode(
                std::make_shared<AST::VariableNode>(local_environment.add(arguments[index]))));
        // 执行过程,等价于begin
        for (size_t index = 0; index + 1 < expressions.size(); index++)
            (void)expressions[index]->eval(local_environment, true); // 只取副作用
        return expressions[expressions.size() - 1]->eval(local_environment, true);
    }

    Datum evaluate(const ASTNodeBase &, Env &, bool)
    {
        // TODO Evaluation: evaluate an AST, including tail calls if implemented.
        evaluation_not_implemented();
    }

    Datum apply(const Datum &, const std::vector<Datum> &, Env &)
    {
        // TODO Evaluation: validate and invoke a procedure.
        evaluation_not_implemented();
    }

    std::shared_ptr<Env> make_global_environment(CompileEnv &compile_environment)
    {
        // TODO Evaluation: install primitive names and values in matching slots.
        Env global_environment;
    }
}
// Temporary implementation before subtask3
namespace AST
{
    using namespace Evaluator;

    EvalResult LiteralNode::eval(Frame::Env &environment, bool) const
    {
        return EvalResult(datum);
    }

    EvalResult VariableNode::eval(Frame::Env &environment, bool) const
    {
        return EvalResult(environment.get(address.first, address.second));
    }

    EvalResult CallNode::eval(Frame::Env &environment, bool tail_position) const
    {
        auto result = function->eval(environment, tail_position);
        Datum result_datum = std::get<Datum>(result.result);
        if (result_datum.getType() == Datum_Type::D_Primitive || result_datum.getType() == Datum_Type::D_Closure) // 内建过程或闭包
        {
            std::vector<Datum> argument_datums;
            for (const auto &argument : arguments)
                argument_datums.push_back((argument->eval(environment, tail_position)).get_result());

            if (result_datum.getType() == Datum_Type::D_Primitive)
                return std::static_pointer_cast<PrimitiveProcedure>(result_datum.base)->apply(argument_datums, environment);
            // 调用lambda过程
            Frame::Env local_environment(std::make_shared<Frame::Env>(environment));
            return std::static_pointer_cast<ClosureProcedure>(result_datum.base)->apply(argument_datums, local_environment);
        }
        // 并非函数过程
        std::ostringstream oss;
        result_datum->write(oss);
        throw SchemeException::Unexpected_Type(oss.str() + " is not a procedure");
    }

    EvalResult IfNode::eval(Frame::Env &environment, bool tail_position) const
    {
        if (test->eval(environment, tail_position).get_result())
            return consequent->eval(environment, tail_position);
        if (alternative.has_value())
            return (*alternative)->eval(environment, tail_position);
        return EvalResult(Datum(std::make_shared<VoidDatum>(VoidDatum())));
    }

    Evaluator::EvalResult BeginNode::eval(Frame::Env &environment, bool tail_position) const
    {
        for (size_t index = 0; index + 1 < expressions.size(); index++)
            (void)expressions[index]->eval(environment, tail_position); // 只取副作用
        return expressions[expressions.size() - 1]->eval(environment, tail_position);
    }

    Evaluator::EvalResult DefineNode::eval(Frame::Env &environment, bool tail_position) const
    {
        (void)environment.add(value->eval(environment, tail_position).get_result());
    }

    Evaluator::EvalResult SetNode::eval(Frame::Env &environment, bool tail_position) const
    {
        auto [depth, index] = address;
        environment.set(depth, index, value->eval(environment, tail_position).get_result());
    }

    Evaluator::EvalResult LambdaNode::eval(Frame::Env &environment, bool tail_position) const
    {
        return EvalResult(Datum(std::make_shared<ClosureProcedure>(parameters, rest_parameter, body, environment))); // 返回闭包
    }
}
