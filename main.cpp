#include <bits/stdc++.h>
#include "json.hpp"   // Download from https://github.com/nlohmann/json

using namespace std;
using json = nlohmann::json;

// Convert string number in given base to integer (supporting base up to 36)
long long convertToDecimal(const string &value, int base) {
    long long result = 0;
    for (char c : value) {
        int digit;
        if (isdigit(c)) digit = c - '0';
        else if (isalpha(c)) digit = tolower(c) - 'a' + 10;
        else throw runtime_error("Invalid digit in value: " + string(1, c));
        if (digit >= base) throw runtime_error("Digit out of range for base");
        result = result * base + digit;
    }
    return result;
}

// Lagrange interpolation at x=0 to get constant term
long double lagrangeInterpolation(const vector<pair<long long, long long>> &points) {
    int k = points.size();
    long double secret = 0.0;

    for (int i = 0; i < k; i++) {
        long double xi = points[i].first;
        long double yi = points[i].second;
        long double term = yi;

        for (int j = 0; j < k; j++) {
            if (i == j) continue;
            long double xj = points[j].first;
            term *= (0.0 - xj) / (xi - xj);
        }
        secret += term;
    }

    return secret;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    // Read JSON from stdin
    string input, line;
    while (getline(cin, line)) input += line;
    auto obj = json::parse(input);

    int n = obj["keys"]["n"];
    int k = obj["keys"]["k"];

    vector<pair<long long, long long>> shares;

    for (auto it = obj.begin(); it != obj.end(); ++it) {
        if (it.key() == "keys") continue;

        long long x = stoll(it.key());
        int base = stoi(it.value()["base"].get<string>());
        string value = it.value()["value"].get<string>();

        long double y = (long double)convertToDecimal(value, base);
        shares.push_back({x, y});

    }

    // Sort shares by x (to make consistent selection)
    sort(shares.begin(), shares.end());

    // Take first k shares
    vector<pair<long long, long long>> chosen(shares.begin(), shares.begin() + k);

    long double secret = lagrangeInterpolation(chosen);

    cout << "Secret = " << llround(secret) << "\n";
    return 0;
}
