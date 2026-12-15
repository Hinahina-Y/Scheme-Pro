#include "Reader.h"
#include "Exception.h"

#include <stdexcept>
#include <limits>

namespace Lexer
{
    namespace
    {
        int64_t gcd(int64_t x,int64_t y)
        {
            if(y==0)
            {
                return x;
            }
            if(x<y)
            {
                std::swap(x,y);
            }
            return gcd(y,x%y);
        }

        int radixTransform(size_t radix,char ch)//进行进制转换
        {
            if(radix==16)
            {
                if(ch>='0'&&ch<='9')
                    return ch-'0';
                else if(ch>='a'&&ch<='f')
                    return ch-'a'+10;
                else if(ch>='A'&&ch<='F')
                    return ch-'A'+10;
                else
                    return -1;
            }
            else if(radix<=10&&radix>=2)
                return (ch-'0'<radix&&ch-'0'>=0)?(ch-'0'):-1;
        }

        int64_t numberGet(size_t radix, std::string s) //返回进制转换的数字，不为数字或必定超过int范围时会返回-1.(即不考虑正负的差异)
        {
            int64_t maxint=(int64_t)std::numeric_limits<int>::max()+1;
            size_t index=0;
            int64_t sum=0;
            if(s.empty())
                return -1;
            while(index<s.size())
            {
                if(!digit_check(radix,s[index]))
                    return -1;
                if(sum*radix+radixTransform(radix,s[index])>maxint)
                    return -1;
                sum=sum*radix+radixTransform(radix,s[index]);
                index++;
            }
            return sum;
        }

        bool isInt(int64_t num,bool negetive)//更精确的处理int范围
        {
            if(negetive)
                return -num>=(int64_t)std::numeric_limits<int>::min();
            else
                return num<=(int64_t)std::numeric_limits<int>::max();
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
        return ch == '+' || ch == '-' ;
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
        if (token.empty())
            return std::nullopt;

        size_t radix = 10, index = 0, ration_index = 0;
        bool negetive = false;
        // 进制处理
        if (token[0] == '#')
        {
            if (token.size() <= 2)
                return std::nullopt;
            if (token[1] == 'b')
                radix = 2;
            else if (token[1] == 'o')
                radix = 8;
            else if (token[1] == 'd')
                radix = 10;
            else if (token[1] == 'x')
                radix = 16;
            else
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
        // 有理数处理
        ration_index = token.find('/', index);
        if (ration_index == std::string::npos)
        {
            int64_t sum=numberGet(radix,token.substr(index));
            if(sum==-1||!isInt(sum,negetive))
                return std::nullopt;
            return negetive?static_cast<int>(-sum):static_cast<int>(sum);
        }
        else
        {
            int64_t numerator=numberGet(radix,token.substr(index,ration_index-index));
            int64_t denominator=numberGet(radix,token.substr(ration_index+1));
            if(numerator==-1||denominator==-1||denominator==0||!isInt(numerator,negetive)||!isInt(denominator,false))
                return std::nullopt;
            int64_t g=gcd(numerator,denominator);
            return std::make_pair(negetive?static_cast<int>(-numerator/g):static_cast<int>(numerator/g),static_cast<int>(denominator/g));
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
        
    }
}
