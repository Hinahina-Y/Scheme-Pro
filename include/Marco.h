#ifndef SCHEME_PRO_MARCO_H
#define SCHEME_PRO_MARCO_H

#include "Datum.h"
#include "Frame.h"

#include <memory>
#include <optional>

using namespace Datum_Utility;

namespace Marco_Utility
{
    struct Marco_Instantiation // 宏绑定的模式化信息
    {
        Datum template_datum;
        std::unordered_map<std::string, std::pair<Datum, size_t>> identifiers; // 非自由标识符的symbol和其datum绑定,size_t用于储存深度depth,用于处理... 的情况
        bool matching(Datum, Datum, const std::vector<std::string> &, int depth = 0);

        Marco_Instantiation(const Datum &datum) : template_datum{datum}, identifiers{} {};
        void adding(const Marco_Instantiation &);
        bool merging(const Marco_Instantiation &);
        bool different_identifiers(const std::string &, Datum, size_t) const;
    };

    struct Marco
    {
        std::vector<std::string> literal_identifiers; // 字面标识符
        std::vector<std::pair<Datum, Datum>> rules;   // 模式+模版

        std::optional<Marco_Instantiation> matching(const std::vector<Datum> &);
    };
}

#endif