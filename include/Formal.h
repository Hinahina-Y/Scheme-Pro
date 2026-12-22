#ifndef SCHEME_PRO_FORMALS_H
#define SCHEME_PRO_FORMALS_H

#include "Datum.h"

#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace Formal
{
    [[noreturn]] void analyzer_error(const std::string &message);

    struct Formals
    {
        std::vector<std::string> parameters;
        std::optional<std::string> rest_parameter;
    };

    Formals parse_formals(const Datum_Utility::Datum &);

} // namespace Formal

#endif