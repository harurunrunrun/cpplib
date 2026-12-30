#ifndef CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_INTERVAL_PARTITION_PARENTHESIZED_EXPRESSION_EXTREMA_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_INTERVAL_PARTITION_PARENTHESIZED_EXPRESSION_EXTREMA_HPP_INCLUDED

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

struct ParenthesizedExpressionExtrema {
    unsigned long long minimum;
    unsigned long long maximum;
};

inline ParenthesizedExpressionExtrema parenthesized_expression_extrema(
    const std::string& expression
){
    std::vector<unsigned long long> numbers;
    std::vector<char> operators;
    std::size_t position = 0;
    while(position < expression.size()){
        if(!std::isdigit(static_cast<unsigned char>(expression[position])))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: expected number "
                "(parenthesized_expression_extrema)."
            );
        }
        unsigned long long value = 0;
        while(position < expression.size() &&
              std::isdigit(static_cast<unsigned char>(expression[position]))){
            const int digit = expression[position] - '0';
            if(value > (std::numeric_limits<unsigned long long>::max() - digit) / 10)[[unlikely]]{
                throw std::overflow_error(
                    "library assertion fault: number overflow "
                    "(parenthesized_expression_extrema)."
                );
            }
            value = value * 10 + static_cast<unsigned long long>(digit);
            position++;
        }
        numbers.push_back(value);
        if(position == expression.size()) break;
        const char operation = expression[position++];
        if(operation != '+' && operation != '*')[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: invalid operator "
                "(parenthesized_expression_extrema)."
            );
        }
        operators.push_back(operation);
    }
    if(numbers.empty() || operators.size() + 1 != numbers.size())[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: malformed expression "
            "(parenthesized_expression_extrema)."
        );
    }
    using Value = unsigned long long;
    constexpr Value limit = std::numeric_limits<Value>::max();
    const auto combine = [](Value left, Value right, char operation){
        const unsigned __int128 result = operation == '+'
            ? static_cast<unsigned __int128>(left) + right
            : static_cast<unsigned __int128>(left) * right;
        if(result > limit)[[unlikely]]{
            throw std::overflow_error(
                "library assertion fault: result overflow "
                "(parenthesized_expression_extrema)."
            );
        }
        return static_cast<Value>(result);
    };

    const std::size_t n = numbers.size();
    if(n == 1) return {numbers.front(), numbers.front()};
    const bool has_zero = std::find(numbers.begin(), numbers.end(), 0) != numbers.end();
    if(!has_zero || std::find(operators.begin(), operators.end(), '*') == operators.end()){
        // For positive operands, a*(b+c) >= a*b+c and (a+b)*c >= a+b*c.
        // Thus products first minimize the value, and sums first maximize it.
        const auto evaluate = [&](char first, char second){
            Value total = second == '+' ? 0 : 1;
            Value term = numbers.front();
            for(std::size_t i = 1; i < n; ++i){
                if(operators[i - 1] == first){
                    term = combine(term, numbers[i], first);
                }else{
                    total = combine(total, term, second);
                    term = numbers[i];
                }
            }
            return combine(total, term, second);
        };
        return {evaluate('*', '+'), evaluate('+', '*')};
    }
    if(std::find(operators.begin(), operators.end(), '+') == operators.end()){
        // Even when the whole product is zero, a subproduct can overflow.
        Value product = 1;
        for(Value value: numbers){
            product = value == 0 ? 1 : combine(product, value, '*');
        }
        return {0, 0};
    }

    // With zeros and both operations, keep only intervals [left, right]
    // with left <= right. Each split updates a contiguous range of endpoints.
    std::vector<std::vector<ParenthesizedExpressionExtrema>> dp(n);
    for(std::size_t left = n; left-- > 0;){
        auto& row = dp[left];
        row.assign(n - left, {limit, 0});
        row[0] = {numbers[left], numbers[left]};
        for(std::size_t split = left; split + 1 < n; ++split){
            const auto prefix = row[split - left];
            const auto& suffixes = dp[split + 1];
            const char operation = operators[split];
            for(std::size_t i = 0; i < suffixes.size(); ++i){
                auto& result = row[split + 1 - left + i];
                result.minimum = std::min(result.minimum, combine(
                    prefix.minimum, suffixes[i].minimum, operation
                ));
                result.maximum = std::max(result.maximum, combine(
                    prefix.maximum, suffixes[i].maximum, operation
                ));
            }
        }
    }
    return dp.front().back();
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_INTERVAL_PARTITION_PARENTHESIZED_EXPRESSION_EXTREMA_HPP_INCLUDED
