#include "Analyzer.h"
#include "Exception.h"

#include <utility>

namespace AST
{

    namespace
    {
        ASTNode make_ASTNode(Datum_Utility::Datum literal_datum)
        {
            return ASTNode(std::make_shared<LiteralNode>(literal_datum));
        }

        ASTNode make_ASTNode(std::pair<int, int> variant_address)
        {
            return ASTNode(std::make_shared<VariableNode>(variant_address));
        }

    }

    ASTNode::ASTNode(ASTNodeBase *value) : root(value) {}
    ASTNode::ASTNode(std::shared_ptr<ASTNodeBase> value) : root(std::move(value)) {}
    ASTNodeBase *ASTNode::operator->() const { return root.get(); }
    ASTNodeBase &ASTNode::operator*() const { return *root; }
    ASTNodeBase *ASTNode::get() const { return root.get(); }

}

namespace Analyzer
{

    using Datum_Type = Datum_Utility::Datum_Type;

    AST::ASTNode analyze(const Datum_Utility::Datum &datum, Frame::CompileEnv &environment)
    {
        // TODO Analyzer: design the AST and analyze the core language.
        switch (datum.base->type)
        {
        case Datum_Type::D_Boolean:
        case Datum_Type::D_Character:
        case Datum_Type::D_Integer:
        case Datum_Type::D_Rational:
        case Datum_Type::D_String:
            return AST::make_ASTNode(datum); // 字面量
        case Datum_Type::D_NIL:
            throw SchemeException::Incorrect_Form("Illegal for ()", SchemeException::Position::Analyzer);
        case Datum_Type::D_Symbol:
        {
            std::string name = std::static_pointer_cast<Datum_Utility::SymbolDatum>(datum.base)->value;
            std::pair<int, int> address = environment.resolve(name);
            if (address == std::make_pair(-1, -1))
                throw SchemeException::Incorrect_Form("Undefined variant", SchemeException::Position::Analyzer);
            return AST::make_ASTNode(address);
        }
        case Datum_Type::D_Pair:

        default:
            break;
        }
    }
}
