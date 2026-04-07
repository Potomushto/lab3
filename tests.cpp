#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <functional>
#include <cmath>
#include <algorithm>

static int tests_passed = 0;
static int tests_failed = 0;
static std::vector<std::pair<std::string, std::function<void()>>>& get_tests() {
    static std::vector<std::pair<std::string, std::function<void()>>> tests;
    return tests;
}

#define TEST(name) \
    void test_##name(); \
    struct TestRegistrar_##name { \
        TestRegistrar_##name() { get_tests().push_back({#name, test_##name}); } \
    }; \
    static TestRegistrar_##name test_registrar_##name; \
    void test_##name()

#define EXPECT_EQ(expected, actual) \
    do { \
        std::string a_str = actual; \
        std::string e_str = expected; \
        a_str.erase(std::remove(a_str.begin(), a_str.end(), '\r'), a_str.end()); \
        e_str.erase(std::remove(e_str.begin(), e_str.end(), '\r'), e_str.end()); \
        while (!a_str.empty() && (a_str.back() == ' ' || a_str.back() == '\n')) a_str.pop_back(); \
        while (!e_str.empty() && (e_str.back() == ' ' || e_str.back() == '\n')) e_str.pop_back(); \
        if (a_str != e_str) { \
            std::cout << "  FAILED: " << __FILE__ << ":" << __LINE__ << "\n"; \
            std::cout << "    Expected: '" << e_str << "'\n"; \
            std::cout << "    Actual:   '" << a_str << "'\n"; \
            tests_failed++; \
            return; \
        } \
    } while(0)

#define EXPECT_TRUE(condition) \
    do { \
        if (!(condition)) { \
            std::cout << "  FAILED: " << __FILE__ << ":" << __LINE__ << "\n"; \
            std::cout << "    Condition is false\n"; \
            tests_failed++; \
            return; \
        } \
    } while(0)

#define EXPECT_CONTAINS(substring, str) \
    do { \
        if ((str).find(substring) == std::string::npos) { \
            std::cout << "  FAILED: " << __FILE__ << ":" << __LINE__ << "\n"; \
            std::cout << "    Expected to contain: " << substring << "\n"; \
            std::cout << "    Actual: " << str << "\n"; \
            tests_failed++; \
            return; \
        } \
    } while(0)

#define EXPECT_STARTS_WITH(prefix, str) \
    do { \
        if ((str).find(prefix) != 0) { \
            std::cout << "  FAILED: " << __FILE__ << ":" << __LINE__ << "\n"; \
            std::cout << "    Expected to start with: " << prefix << "\n"; \
            std::cout << "    Actual: " << str << "\n"; \
            tests_failed++; \
            return; \
        } \
    } while(0)



#define main _main
#include "main.cpp"
#undef main


std::string run_with_input(const std::string& input) {
    std::streambuf* old_cin = std::cin.rdbuf();
    std::streambuf* old_cout = std::cout.rdbuf();
    
    std::istringstream input_stream(input);
    std::cin.rdbuf(input_stream.rdbuf());
    
    std::ostringstream output_stream;
    std::cout.rdbuf(output_stream.rdbuf());
    
    runCalculator();
    
    std::cin.rdbuf(old_cin);
    std::cout.rdbuf(old_cout);
    
    return output_stream.str();
}

//  лексер

TEST(lexer_simple_addition) {
    std::string output = run_with_input("a + b\n");
    EXPECT_EQ("a\n+\nb", output);
}

TEST(lexer_unary_plus) {
    std::string output = run_with_input("+x\n");
    EXPECT_EQ("+\nx", output);
}

TEST(lexer_double_slash) {
    std::string output = run_with_input("a//b\n");
    EXPECT_EQ("a\n/\n/\nb", output);
}

TEST(lexer_number_with_dot) {
    std::string output = run_with_input("1.0\n");
    EXPECT_EQ("1.0", output);
}

TEST(lexer_two_numbers) {
    std::string output = run_with_input("2 2\n");
    EXPECT_EQ("2\n2", output);
}

TEST(lexer_parentheses) {
    std::string output = run_with_input(")(\n");
    EXPECT_EQ(")\n(", output);
}

TEST(lexer_error_unknown_symbol) {
    std::string output = run_with_input("a @ b\n");
    EXPECT_TRUE(output.find("ERROR") == 0);
}

TEST(lexer_identifier_e10) {
    std::string output = run_with_input("e10\n");
    EXPECT_EQ("e10", output);
}

TEST(lexer_function_sin_case_insensitive) {
    std::string output = run_with_input("Sin(x)\n");
    EXPECT_EQ("sin\n(\nx\n)", output);
}

TEST(lexer_function_with_spaces) {
    std::string output = run_with_input("sin ( x )\n");
    EXPECT_EQ("sin\n(\nx\n)", output);
}

TEST(lexer_leading_zero_error) {
    std::string output = run_with_input("01\n");
    EXPECT_EQ("ERROR", output);
}

//evaluate 

TEST(evaluate_simple_addition) {
    std::string output = run_with_input("evaluate\n1\nx\n0\n1+1\n");
    EXPECT_EQ("2", output);
}

TEST(evaluate_addition_with_spaces) {
    std::string output = run_with_input("evaluate\n1\nx\n0\n1 + 1\n");
    EXPECT_EQ("2", output);
}

TEST(evaluate_zero_result) {
    std::string output = run_with_input("evaluate\n1\nx\n0\n0\n");
    EXPECT_EQ("0", output);
}

TEST(evaluate_division_by_zero) {
    std::string output = run_with_input("evaluate\n1\nx\n0\n5/0\n");
    EXPECT_EQ("inf", output);
}

TEST(evaluate_operator_precedence) {
    std::string output = run_with_input("evaluate\n1\nx\n0\n2 + 4 * 5\n");
    EXPECT_EQ("22", output);
}

TEST(evaluate_power_precedence) {
    std::string output = run_with_input("evaluate\n1\nx\n0\n2^2 + 5\n");
    EXPECT_EQ("9", output);
}

TEST(evaluate_right_associative_power) {
    std::string output = run_with_input("evaluate\n1\nx\n0\n2^3^2\n");
    EXPECT_EQ("512", output);
}

TEST(evaluate_unary_minus) {
    std::string output = run_with_input("evaluate\n1\nx\n0\n-3 + 3\n");
    EXPECT_EQ("0", output);
}

TEST(evaluate_power_with_negative_exponent) {
    std::string output = run_with_input("evaluate\n1\nx\n0\n2^-2\n");
    EXPECT_EQ("0.25", output);
}

TEST(evaluate_double_unary_minus) {
    std::string output = run_with_input("evaluate\n1\nx\n0\n--2\n");
    EXPECT_EQ("2", output);
}

TEST(evaluate_parentheses_priority) {
    std::string output = run_with_input("evaluate\n1\nx\n0\n(2 + 5)*2^4\n");
    EXPECT_EQ("112", output);
}

TEST(evaluate_decimal_numbers) {
    std::string output = run_with_input("evaluate\n1\nx\n0\n0.5 + 0.25\n");
    EXPECT_EQ("0.75", output);
}

TEST(evaluate_with_variable) {
    std::string output = run_with_input("evaluate\n2\nx y\n2\n3\nx * y + 5\n");
    EXPECT_EQ("11", output);
}

// derivative 

TEST(derivative_linear) {
    std::string output = run_with_input("derivative\n1\nx\n0\n2*x + 3\n");
    EXPECT_TRUE(output.find("2") != std::string::npos);
}

TEST(derivative_quadratic) {
    std::string output = run_with_input("derivative\n1\nx\n0\nx^2\n");
    bool has_two = output.find("2") != std::string::npos;
    bool has_x = output.find("x") != std::string::npos;
    EXPECT_TRUE(has_two && has_x);
}

TEST(derivative_sin) {
    std::string output = run_with_input("derivative\n1\nx\n0\nsin(x)\n");
    EXPECT_TRUE(output.find("cos") != std::string::npos);
}


TEST(evaluate_derivative_linear) {
    std::string output = run_with_input("evaluate_derivative\n1\nx\n2\n2*x + 3\n");
    EXPECT_EQ("2", output);
}

TEST(evaluate_derivative_quadratic) {
    std::string output = run_with_input("evaluate_derivative\n1\nx\n3\nx^2\n");
    EXPECT_EQ("6", output);
}

// ошибки

TEST(error_leading_zero) {
    std::string output = run_with_input("evaluate\n1\nx\n0\n002 + 3\n");
    EXPECT_EQ("ERROR", output);
}

TEST(error_unknown_variable) {
    std::string output = run_with_input("evaluate\n1\nx\n5\nx + z\n");
    EXPECT_TRUE(output.find("ERROR Unknown variable: z") != std::string::npos);
}

TEST(error_unknown_function) {
    std::string output = run_with_input("evaluate\n1\nx\n0\nfoo(5)\n");
    EXPECT_TRUE(output.find("ERROR") != std::string::npos);
}

TEST(error_sqrt_negative) {
    std::string output = run_with_input("evaluate\n1\nx\n0\nsqrt(-4)\n");
    EXPECT_TRUE(output.find("ERROR Domain error: sqrt") != std::string::npos);
}


TEST(one_line_evaluate) {
    std::string output = run_with_input("evaluate\n1\nx\n0\n2+2\n");
    EXPECT_EQ("4", output);
}

TEST(one_line_evaluate_derivative) {
    std::string output = run_with_input("evaluate_derivative\n1\nx\n2\nx^2\n");
    EXPECT_EQ("4", output);
}


int main() {
    auto& tests = get_tests();
    
    std::cout << "========================================\n";
    std::cout << "Running " << tests.size() << " tests\n";
    std::cout << "========================================\n\n";
    
    for (auto& test : tests) {
        std::cout << "Test: " << test.first << "... ";
        std::cout.flush();
        
        tests_failed = 0;
        test.second();
        
        if (tests_failed == 0) {
            std::cout << "OK\n";
            tests_passed++;
        } else {
            std::cout << "FAILED\n";
        }
    }
    
    std::cout << "\n========================================\n";
    std::cout << "Results: " << tests_passed << " passed, " 
              << (tests.size() - tests_passed) << " failed\n";
    std::cout << "========================================\n";
    
    return 0;
}