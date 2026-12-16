#include "Reader.h"
#include "Exception.h"

#include <stdexcept>
#include <limits>

namespace Lexer
{
    namespace // 一些有理数，整数处理的工具函数
    {
        int64_t gcd(int64_t x, int64_t y)
        {
            if (y == 0)
                return x;
            if (x < y)
                std::swap(x, y);
            return gcd(y, x % y);
        }

        int getRadix(char ch) // 将字母转化为对应进制值
        {
            switch (ch)
            {
            case 'b':
                return 2;
            case 'o':
                return 8;
            case 'd':
                return 10;
            case 'x':
                return 16;
            default:
                return -1;
            }
        }

        int radixTransform(size_t radix, char ch) // 进行进制转换
        {
            if (radix == 16)
            {
                if (ch >= '0' && ch <= '9')
                    return ch - '0';
                else if (ch >= 'a' && ch <= 'f')
                    return ch - 'a' + 10;
                else if (ch >= 'A' && ch <= 'F')
                    return ch - 'A' + 10;
                else
                    return -1;
            }
            else if (radix <= 10 && radix >= 2)
                return (ch - '0' < radix && ch - '0' >= 0) ? (ch - '0') : -1;
        }

        int64_t numberGet(size_t radix, std::string s) // 返回进制转换的数字，不为数字或必定超过int范围时会返回-1.(即不考虑正负的差异)
        {
            int64_t maxint = (int64_t)std::numeric_limits<int>::max() + 1;
            size_t index = 0;
            int64_t sum = 0;
            if (s.empty())
                return -1;
            while (index < s.size())
            {
                if (!digit_check(radix, s[index]))
                    return -1;
                if (sum * radix + radixTransform(radix, s[index]) > maxint)
                    return -1;
                sum = sum * radix + radixTransform(radix, s[index]);
                index++;
            }
            return sum;
        }

        bool isInt(int64_t num, bool negetive) // 更精确的处理int范围
        {
            if (negetive)
                return -num >= (int64_t)std::numeric_limits<int>::min();
            else
                return num <= (int64_t)std::numeric_limits<int>::max();
        }
    }

    bool validSymbol(const std::string &token)
    {
        // TODO Reader: Which ordinary and peculiar identifiers are valid?
        if (token.empty())
            return false;

        if (token == "+" || token == "-" || token == "...")
            return true;
        // 首字符
        if (!CharSets::is_initial(token[0]))
            return false;
        // 后续字符
        for (const char &ch : token)
        {
            if (!CharSets::is_initial(ch) &&
                !CharSets::is_digit(ch) &&
                !CharSets::is_special_subsequent(ch))
                return false;
        }
        return true;
    }

    bool CharSets::is_digit(char ch)
    {
        // TODO Reader: Which characters are ASCII decimal digits?
        return ch >= '0' && ch <= '9';
    }

    bool CharSets::is_hex_digit(char ch)
    {
        // TODO Reader: Which characters are hexadecimal digits?
        return is_digit(ch) || (ch >= 'a' && ch <= 'f') || (ch >= 'A' && ch <= 'F');
    }

    bool CharSets::is_whitespace(char ch)
    {
        return ch == ' ' || ch == '\t' || ch == '\n' ||
               ch == '\r' || ch == '\v' || ch == '\f';
    }

    bool CharSets::is_initial(char ch)
    {
        // TODO Reader: Which characters may begin an identifier?
        char special_initial[] = {'!', '$', '%', '&', '*', '/', ':', '<', '=', '>', '?', '^', '_', '~'};
        for (const auto &s : special_initial)
            if (s == ch)
                return true;
        return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
    }

    bool CharSets::is_special_subsequent(char ch)
    {
        // TODO Reader: Which punctuation may follow an identifier's first character?
        char special_subsequent[] = {'+', '.', '-', '@'};
        for (const auto &s : special_subsequent)
            if (s == ch)
                return true;
        return false;
    }

    bool CharSets::is_peculiar_identifier(char ch)
    {
        // TODO Reader: Which single special characters are identifiers?
        return ch == '+' || ch == '-';
    }

    bool CharSets::is_delimiter(char ch)
    {
        // TODO Reader: Which whitespace and punctuation characters delimit tokens?
        return is_whitespace(ch) || ch == '(' || ch == ')' ||
               ch == '"' || ch == ';' || ch == '\'';
    }

    bool digit_check(size_t radix, char ch)
    {
        // TODO Reader: How should a digit be checked against the selected radix?
        switch (radix)
        {
        case 2:
            return ch == '0' || ch == '1';
        case 8:
            return ch >= '0' && ch <= '7';
        case 10:
            return CharSets::is_digit(ch);
        case 16:
            return CharSets::is_hex_digit(ch);
        default:
            throw SchemeException::Fatal_Error("Undefined radix.");
        }
    }

    std::optional<std::variant<int, std::pair<int, int>>>
    validNumber(const std::string &token)
    {
        // TODO Reader: How should integers and exact rational numbers be distinguished?
        if (token.empty())
            return std::nullopt;

        size_t radix = 10, index = 0, ration_index = 0;
        bool negetive = false;
        // 进制处理
        if (token[0] == '#')
        {
            if (token.size() <= 2)
                return std::nullopt;
            radix = getRadix(token[1]);
            if (radix == -1)
                return std::nullopt;
            index = 2;
        }

        if (token[index] == '+')
            index++;
        else if (token[index] == '-')
        {
            index++;
            negetive = true;
        }
        // 判断是有理数还是整数
        ration_index = token.find('/', index);
        if (ration_index == std::string::npos)
        {
            int64_t sum = numberGet(radix, token.substr(index));
            if (sum == -1 || !isInt(sum, negetive))
                return std::nullopt;
            return negetive ? static_cast<int>(-sum) : static_cast<int>(sum);
        }
        else
        {
            int64_t numerator = numberGet(radix, token.substr(index, ration_index - index));
            int64_t denominator = numberGet(radix, token.substr(ration_index + 1));
            if (numerator == -1 || denominator == -1 || denominator == 0 || !isInt(numerator, negetive) || !isInt(denominator, false))
                return std::nullopt;
            int64_t g = gcd(numerator, denominator);
            return std::make_pair(negetive ? static_cast<int>(-numerator / g) : static_cast<int>(numerator / g), static_cast<int>(denominator / g));
        }
    }
}

namespace Reader
{

    CharStream::CharStream(std::istream &input) : in_(input) {}

    int CharStream::peek() const
    {
        return in_.peek();
    }

    int CharStream::get()
    {
        const int character = in_.get();
        if (character == '\n')
            ++line_;
        return character;
    }

    namespace // 给reader的一些工具函数
    {
        void consume_line(CharStream &charstream) // 消费一行直到换行符处或文件末尾处
        {
            int character = charstream.peek();
            while (character != EOF && character != '\n')
            {
                character = charstream.get();
            }
        }

        void skip_trivia(CharStream &charstream) // 跳过不改变语义的字符,输入流停留在文件末尾或者第一个有语义的字符上
        {
            int character = charstream.peek();
            while (character != EOF && (character == ';' || Lexer::CharSets::is_whitespace(static_cast<char>(character))))
            {
                if (character == ';')
                {
                    consume_line(charstream);
                    character = charstream.peek();
                }
                else
                {
                    character = charstream.get();
                    character = charstream.peek();
                }
            }
        }

        std::string read_token(CharStream &charstream) // 读到分隔符，作为一个token
        {
            std::string token = "";
            int character = charstream.peek();
            while (character != EOF && !Lexer::CharSets::is_delimiter(character))
            {
                token += static_cast<char>(character);
                (void)charstream.get();
                character = charstream.peek();
            }
            return token;
        }

        Datum read_pairDatum(CharStream &charstream) // 读取pair/list
        {
            std::vector<Datum> datum_list;
            skip_trivia(charstream);
            std::string token;

            int character = charstream.peek();

            while (character != EOF)
            {
                if (character == '.') // 判断是否是dot,不是则按正常逻辑处理
                {
                    token = read_token(charstream);
                    if (token == ".") // 是dot
                    {
                        if (datum_list.empty()) // 点前为空
                            throw SchemeException::Reading_Error("Undefined format for a dotted list.", SchemeException::Position::Reader);
                        skip_trivia(charstream);
                        datum_list.push_back(read_datum(charstream));
                        skip_trivia(charstream);
                        character = charstream.peek();
                        if (character != ')')
                            throw SchemeException::Reading_Error("Undefined format for a dotted list.", SchemeException::Position::Reader);
                        (void)charstream.get(); // 消费 dotted list 末尾的 ')'
                        break;
                    }
                    else // 不是dot,判断是否是symbol
                    {
                        if (!Lexer::validSymbol(token))
                            throw SchemeException::Reading_Error("Undefined format for a token.", SchemeException::Position::Reader);
                        datum_list.push_back(make_symbolDatum(token));
                        skip_trivia(charstream);
                        character = charstream.peek();
                    }
                    continue;
                }

                if (character == ')') // 处理并非dotted list的结束情况,最后一个点对的第二个元素要是空表
                {
                    datum_list.push_back(NilAccessor::nil_datum()); // 末尾加空列表
                    (void)charstream.get();
                    break;
                }

                datum_list.push_back(read_datum(charstream)); // 可能抛出错误，有错误直接返回上一级处理.
                skip_trivia(charstream);
                character = charstream.peek();
            }
            // 判断右括号是否匹配
            if (character == EOF)
                throw SchemeException::Reading_Error("Undefined format for a list:Existing a mismatched '('", SchemeException::Position::Reader);

            for (size_t index = datum_list.size() - 1; index > 0; index--) // 嵌套
                datum_list[index - 1] = make_pairDatum(datum_list[index - 1], datum_list[index]);
            return datum_list[0];
        }

        Datum read_stringDatum(CharStream &charstream)
        {
            int character = charstream.peek();
            std::string s = "";
            if (character != EOF)
                (void)charstream.get();

            while (character != EOF)
            {
                if (character == '\\')
                {
                    character = charstream.get();
                    switch (character)
                    {
                    case EOF:
                        throw SchemeException::Reading_Error("EOF after \\", SchemeException::Position::Reader);
                    case 'n':
                        s += "\n";
                        break;
                    case 't':
                        s += "\t";
                        break;
                    case '\\':
                        s += "\\";
                        break;
                    case '\"':
                        s += "\"";
                        break;

                    default:
                        throw SchemeException::Reading_Error("Inlegal input", SchemeException::Position::Reader);
                    }
                    character = charstream.get();
                }
                else if (character == '\"')
                    break;
                else
                {
                    s += static_cast<char>(character);
                    character = charstream.get();
                }
            }
            if (character == EOF)
                throw SchemeException::Reading_Error("Unclosed string", SchemeException::Position::Reader);
            return make_datum<std::string, Datum_Type::D_String>(s);
        }

        Datum read_hash(CharStream &charstream) // 处理 # 及其后内容
        {
            (void)charstream.get(); // 先消费 '#'

            if (charstream.peek() == '\\') // #\( 含分隔符，不能直接 read token
            {
                (void)charstream.get();
                int character = charstream.peek();
                if (character == EOF)
                    throw SchemeException::Reading_Error("EOF after #\\", SchemeException::Position::Reader);
                if (Lexer::CharSets::is_whitespace(character))
                    throw SchemeException::Reading_Error("Lacking character after #\\", SchemeException::Position::Reader);

                (void)charstream.get();

                if (charstream.peek() == EOF || Lexer::CharSets::is_delimiter(charstream.peek()))
                    return make_datum<char, Datum_Type::D_Character>(character);
                throw SchemeException::Reading_Error("More than one character after #\\", SchemeException::Position::Reader);
            }

            std::string token = "#" + read_token(charstream);
            if (token.size() < 2)
                throw SchemeException::Reading_Error("Undefined format for #", SchemeException::Position::Reader);
            switch (token[1])
            {
            case 't':
            case 'f':
                return token.size() == 2
                           ? (make_datum<bool, Datum_Type::D_Boolean>(token[1] == 't'))
                           : throw SchemeException::Reading_Error("Undefined format for #" + token[1], SchemeException::Position::Reader);
            default:
                std::optional<std::variant<int, std::pair<int, int>>>
                    number = Lexer::validNumber(token);
                if (number.has_value())
                    return std::get_if<int>(&number.value()) == nullptr
                               ? make_rationalDatum(std::get<std::pair<int, int>>(number.value()))
                               : make_datum<int, Datum_Type::D_Integer>(std::get<int>(number.value()));
            }
            throw SchemeException::Reading_Error("Undefined format for #", SchemeException::Position::Reader);
        }

        Datum read_quote(CharStream &charstream) // '的缩写展开
        {
            Datum inner = read_datum(charstream);
            Datum quote_symbol = make_symbolDatum("quote");
            Datum quote_tail = make_pairDatum(inner, NilAccessor::nil_datum());
            return make_pairDatum(quote_symbol, quote_tail);
        }
    }

    Datum read_datum(CharStream &charstream)
    {
        // TODO Reader: How should atoms, lists, comments, and abbreviations be read?
        skip_trivia(charstream);
        int character = charstream.peek();
        if (character == EOF)
            throw SchemeException::Reading_Error("No vaild token in the remaining charstream.", SchemeException::Position::Reader); // 故障处理在主函数里处理
        switch (character)
        {
        case '(':
            (void)charstream.get();
            return read_pairDatum(charstream);
        case ')':
            (void)charstream.get();
            throw SchemeException::Reading_Error("Undefined format for ')'", SchemeException::Position::Reader);
        case '"':
            (void)charstream.get();
            return read_stringDatum(charstream);
        case '#':
            return read_hash(charstream);
        case '\'':
            (void)charstream.get();
            return read_quote(charstream);
        default:
            std::string token = read_token(charstream);
            std::optional<std::variant<int, std::pair<int, int>>>
                number = Lexer::validNumber(token);
            // 整数或有理数
            if (number.has_value())
                return std::get_if<int>(&number.value()) == nullptr
                           ? make_rationalDatum(std::get<std::pair<int, int>>(number.value()))
                           : make_datum<int, Datum_Type::D_Integer>(std::get<int>(number.value()));
            // 符号
            if (Lexer::validSymbol(token))
                return make_symbolDatum(token);
            else
                throw SchemeException::Reading_Error("Undefined format for a token.", SchemeException::Position::Reader);
        }
    }
}
