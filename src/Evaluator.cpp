#include "Evaluator.h"
#include "Primitive.h"
#include "Analyzer.h"
#include "Exception.h"

#include <memory>
#include <ostream>
#include <utility>
#include <vector>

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
            throw SchemeException::Evaluator_Error("Error attempt to get result of tail_call");
        return std::get<Datum>(result);
    }

    bool argument_check(int argument_num, int parameter_num, std::optional<std::string> rest_parameter)
    {
        if (rest_parameter.has_value())
            return argument_num >= parameter_num;
        return argument_num == parameter_num;
    }

    ProcedureDatum::ProcedureDatum(Datum_Type type) : DatumBase(type) {}
    void ProcedureDatum::write(std::ostream &output) const { output << "#<procedure>"; }

    PrimitiveProcedure::PrimitiveProcedure(
        std::string name, std::function<Datum(const std::vector<Datum> &)> function)
        : ProcedureDatum(Datum_Type::D_Primitive), name(std::move(name)),
          function(std::move(function)) {}

    EvalResult PrimitiveProcedure::apply(const std::vector<Datum> &arguments, Env &) const
    {
        return EvalResult(function(arguments));
    }

    Datum make_PrimitiveDatum(std::string name,
                              std::function<Datum(const std::vector<Datum> &)> function)
    {
        return Datum(std::make_shared<PrimitiveProcedure>(std::move(name), std::move(function)));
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
        if (!argument_check(static_cast<int>(arguments.size()),
                            static_cast<int>(parameters.size()), rest_parameter))
            throw SchemeException::Unexpected_Type("Incorrect number of arguments");
        if (body.empty())
            throw SchemeException::Evaluator_Error("Closure body is empty");

        // 每次调用都创建自己的参数帧，父环境是闭包创建时捕获的环境。
        auto local_environment = std::make_shared<Frame::Env>(captured_environment);

        for (size_t index = 0; index < parameters.size(); ++index)
            local_environment->add(arguments[index]);

        if (rest_parameter.has_value())
        {
            std::vector<Datum> rest_arguments;
            for (size_t index = parameters.size(); index < arguments.size(); ++index)
                rest_arguments.push_back(arguments[index]);
            local_environment->add(Datum_Utility::make_proper_list(rest_arguments));
        }

        for (size_t index = 0; index + 1 < body.size(); ++index)
            (void)body[index]->eval(*local_environment, false);

        return body.back()->eval(*local_environment, true);
    }

    namespace
    {
        //尾递归的辅助处理函数
        Datum run_tail_calls(EvalResult eval_result)
        {
            while (std::get_if<TailCall>(&eval_result.result))
            {
                auto tail_call = std::move(std::get<TailCall>(eval_result.result));
                if (tail_call.procedure.getType() != Datum_Type::D_Primitive &&
                    tail_call.procedure.getType() != Datum_Type::D_Closure)
                    throw SchemeException::Unexpected_Type("Attempt to call a non-procedure");
                eval_result = std::static_pointer_cast<ProcedureDatum>(tail_call.procedure.base)
                                  ->apply(tail_call.arguments, *tail_call.environment);
            }
            return eval_result.get_result();
        }
    }

    Datum evaluate(const ASTNodeBase &node, Env &environment, bool tail_position)
    {
        return run_tail_calls(node.eval(environment, tail_position));//计算完调用尾递归处理
    }

    Datum apply(const Datum &procedure, const std::vector<Datum> &arguments, Env &environment)
    {
        if (procedure.getType() != Datum_Type::D_Primitive &&
            procedure.getType() != Datum_Type::D_Closure)
            throw SchemeException::Unexpected_Type("Attempt to call a non-procedure");

        return run_tail_calls(std::static_pointer_cast<ProcedureDatum>(procedure.base)
                                  ->apply(arguments, environment));
    }

    std::shared_ptr<Env> make_global_environment(CompileEnv &compile_environment)
    {
        auto global_environment = std::make_shared<Env>();

        auto add_primitive = [&](const std::string &name,
                                 std::function<Datum(const std::vector<Datum> &)> function)
        {
            compile_environment.add(name);
            global_environment->add(make_PrimitiveDatum(name, std::move(function)));
        };

        add_primitive("+", Primitive::arithmetic_add);
        add_primitive("-", Primitive::arithmetic_minus);
        add_primitive("*", Primitive::arithmetic_multiple);
        add_primitive("/", Primitive::arithmetic_divide);

        add_primitive("=", Primitive::compare_equal);
        add_primitive("<", Primitive::compare_lesser);
        add_primitive(">", Primitive::compare_greater);
        add_primitive("<=", Primitive::compare_nogreater);
        add_primitive(">=", Primitive::compare_nolesser);

        add_primitive("cons", Primitive::list_cons);
        add_primitive("car", Primitive::list_car);
        add_primitive("cdr", Primitive::list_cdr);
        add_primitive("list", Primitive::list_list);

        add_primitive("pair?", Primitive::predicate_pair);
        add_primitive("null?", Primitive::predicate_null);
        add_primitive("list?", Primitive::predicate_list);
        add_primitive("not", Primitive::predicate_not);
        add_primitive("boolean?", Primitive::predicate_boolean);
        add_primitive("number?", Primitive::predicate_number);
        add_primitive("symbol?", Primitive::predicate_symbol);
        add_primitive("eq?", Primitive::predicate_eq);
        add_primitive("equal?", Primitive::predicate_equal);

        add_primitive("write", Primitive::output_write);
        add_primitive("newline", Primitive::output_newline);

        return global_environment;
    }
}

namespace AST
{
    using namespace Evaluator;

    EvalResult LiteralNode::eval(Frame::Env &, bool) const
    {
        return EvalResult(datum);
    }

    EvalResult VariableNode::eval(Frame::Env &environment, bool) const
    {
        return EvalResult(environment.get(address.first, address.second));
    }

    EvalResult CallNode::eval(Frame::Env &environment, bool tail_position) const
    {
        Datum procedure = function->eval(environment, false).get_result();

        std::vector<Datum> argument_datums;
        argument_datums.reserve(arguments.size());
        for (const auto &argument : arguments)
            argument_datums.push_back(argument->eval(environment, false).get_result());

        if (tail_position) // 尾递归
            return EvalResult(TailCall{procedure, argument_datums, environment.shared_from_this()});

        return EvalResult(Evaluator::apply(procedure, argument_datums, environment));
    }

    EvalResult IfNode::eval(Frame::Env &environment, bool tail_position) const
    {
        const Datum test_value = test->eval(environment, false).get_result();
        if (test_value)
            return consequent->eval(environment, tail_position);
        if (alternative.has_value())
            return (*alternative)->eval(environment, tail_position);
        return EvalResult(Datum(std::make_shared<VoidDatum>()));
    }

    Evaluator::EvalResult BeginNode::eval(Frame::Env &environment, bool tail_position) const
    {
        if (expressions.empty())
            throw SchemeException::Evaluator_Error("Empty begin");
        for (std::size_t index = 0; index + 1 < expressions.size(); ++index)
            (void)expressions[index]->eval(environment, false);
        return expressions.back()->eval(environment, tail_position);
    }

    Evaluator::EvalResult DefineNode::eval(Frame::Env &environment, bool) const
    {
        (void)environment.add(evaluate(*value, environment, true));
        return EvalResult(Datum(std::make_shared<VoidDatum>()));
    }

    Evaluator::EvalResult SetNode::eval(Frame::Env &environment, bool) const
    {
        auto [depth, index] = address;
        environment.set(depth, index, evaluate(*value, environment, true));
        return EvalResult(Datum(std::make_shared<VoidDatum>()));
    }

    Evaluator::EvalResult LambdaNode::eval(Frame::Env &environment, bool) const
    {
        return EvalResult(Datum(std::make_shared<ClosureProcedure>(
            parameters, rest_parameter, body, environment.shared_from_this())));
    }
}