#include "Reader.h"
#include "Exception.h"

#include <stdexcept>

namespace Lexer
{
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
        return is_digit(ch) || (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
    }

    bool CharSets::is_special_subsequent(char ch)
    {
        // TODO Reader: Which punctuation may follow an identifier's first character?
        char special_subsequent[] = {'+', '.', '\\', '-', '@'};
        for (const auto &s : special_subsequent)
            if (s == ch)
                return true;
        return false;
    }

    bool CharSets::is_peculiar_identifier(char ch)
    {
        // TODO Reader: Which single special characters are identifiers?
        return ch == '+' || ch == '-' || ch == '.';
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
            throw SchemeException::Reader_Error("Undefined radix.");
        }
    }

    std::optional<std::variant<int, std::pair<int, int>>>
    validNumber(const std::string &token)
    {
        // TODO Reader: How should integers and exact rational numbers be distinguished?
        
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

    void consume_line(CharStream &charstream) // 消费一行直到换行或文件末尾
    {
        int character = charstream.peek();
        while (character != EOF && character != '\n')
        {
            character = charstream.get();
        }
    }

    Datum read_datum(CharStream &charstream)
    {
        // TODO Reader: How should atoms, lists, comments, and abbreviations be read?
        throw SchemeException::Reader_Error("Reader implementation is incomplete");
    }
}
