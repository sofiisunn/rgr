#include "expression_parser.h"
#include <cctype>
#include <cstdlib>
#include <stdexcept>
#include <cmath>

ExpressionParser::ExpressionParser(const std::string& formula)
    : formula(formula), currentPosition(0), x(0), y(0)
{
}

double ExpressionParser::calculate(double x, double y)
{
    currentPosition = 0;
    this->x = x;
    this->y = y;

    double result = readExpression();

    skipSpaces();

    if (currentPosition != formula.length())
    {
        throw std::runtime_error("Зайві символи у формулі");
    }

    if (!std::isfinite(result))
        return std::nan("");

    return result;
}

void ExpressionParser::skipSpaces()
{
    while (currentPosition < formula.length() &&
        std::isspace(static_cast<unsigned char>(formula[currentPosition])))
    {
        currentPosition++;
    }
}

double ExpressionParser::readBrackets()
{
    skipSpaces();

    if (currentPosition >= formula.length() ||
        formula[currentPosition] != '(')
    {
        throw std::runtime_error("Очікується відкриваюча дужка");
    }

    currentPosition++;

    double result = readExpression();

    skipSpaces();

    if (currentPosition >= formula.length() ||
        formula[currentPosition] != ')')
    {
        throw std::runtime_error("Пропущена закриваюча дужка");
    }

    currentPosition++;

    return result;
}

double ExpressionParser::readValue()
{
    skipSpaces();

    if (currentPosition >= formula.length())
    {
        throw std::runtime_error("Некоректна формула");
    }

    char currentChar = formula[currentPosition];

    if (currentChar == '(')
        return readBrackets();

    if (std::isdigit(static_cast<unsigned char>(currentChar)) ||
        currentChar == '.')
    {
        const char* start = formula.c_str() + currentPosition;
        char* end = nullptr;

        double number = std::strtod(start, &end);

        if (end == start)
        {
            throw std::runtime_error("Неправильне число");
        }

        currentPosition = static_cast<std::size_t>(
            end - formula.c_str());

        return number;
    }

    if (std::isalpha(static_cast<unsigned char>(currentChar)))
    {
        std::string name;

        while (currentPosition < formula.length() &&
            std::isalpha(static_cast<unsigned char>(
                formula[currentPosition])))
        {
            name += formula[currentPosition];
            currentPosition++;
        }

        if (name == "x") return x;
        if (name == "y") return y;
        if (name == "pi") return 3.141592653589793;
        if (name == "e") return 2.718281828459045;

        if (name != "sin" && name != "cos" && name != "tan" &&
            name != "sqrt" && name != "abs" && name != "log" &&
            name != "exp")
        {
            throw std::runtime_error("Невідома функція: " + name);
        }

        double argument = readBrackets();

        if (name == "sin") return std::sin(argument);
        if (name == "cos") return std::cos(argument);
        if (name == "tan") return std::tan(argument);
        if (name == "sqrt") return std::sqrt(argument);
        if (name == "abs") return std::abs(argument);
        if (name == "log") return std::log(argument);
        if (name == "exp") return std::exp(argument);

    }

    throw std::runtime_error("Невідоме значення у формулі");
}

double ExpressionParser::readSign()
{
    skipSpaces();

    if (currentPosition < formula.length())
    {
        char operation = formula[currentPosition];

        if (operation == '+')
        {
            currentPosition++;
            return readSign();
        }

        if (operation == '-')
        {
            currentPosition++;
            return -readSign();
        }
    }

    return readPower();
}

double ExpressionParser::readPower()
{
    double base = readValue();

    skipSpaces();

    if (currentPosition < formula.length() &&
        formula[currentPosition] == '^')
    {
        currentPosition++;

        double exponent = readSign();

        return std::pow(base, exponent);
    }

    return base;
}

double ExpressionParser::readMultiplyDivide()
{
    double result = readSign();

    while (true)
    {
        skipSpaces();

        if (currentPosition >= formula.length())
            break;

        char operation = formula[currentPosition];

        if (operation != '*' && operation != '/')
            break;

        currentPosition++;

        double nextValue = readSign();

        if (operation == '*')
        {
            result *= nextValue;
        }
        else
        {
            result /= nextValue;
        }
    }

    return result;
}

double ExpressionParser::readExpression()
{
    double result = readMultiplyDivide();

    while (true)
    {
        skipSpaces();

        if (currentPosition >= formula.length())
            break;

        char operation = formula[currentPosition];

        if (operation != '+' && operation != '-')
            break;

        currentPosition++;

        double nextValue = readMultiplyDivide();

        if (operation == '+')
        {
            result += nextValue;
        }
        else
        {
            result -= nextValue;
        }
    }

    return result;
}