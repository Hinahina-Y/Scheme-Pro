#include "Utility.h"
#include "Exception.h"

#include <algorithm>
#include <numeric>
#include <utility>
#include <stddef.h>
#include <limits>
#include <vector>

namespace Math_Utility
{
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
        return -1;
    }

    bool isInt(int64_t num, bool negetive) // 更精确的处理int范围
    {
        if (negetive)
            return -num >= (int64_t)std::numeric_limits<int>::min();
        else
            return num <= (int64_t)std::numeric_limits<int>::max();
    }

    bool isInt(int64_t num)//对已经有正负的判断
    {
        return num>=(int64_t)std::numeric_limits<int>::min()&&num<=(int64_t)std::numeric_limits<int>::max();
    }

    Rational canceling(Rational num)
    {
        if (num.denominator < 0)
        {
            num.numerator = -num.numerator;
            num.denominator = -num.denominator;
        }
        int64_t g=std::gcd(std::abs(num.numerator),num.denominator);
        return Rational{num.numerator/g,num.denominator/g};
    }

    Rational operator +(const Rational& a,const Rational& b)
    {
        int64_t g=std::gcd(a.denominator,b.denominator);
        Rational sum;
        sum.denominator=a.denominator/g*b.denominator;
        sum.numerator=a.numerator*(b.denominator/g)+b.numerator*(a.denominator/g);
        return canceling(sum);
    }

    Rational operator -(const Rational& a)
    {
        return Rational{-a.numerator,a.denominator};
    }

    Rational operator -(const Rational& a,const Rational& b)
    {
        return a+(-b);
    }

    Rational operator *(const Rational& a,const Rational& b)
    {
        int64_t g1=std::gcd(a.numerator,b.denominator),g2=std::gcd(a.denominator,b.numerator);
        Rational mul;
        mul.numerator=(a.numerator/g1)*(b.numerator/g2);
        mul.denominator=(a.denominator/g2)*(b.denominator/g1);
        return mul;
    }

    Rational operator /(int64_t a,const Rational& b)
    {
        if(b.numerator==0)
            throw SchemeException::Fatal_Error("Divisor can't be zero");
        if(a==1)
        return Rational{b.denominator,b.numerator};
        return canceling(Rational{a*b.denominator,b.numerator});
    }

    Rational operator /(const Rational& a,const Rational& b)
    {
        return a*(1/b);
    }

    bool operator ==(const Rational& a,const Rational& b)
    {
        return a.numerator*b.denominator==a.denominator*b.numerator;
    }

    bool operator ==(const Rational& a,int b)
    {
        return a.denominator*b==a.numerator;
    }

    bool operator <(const Rational& a,const Rational& b)
    {
        return a.numerator*b.denominator<a.denominator*b.numerator;
    }

    bool operator >(const Rational& a,const Rational& b)
    {
        return a.numerator*b.denominator>a.denominator*b.numerator;
    }

    bool operator <=(const Rational& a,const Rational& b)
    {
        return a.numerator*b.denominator<=a.denominator*b.numerator;
    }

    bool operator >=(const Rational& a,const Rational& b)
    {
        return a.numerator*b.denominator>=a.denominator*b.numerator;
    }
}
namespace String_Utility
{
    int find(const std::string& s,const std::vector<std::string> &v)
    {
        auto it=std::find(v.begin(),v.end(),s);
        if(it==v.end())
            return -1;
        return it-v.begin();
    }
}