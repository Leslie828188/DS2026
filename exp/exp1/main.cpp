#include "../../mystl/linear.hpp"

#include <cctype>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

bool digit(char ch) { return ch >= '0' && ch <= '9'; }

int priority(char operation) {
    if (operation == 'p' || operation == 'n') return 3;
    if (operation == '*' || operation == '/') return 2;
    return 1;
}

void reduce(mystl::Stack<double>& values, mystl::Stack<char>& operators) {
    const char operation = operators.pop();
    if (values.empty()) throw std::runtime_error("缺少操作数");
    const double right = values.pop();

    if (operation == 'p' || operation == 'n') {
        values.push(operation == 'n' ? -right : right);
        return;
    }

    if (values.empty()) throw std::runtime_error("缺少操作数");
    const double left = values.pop();
    double result = 0;
    switch (operation) {
        case '+': result = left + right; break;
        case '-': result = left - right; break;
        case '*': result = left * right; break;
        case '/':
            if (right == 0) throw std::runtime_error("除零");
            result = left / right;
            break;
    }
    if (!std::isfinite(result)) throw std::runtime_error("结果超出数值范围");
    values.push(result);
}

double evaluate(const std::string& expression) {
    mystl::Stack<double> values;
    mystl::Stack<char> operators;
    std::size_t open = 0;
    bool needs_value = true;

    for (std::size_t i = 0; i < expression.size();) {
        const char ch = expression[i];
        if (std::isspace(static_cast<unsigned char>(ch))) {
            ++i;
            continue;
        }
        if (digit(ch) || ch == '.') {
            if (!needs_value) throw std::runtime_error("缺少运算符");
            const auto start = i;
            bool has_digit = false;
            bool has_point = false;
            while (i < expression.size() && (digit(expression[i]) || expression[i] == '.')) {
                if (expression[i] == '.') {
                    if (has_point) throw std::runtime_error("小数格式错误");
                    has_point = true;
                } else {
                    has_digit = true;
                }
                ++i;
            }
            if (!has_digit) throw std::runtime_error("小数格式错误");
            try {
                values.push(std::stod(expression.substr(start, i - start)));
            } catch (const std::out_of_range&) {
                throw std::runtime_error("数值超出范围");
            }
            needs_value = false;
            continue;
        }

        ++i;
        if (ch == '(') {
            if (!needs_value) throw std::runtime_error("左括号前缺少运算符");
            operators.push(ch);
            ++open;
        } else if (ch == ')') {
            if (open == 0) throw std::runtime_error("括号不匹配");
            if (needs_value) throw std::runtime_error("右括号前缺少操作数");
            while (operators.top() != '(') reduce(values, operators);
            operators.pop();
            --open;
        } else if (ch == '+' || ch == '-' || ch == '*' || ch == '/') {
            if (needs_value) {
                if (ch != '+' && ch != '-') throw std::runtime_error("缺少操作数");
                operators.push(ch == '-' ? 'n' : 'p');
                continue;
            }
            while (!operators.empty() && operators.top() != '(' &&
                   priority(operators.top()) >= priority(ch)) {
                reduce(values, operators);
            }
            operators.push(ch);
            needs_value = true;
        } else {
            throw std::runtime_error("存在非法字符");
        }
    }

    if (open != 0) throw std::runtime_error("括号不匹配");
    if (needs_value) throw std::runtime_error("缺少操作数");
    while (!operators.empty()) reduce(values, operators);
    return values.pop();
}

void print_result(const std::string& line) {
    try {
        const double result = evaluate(line);
        std::cout << std::setprecision(15) << (result == 0 ? 0 : result) << '\n';
    } catch (const std::runtime_error& error) {
        std::cout << "错误：" << error.what() << '\n';
    }
}

void read_expressions(std::istream& input) {
    for (std::string line; std::getline(input, line);) print_result(line);
    if (input.bad()) throw std::runtime_error("读取表达式失败");
}

}

int main(int argc, char* argv[]) {
    try {
        const std::string argument = argc == 2 ? argv[1] : "";
        if (argc == 1 || argument == "--demo") {
            const char* examples[] = {"2 + 3 * (4 - 1)", "8 / 4 / 2", "10.5 + 0.5",
                                      "1 / (2 - 2)", "(1 + 2", "3 +", "2 * -(3 + 4)"};
            for (const auto* expression : examples) {
                std::cout << expression << " => ";
                print_result(expression);
            }
        } else if (argc == 2 && argument == "-") {
            read_expressions(std::cin);
        } else if (argc == 2) {
            std::ifstream input(argument);
            if (!input) throw std::runtime_error("无法打开表达式文件");
            read_expressions(input);
        } else {
            throw std::runtime_error("用法：exp1 [--demo|-|表达式文件]");
        }
    } catch (const std::exception& error) {
        std::cerr << "错误：" << error.what() << '\n';
        return 1;
    }
}
