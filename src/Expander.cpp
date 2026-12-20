#include "Expander.h"
#include "Exception.h"

namespace Expander {

    struct Marco
    {
        std::string marco_name;
        std::vector<std::string> identifiers;
        std::vector<std::pair<Datum_Utility::Datum,Datum_Utility::Datum>> rules;//模式+模版
    };

    struct Expander::Impl {
        // TODO Expander: design persistent macro, definition-section and hygiene state.
        int64_t alias_id;//记录当前的别名id,可以相信程序内的别名数不会使其越界
        std::vector<Marco> marcos;
        static int is_derived(const std::string& symbol_name);//一个symbol name是派生词,不是返回-1
        static int is_keyword(const std::string& symbol_name);//一个symbol name是关键词,不是返回-1
        int is_marcoName(const std::string& symbol_name);//一个symbol name是已有宏名,不是返回-1
        static bool is_synatx(const std::string& symbol_name);//一个symbol name是其他关键语法，为了防止判断冲突，本项目不允许这些作为宏名
        void define_synatx(const std::vector<Datum_Utility::Datum>&);
        Datum_Utility::Datum expand_marco(const std::vector<Datum_Utility::Datum>& );
        Datum_Utility::Datum expand_keyword(const std::vector<Datum_Utility::Datum>& );
        Datum_Utility::Datum expand_derived(const std::vector<Datum_Utility::Datum>& );
        Datum_Utility::Datum expand(const std::vector<Datum_Utility::Datum>& );//逐项进行非顶层展开,返回合并的结果
        Datum_Utility::Datum expand(const Datum_Utility::Datum&);//进行非顶层展开
    };

    Expander::Expander() : impl_(std::make_unique<Impl>()) {}
    Expander::~Expander() = default;
    Expander::Expander(Expander&&) noexcept = default;
    Expander& Expander::operator=(Expander&&) noexcept = default;

    std::optional<Datum_Utility::Datum>
    Expander::expand_top_level(const Datum_Utility::Datum& datum)
    {
        // TODO Expander: use impl_ to expand one datum or record a macro definition.
        // Default pass-through lets core-only INTEGRATION tests run before Subtask 5.
        using namespace Datum_Utility;
        if(datum.getType()!=Datum_Type::D_Pair)
            return datum;
        auto datums=divide_proper_list(datum);
        if(!datums||(datums.value().empty()))
            return datum;
        
        if(datums.value()[0].getType()==Datum_Type::D_Symbol)
        {
            std::string symbol_name=Get_Symbol(datums.value()[0]);
            if(symbol_name=="define-syntax")//宏定义
            {
                impl_->define_synatx(datums.value());
                return std::nullopt;
            }
            if(impl_->is_marcoName(symbol_name)!=-1)
                return impl_->expand_marco(datums.value());
            if(Impl::is_keyword(symbol_name)!=-1)
                return impl_->expand_keyword(datums.value());
            if(Impl::is_derived(symbol_name)!=-1)
            return impl_->expand_derived(datums.value());
            return impl_->expand(datum);
        }
        else if(datums.value()[0].getType()==Datum_Type::D_Pair)
            return impl_->expand(datums.value());
        return datum;
    }

    void Expander::register_aliases(Frame::CompileEnv&) const
    {
        // TODO Expander: register definition-site aliases from impl_ in the compile environment.
    }
}
