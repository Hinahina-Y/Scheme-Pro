#ifndef SCHEME_PRO_ANALYZER_H
#define SCHEME_PRO_ANALYZER_H

#include "Datum.h"
#include "Evaluator.h"
#include "Frame.h"

#include <memory>

namespace AST
{
    class ASTNodeBase
    {
    public:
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
    };

    class VariableNode : public ASTNodeBase // 一个可变的node，因为对于变量需要根据运行期调整实值
    {
    private:
        std::pair<int, int> address; // 存储depth,index
    public:
        VariableNode(std::pair<int, int> variant_address) : address(variant_address) {};
    };
}

namespace Analyzer
{
    AST::ASTNode analyze(const Datum_Utility::Datum &, Frame::CompileEnv &);
}

#endif
