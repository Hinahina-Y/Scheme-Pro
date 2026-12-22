//bonus: finish A&D
#include "Reader.h"
#include "Expander.h"
#include "Analyzer.h"
#include "Evaluator.h"
#include "Exception.h"

#include <cstdio>
#include <iostream>

#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

namespace
{
    bool stdin_is_interactive()
    {
#ifdef _WIN32
        return _isatty(_fileno(stdin)) != 0;
#else
        return isatty(fileno(stdin)) != 0;
#endif
    }
}

namespace
{
    bool skip_trivia(Reader::CharStream &input)
    {
        while (input.peek() != -1)
        {
            const int character = input.peek();
            if (std::isspace(static_cast<unsigned char>(character)))
            {
                input.get();
            }
            else if (character == ';')
            {
                while (input.peek() != -1 && input.get() != '\n')
                {
                }
            }
            else
            {
                return true;
            }
        }
        return false;
    }
}

int main()
{
    const bool interactive = stdin_is_interactive();

    // 创建 CompileEnv 和运行时全局环境
    Frame::CompileEnv compile_environment;
    auto env_ptr = Evaluator::make_global_environment(compile_environment);
    // 创造持久的expander
    Expander::Expander expander;

    Reader::CharStream input(std::cin);

    while (true)
    {
        if (interactive)
        {
            std::cout << "scheme> " << std::flush;
        }

        if (!skip_trivia(input))
            break; // 正常EOF

        try
        {
            auto datum = Reader::read_datum(input);
            auto expand_datum = expander.expand_top_level(datum);
            if (!expand_datum)
                continue;
            expander.register_aliases(compile_environment);
            datum = expand_datum.value();
            auto ast_node = Analyzer::analyze(datum, compile_environment);
            auto result = Evaluator::evaluate(*ast_node, *env_ptr, true);
            if (result.getType() != Datum_Utility::Datum_Type::D_Void)
            {
                result->write(std::cout);
                std::cout << '\n';
            }
        }
        catch (const std::runtime_error &e)
        {
            std::cerr << e.what() << '\n';
        }

        // 读入 → 分析 → 求值
        // 正常结果写 std::cout，错误诊断写 std::cerr
    }

    return 0;
}