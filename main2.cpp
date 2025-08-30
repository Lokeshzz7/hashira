#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <map>
#include <cmath>
#include <stdexcept>
#include "json.hpp" // Download from https://github.com/nlohmann/json

// A simple BigInt class for handling large numbers
class BigInt {
public:
    std::vector<int> digits;
    bool isNegative = false;

    // Default constructor
    BigInt() {}

    // Constructor from string
    BigInt(std::string s) {
        if (s.empty()) {
            digits.push_back(0);
            return;
        }
        if (s[0] == '-') {
            isNegative = true;
            s.erase(0, 1);
        }
        for (int i = s.length() - 1; i >= 0; --i) {
            digits.push_back(s[i] - '0');
        }
        removeLeadingZeros();
    }

    // Constructor from long long
    BigInt(long long val) {
        if (val == 0) {
            digits.push_back(0);
            return;
        }
        if (val < 0) {
            isNegative = true;
            val = -val;
        }
        while (val > 0) {
            digits.push_back(val % 10);
            val /= 10;
        }
    }

    // Convert to string for printing
    std::string toString() const {
        if (digits.empty() || (digits.size() == 1 && digits[0] == 0)) {
            return "0";
        }
        std::string s = "";
        if (isNegative) {
            s += "-";
        }
        for (int i = digits.size() - 1; i >= 0; --i) {
            s += std::to_string(digits[i]);
        }
        return s;
    }

    // Comparison operators for use in map
    bool operator==(const BigInt& other) const {
        return (isNegative == other.isNegative) && (digits == other.digits);
    }
    bool operator<(const BigInt& other) const {
        if (isNegative != other.isNegative) {
            return isNegative;
        }
        if (isNegative) { // For negative numbers, smaller magnitude means larger number
            if (digits.size() != other.digits.size()) return digits.size() > other.digits.size();
            for (int i = digits.size() - 1; i >= 0; --i) {
                if (digits[i] != other.digits[i]) return digits[i] > other.digits[i];
            }
            return false;
        } else { // For positive numbers
            if (digits.size() != other.digits.size()) return digits.size() < other.digits.size();
            for (int i = digits.size() - 1; i >= 0; --i) {
                if (digits[i] != other.digits[i]) return digits[i] < other.digits[i];
            }
            return false;
        }
    }

    // Addition operator
    BigInt operator+(const BigInt& other) const {
        if (isNegative != other.isNegative) {
            BigInt temp_other = other;
            temp_other.isNegative = !temp_other.isNegative;
            return *this - temp_other;
        }

        BigInt result;
        int carry = 0;
        for (size_t i = 0; i < std::max(digits.size(), other.digits.size()) || carry; ++i) {
            int sum = carry;
            if (i < digits.size()) sum += digits[i];
            if (i < other.digits.size()) sum += other.digits[i];
            result.digits.push_back(sum % 10);
            carry = sum / 10;
        }
        result.isNegative = isNegative;
        return result;
    }

    // Subtraction operator
    BigInt operator-(const BigInt& other) const {
        if (isNegative != other.isNegative) {
            BigInt temp_other = other;
            temp_other.isNegative = !temp_other.isNegative;
            return *this + temp_other;
        }

        if (isNegative) {
            BigInt temp_this = *this;
            temp_this.isNegative = false;
            BigInt temp_other = other;
            temp_other.isNegative = false;
            return temp_other - temp_this;
        }

        if (*this < other) {
            BigInt result = other - *this;
            result.isNegative = true;
            return result;
        }

        BigInt result;
        int borrow = 0;
        for (size_t i = 0; i < digits.size(); ++i) {
            int diff = digits[i] - borrow;
            if (i < other.digits.size()) diff -= other.digits[i];
            if (diff < 0) {
                diff += 10;
                borrow = 1;
            } else {
                borrow = 0;
            }
            result.digits.push_back(diff);
        }
        result.removeLeadingZeros();
        return result;
    }

    // Multiplication operator
    BigInt operator*(const BigInt& other) const {
        BigInt result;
        result.digits.assign(digits.size() + other.digits.size(), 0);
        result.isNegative = isNegative != other.isNegative;

        for (size_t i = 0; i < digits.size(); ++i) {
            for (size_t j = 0; j < other.digits.size(); ++j) {
                result.digits[i + j] += digits[i] * other.digits[j];
            }
        }

        int carry = 0;
        for (size_t i = 0; i < result.digits.size(); ++i) {
            int sum = result.digits[i] + carry;
            result.digits[i] = sum % 10;
            carry = sum / 10;
        }
        result.removeLeadingZeros();
        return result;
    }

    // Division by a long long
    BigInt divideBy(long long val) const {
        BigInt result;
        if (val == 0) {
            throw std::runtime_error("Division by zero");
        }
        if (val < 0) {
            result.isNegative = !isNegative;
            val = -val;
        } else {
            result.isNegative = isNegative;
        }

        long long temp = 0;
        for (int i = digits.size() - 1; i >= 0; --i) {
            temp = temp * 10 + digits[i];
            result.digits.insert(result.digits.begin(), temp / val);
            temp %= val;
        }
        result.removeLeadingZeros();
        if (result.digits.empty()) {
            result.digits.push_back(0);
        }
        return result;
    }

    // Private helper to remove leading zeros
    void removeLeadingZeros() {
        while (digits.size() > 1 && digits.back() == 0) {
            digits.pop_back();
        }
        if (digits.size() == 1 && digits[0] == 0) {
            isNegative = false;
        }
    }
};

// Converts a character to its integer value for a given base
int charToInt(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    return 0;
}

// Converts a number from a string in a given base to a BigInt
BigInt baseToBigInt(const std::string& s, int base) {
    BigInt result(0);
    BigInt base_val(base);
    
    for (char c : s) {
        int digit = charToInt(c);
        BigInt digit_val(digit);
        result = result * base_val + digit_val;
    }
    return result;
}

struct Point {
    int x;
    BigInt y;
    int id;
};

// Function to calculate P(0) using Lagrange Interpolation
BigInt calculateP0(const std::vector<Point>& points) {
    BigInt sum_term(0);
    int k = points.size();

    for (int j = 0; j < k; ++j) {
        BigInt yj = points[j].y;
        BigInt prod_numerator(1);
        long long prod_denominator = 1;

        for (int i = 0; i < k; ++i) {
            if (i == j) continue;
            prod_numerator = prod_numerator * BigInt(-points[i].x);
            prod_denominator *= (points[j].x - points[i].x);
        }
        
        BigInt term = yj * prod_numerator;
        term = term.divideBy(prod_denominator);
        sum_term = sum_term + term;
    }
    return sum_term;
}

int main() {
    try {
        std::ios::sync_with_stdio(false);
        std::cin.tie(nullptr);

        // Read JSON from stdin
        std::string input, line;
        while (std::getline(std::cin, line)) {
            input += line;
        }
        
        nlohmann::json j = nlohmann::json::parse(input);

        int n = j["keys"]["n"];
        int k = j["keys"]["k"];

        std::vector<Point> all_points;
        for (auto it = j.begin(); it != j.end(); ++it) {
            if (it.key() == "keys") continue;
            all_points.push_back({
                std::stoi(it.key()),
                baseToBigInt(it.value()["value"].get<std::string>(), std::stoi(it.value()["base"].get<std::string>())),
                std::stoi(it.key())
            });
        }
        
        // Sort points by x (for consistent subset selection)
        std::sort(all_points.begin(), all_points.end(), [](const Point& a, const Point& b) {
            return a.x < b.x;
        });

        std::map<BigInt, int> result_counts;

        // Iterate through all combinations of k points
        std::vector<bool> v(n);
        std::fill(v.begin(), v.begin() + k, true);

        do {
            std::vector<Point> current_points;
            for (int i = 0; i < n; ++i) {
                if (v[i]) {
                    current_points.push_back(all_points[i]);
                }
            }
            BigInt p0 = calculateP0(current_points);
            result_counts[p0]++;
        } while (std::prev_permutation(v.begin(), v.end()));

        // Find the most frequent P(0)
        BigInt correct_p0;
        int max_count = 0;
        for (auto const& [result, count] : result_counts) {
            if (count > max_count) {
                max_count = count;
                correct_p0 = result;
            }
        }
        
        // Find the "wrong" data point by checking which point is never part of a combination
        // that produces the correct P(0)
        std::vector<bool> is_in_correct_combo(n, false);
        std::fill(v.begin(), v.begin() + k, true);
        do {
            std::vector<Point> current_points;
            for (int i = 0; i < n; ++i) {
                if (v[i]) {
                    current_points.push_back(all_points[i]);
                }
            }
            if (calculateP0(current_points) == correct_p0) {
                for (int i = 0; i < n; ++i) {
                    if (v[i]) {
                        is_in_correct_combo[i] = true;
                    }
                }
            }
        } while (std::prev_permutation(v.begin(), v.end()));

        int wrong_data_id = -1;
        for (int i = 0; i < n; ++i) {
            if (!is_in_correct_combo[i]) {
                wrong_data_id = all_points[i].id;
                break;
            }
        }
        
        std::cout << "The constant term (P(0)) is: " << correct_p0.toString() << std::endl;
        if (wrong_data_id != -1) {
            std::cout << "The wrong data is from root with ID: " << wrong_data_id << std::endl;
        } else {
            std::cout << "All data points are consistent." << std::endl;
        }

    } catch (const nlohmann::json::exception& e) {
        std::cerr << "JSON parsing error: " << e.what() << std::endl;
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
