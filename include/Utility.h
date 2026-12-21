#ifndef SCHEME_PRO_UTILITY_H
#define SCHEME_PRO_UTILITY_H

#include <cstdint>
#include <stddef.h>
#include <utility>
#include <string>
#include <vector>

namespace Math_Utility
{

    int getRadix(char ch); // 将字母转化为对应进制值

    int radixTransform(size_t radix, char ch); // 进行进制转换

    bool isInt(int64_t num, bool negetive); // 更精确的处理int范围
    bool isInt(int64_t num);                // 对已经有正负的判断

    struct Rational // 分子/分母的有理数,能存中间量.分母要求>0
    {
        int64_t numerator;
        int64_t denominator;
    };

    Rational canceling(Rational num); // 约分,事实上，所有rational函数的返回值都约定最简

    Rational operator+(const Rational &a, const Rational &b);
    Rational operator-(const Rational &a, const Rational &b);
    Rational operator-(const Rational &a);
    Rational operator*(const Rational &a, const Rational &b);
    Rational operator/(const Rational &a, const Rational &b);
    Rational operator/(int64_t a, const Rational &b);
    bool operator==(const Rational &a, const Rational &b);
    bool operator==(const Rational &a, int b);
    bool operator<(const Rational &a, const Rational &b);
    bool operator>(const Rational &a, const Rational &b);
    bool operator<=(const Rational &a, const Rational &b);
    bool operator>=(const Rational &a, const Rational &b);
}

namespace String_Utility
{
    int find(const std::string &s, const std::vector<std::string> &v);
}

#endif