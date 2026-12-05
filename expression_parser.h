#pragma once
#include <string>
#include <cstddef>


class ExpressionParser
{
public:
	ExpressionParser(const std::string& formula);
    double calculate(double x, double y);

private:
    std::string formula;
    std::size_t currentPosition;
    double x;
    double y;

    double readExpression();
    double readMultiplyDivide();
    double readPower();
    double readSign();
    double readValue();
    double readBrackets();

    void skipSpaces();
};