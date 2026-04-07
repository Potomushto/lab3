#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <cctype>
#include <limits>
#include <iomanip>
#include <memory>
#include <cmath>
#include <stdexcept>
#include <algorithm>
#include <sstream>
using namespace std;

struct Token {
    enum Type { 
        NUMBER, 
        VARIABLE, 
        FUNC,
        OP, 
        LPAREN, 
        RPAREN } type;
    string value;
};

struct Node;
struct BinaryOpNode;
struct FunctionNode;

struct Node {
    virtual ~Node() = default;
    virtual double evaluate(const map<string, double>& vars) = 0;
    virtual string toString() = 0;
    virtual shared_ptr<Node> differentiate(const string& var) = 0;
    virtual bool isZero() const { return false; }
    virtual bool isOne() const { return false; }
};

struct NumberNode : Node {
    double value;
    NumberNode(double v) : value(v) {}
    double evaluate(const map<string, double>&) override { return value; }
    string toString() override {
        string s = to_string(value);
        size_t pos = s.find_last_not_of('0');
        if (pos != string::npos && s[pos] == '.') pos++;
        return s.substr(0, pos + 1);
    }
    shared_ptr<Node> differentiate(const string&) override {
        return make_shared<NumberNode>(0);
    }
    bool isZero() const override { return value == 0; }
    bool isOne() const override { return value == 1; }
};

struct VariableNode : Node {
    string name;
    VariableNode(const string& n) : name(n) {}
    double evaluate(const map<string, double>& vars) override {
        auto it = vars.find(name);
        if (it == vars.end()) {
            throw runtime_error("ERROR Unknown variable: " + name);
        }
        return it->second;
    }
    string toString() override { return name; }
    shared_ptr<Node> differentiate(const string& var) override {
        if (name == var) {
            return make_shared<NumberNode>(1);
        } else {
            return make_shared<NumberNode>(0);
        }
    }
};

struct UnaryOpNode : Node {
    char op;
    shared_ptr<Node> child;
    UnaryOpNode(char o, shared_ptr<Node> c) : op(o), child(c) {}
    double evaluate(const map<string, double>& vars) override {
        double val = child->evaluate(vars);
        return (op == '-') ? -val : val;
    }
    string toString() override {
        return string(1, op) + child->toString();
    }
    shared_ptr<Node> differentiate(const string& var) override {
        auto dc = child->differentiate(var);
        if (op == '-') {
            return make_shared<UnaryOpNode>('-', dc);
        }
        return dc;
    }
};

struct BinaryOpNode : Node {
    char op;
    shared_ptr<Node> left, right;
    BinaryOpNode(char o, shared_ptr<Node> l, shared_ptr<Node> r)
        : op(o), left(l), right(r) {} 
    
    double evaluate(const map<string, double>& vars) override {
        double l = left->evaluate(vars);
        double r = right->evaluate(vars);
        switch(op) {
            case '+': return l + r;
            case '-': return l - r;
            case '*': return l * r;
            case '/': return l / r;  
            case '^': return pow(l, r);
        }
        return 0;
    }
    
    string toString() override {
        string l = left->toString();
        string r = right->toString();
        auto addParens = [](const string& s, char parentOp, bool isLeft) -> string {
            if (s.empty()) return s;
            bool needsParens = false;
            
            if (parentOp == '/' && !isLeft && (s.find('*') != string::npos || s.find('/') != string::npos)) {
                needsParens = true;
            }
            else if (parentOp == '*' || parentOp == '/' || parentOp == '^') {
                if (isLeft && (s.find('+') != string::npos || (s.find('-') != string::npos && s[0] != '-')))
                    needsParens = true;
                if (!isLeft && (s.find('+') != string::npos || s.find('-') != string::npos))
                    needsParens = true;
            }
            if (parentOp == '^' && isLeft && s.find('^') != string::npos)
                needsParens = true;
            return needsParens ? "(" + s + ")" : s;
        };
        return addParens(l, op, true) + " " + op + " " + addParens(r, op, false);
    }
    
    shared_ptr<Node> differentiate(const string& var) override {
        auto dl = left->differentiate(var);
        auto dr = right->differentiate(var);
        switch(op) {
            case '+':
                if (dl->isZero()) return dr;
                if (dr->isZero()) return dl;
                return make_shared<BinaryOpNode>('+', dl, dr);
            case '-':
                if (dl->isZero()) return make_shared<UnaryOpNode>('-', dr);
                if (dr->isZero()) return dl;
                return make_shared<BinaryOpNode>('-', dl, dr);
            case '*': {
                shared_ptr<Node> term1;
                if (dl->isZero()) term1 = make_shared<NumberNode>(0);
                else if (dl->isOne()) term1 = right;
                else if (right->isZero()) term1 = make_shared<NumberNode>(0);
                else if (right->isOne()) term1 = dl;
                else term1 = make_shared<BinaryOpNode>('*', dl, right);

                shared_ptr<Node> term2;
                if (left->isZero()) term2 = make_shared<NumberNode>(0);
                else if (left->isOne()) term2 = dr;
                else if (dr->isZero()) term2 = make_shared<NumberNode>(0);
                else if (dr->isOne()) term2 = left;
                else term2 = make_shared<BinaryOpNode>('*', left, dr);

                if (term1->isZero()) return term2;
                if (term2->isZero()) return term1;
                return make_shared<BinaryOpNode>('+', term1, term2);
            }
            case '/': {
                shared_ptr<Node> num_part1;
                if (dl->isZero()) num_part1 = make_shared<NumberNode>(0);
                else if (dl->isOne()) num_part1 = right;
                else num_part1 = make_shared<BinaryOpNode>('*', dl, right);

                shared_ptr<Node> num_part2;
                if (left->isZero()) num_part2 = make_shared<NumberNode>(0);
                else if (left->isOne()) num_part2 = dr;
                else num_part2 = make_shared<BinaryOpNode>('*', left, dr);

                shared_ptr<Node> numerator;
                if (num_part1->isZero()) numerator = make_shared<UnaryOpNode>('-', num_part2);
                else if (num_part2->isZero()) numerator = num_part1;
                else numerator = make_shared<BinaryOpNode>('-', num_part1, num_part2);

                return make_shared<BinaryOpNode>('/', numerator, make_shared<BinaryOpNode>('^', right, make_shared<NumberNode>(2)));
            }
            case '^': {
                if (auto numNode = dynamic_pointer_cast<NumberNode>(right)) {
                    double n = numNode->value;
                    shared_ptr<Node> pow_part;
                    if (n - 1 == 1) pow_part = left;
                    else if (n - 1 == 0) pow_part = make_shared<NumberNode>(1);
                    else pow_part = make_shared<BinaryOpNode>('^', left, make_shared<NumberNode>(n - 1));
                    
                    shared_ptr<Node> term;
                    if (n == 1) term = pow_part;
                    else term = make_shared<BinaryOpNode>('*', make_shared<NumberNode>(n), pow_part);
                    
                    if (term->isOne()) return dl;
                    if (dl->isOne()) return term;
                    return make_shared<BinaryOpNode>('*', term, dl);
                }
                return make_shared<BinaryOpNode>('*',
                    make_shared<BinaryOpNode>('^', left, right),
                    make_shared<BinaryOpNode>('+',
                        make_shared<BinaryOpNode>('*', dr, make_shared<FunctionNode>("log", left)),
                        make_shared<BinaryOpNode>('*', right, make_shared<BinaryOpNode>('/', dl, left))
                    )
                );
            }
        }
        return make_shared<NumberNode>(0);
    }
};

struct FunctionNode : Node {
    string name;
    shared_ptr<Node> arg;
    FunctionNode(const string& n, shared_ptr<Node> a) : name(n), arg(a) {}
    double evaluate(const map<string, double>& vars) override;
    string toString() override { return name + "(" + arg->toString() + ")"; }
    shared_ptr<Node> differentiate(const string& var) override;
};

shared_ptr<Node> FunctionNode::differentiate(const string& var) {
    auto darg = arg->differentiate(var);
    if (name == "sin") {
        return make_shared<BinaryOpNode>('*', make_shared<FunctionNode>("cos", arg), darg);
    }
    if (name == "cos") {
        return make_shared<UnaryOpNode>('-', make_shared<BinaryOpNode>('*', make_shared<FunctionNode>("sin", arg), darg));
    }
    if (name == "tan") {
        return make_shared<BinaryOpNode>('*', make_shared<BinaryOpNode>('/', make_shared<NumberNode>(1), make_shared<BinaryOpNode>('^', make_shared<FunctionNode>("cos", arg), make_shared<NumberNode>(2))), darg);
    }
    if (name == "asin") {
        return make_shared<BinaryOpNode>('/', darg, make_shared<FunctionNode>("sqrt", make_shared<BinaryOpNode>('-', make_shared<NumberNode>(1), make_shared<BinaryOpNode>('^', arg, make_shared<NumberNode>(2)))));
    }
    if (name == "acos") {
        return make_shared<UnaryOpNode>('-', make_shared<BinaryOpNode>('/', darg, make_shared<FunctionNode>("sqrt", make_shared<BinaryOpNode>('-', make_shared<NumberNode>(1), make_shared<BinaryOpNode>('^', arg, make_shared<NumberNode>(2))))));
    }
    if (name == "atan") {
        return make_shared<BinaryOpNode>('/', darg, make_shared<BinaryOpNode>('+', make_shared<NumberNode>(1), make_shared<BinaryOpNode>('^', arg, make_shared<NumberNode>(2))));
    }
    if (name == "exp") {
        return make_shared<BinaryOpNode>('*', make_shared<FunctionNode>("exp", arg), darg);
    }
    if (name == "log") {
        return make_shared<BinaryOpNode>('/', darg, arg);
    }
    if (name == "sqrt") {
        return make_shared<BinaryOpNode>('/', darg, make_shared<BinaryOpNode>('*', make_shared<NumberNode>(2), make_shared<FunctionNode>("sqrt", arg)));
    }
    throw runtime_error("ERROR Unknown function: " + name);
}

double FunctionNode::evaluate(const map<string, double>& vars) {
    double val = arg->evaluate(vars);
    if (name == "sin") return sin(val);
    if (name == "cos") return cos(val);
    if (name == "tan") return tan(val);
    if (name == "asin") {
        if (val < -1 || val > 1) throw runtime_error("ERROR Domain error: asin(" + to_string(val) + ")");
        return asin(val);
    }
    if (name == "acos") {
        if (val < -1 || val > 1) throw runtime_error("ERROR Domain error: acos(" + to_string(val) + ")");
        return acos(val);
    }
    if (name == "atan") return atan(val);
    if (name == "exp") return exp(val);
    if (name == "log") {
        if (val < 0) throw runtime_error("ERROR Domain error: log(" + to_string(val) + ")");
        return log(val);
    }
    if (name == "sqrt") {
        if (val < 0) throw runtime_error("ERROR Domain error: sqrt(" + to_string(val) + ")");
        return sqrt(val);
    }
    throw runtime_error("ERROR Unknown function: " + name);
}

vector<Token> tokenize(const string& expr) {
    vector<Token> tokens;
    int i = 0;
    int len = expr.length();
    static const vector<string> funcs = {"sin", "cos", "tan", "asin", "acos", "atan", "exp", "log", "sqrt"};
    
    while (i < len) {
        if (isspace(expr[i])) { i++; continue; }
        
        if (isdigit(expr[i])) {
            string num;
            while (i < len && isdigit(expr[i])) {
                num += expr[i]; i++;
            }
            
            if (i < len && expr[i] == '.') {
                if (i + 1 < len && isdigit(expr[i + 1])) {
                    num += expr[i]; i++;
                    while (i < len && isdigit(expr[i])) {
                        num += expr[i]; i++;
                    }
                } else {
                    throw runtime_error("ERROR");
                }
            }
            
            if (i < len && (expr[i] == 'e' || expr[i] == 'E')) {
                num += expr[i]; i++;
                if (i < len && (expr[i] == '+' || expr[i] == '-')) {
                    num += expr[i]; i++;
                }
                if (i < len && isdigit(expr[i])) {
                    while (i < len && isdigit(expr[i])) {
                        num += expr[i]; i++;
                    }
                } else {
                    throw runtime_error("ERROR");
                }
            }
            
            if (num.length() > 1 && num[0] == '0') {
                char next = num[1];
                if (next != '.' && next != 'e' && next != 'E') {
                    throw runtime_error("ERROR");
                }
            }
            
            if (i < len && isalpha(expr[i])) {
                throw runtime_error("ERROR");
            }
            
            tokens.push_back({Token::NUMBER, num});
        }
        else if (isalpha(expr[i]) || expr[i] == '_') {
            string name;
            while (i < len && (isalnum(expr[i]) || expr[i] == '_')) {
                name += tolower(expr[i]); i++;
            }
            bool is_func = false;
            for (const auto& f : funcs) if (name == f) { is_func = true; break; }
            tokens.push_back({is_func ? Token::FUNC : Token::VARIABLE, name});
        }
        else if (expr[i] == '(') { tokens.push_back({Token::LPAREN, "("}); i++; }
        else if (expr[i] == ')') { tokens.push_back({Token::RPAREN, ")"}); i++; }
        else if (string("+-*/^").find(expr[i]) != string::npos) {
            tokens.push_back({Token::OP, string(1, expr[i])}); i++;
        }
        else {
            throw runtime_error(string("ERROR Unexpected character: ") + expr[i]);
        }
    }
    return tokens;
}

string formatNumber(double result) {
    if (abs(result) < 1e-12) {
        if (signbit(result)) {
            return "-0";
        }
        return "0";
    }
    stringstream ss;
    ss << result;
    return ss.str();
}

class Parser {
    vector<Token>& tokens;
    size_t pos;
public:
    Parser(vector<Token>& t) : tokens(t), pos(0) {}
    shared_ptr<Node> parse() {
        if (tokens.empty()) throw runtime_error("ERROR Empty expression");
        auto result = parseExpression();
        if (pos < tokens.size()) {
            throw runtime_error("ERROR Syntax error: unexpected token " + tokens[pos].value);
        }
        return result;
    }
private:
    shared_ptr<Node> parseExpression() { return parseAdditive(); }
    shared_ptr<Node> parseAdditive() {
        auto left = parseMultiplicative();
        while (pos < tokens.size() && tokens[pos].type == Token::OP &&
            (tokens[pos].value == "+" || tokens[pos].value == "-")) {
            char op = tokens[pos].value[0]; pos++;
            auto right = parseMultiplicative();
            left = make_shared<BinaryOpNode>(op, left, right);
        }
        return left;
    }
    shared_ptr<Node> parseMultiplicative() {
        auto left = parsePower();
        while (pos < tokens.size() && tokens[pos].type == Token::OP &&
            (tokens[pos].value == "*" || tokens[pos].value == "/")) {
            char op = tokens[pos].value[0]; pos++;
            auto right = parsePower();
            left = make_shared<BinaryOpNode>(op, left, right);
        }
        return left;
    }
    shared_ptr<Node> parsePower() {
        auto base = parseUnary();
        if (pos < tokens.size() && tokens[pos].type == Token::OP && tokens[pos].value == "^") {
            pos++;
            auto exponent = parsePower();
            return make_shared<BinaryOpNode>('^', base, exponent);
        }
        return base;
    }
    shared_ptr<Node> parseUnary() {
        if (pos < tokens.size() && tokens[pos].type == Token::OP &&
            (tokens[pos].value == "+" || tokens[pos].value == "-")) {
            char op = tokens[pos].value[0]; 
            pos++;
            auto operand = parsePower();
            return make_shared<UnaryOpNode>(op, operand);
        }
        return parsePrimary();
    }
    shared_ptr<Node> parsePrimary() {
        if (pos >= tokens.size()) throw runtime_error("ERROR Syntax error: unexpected end");
        Token& token = tokens[pos];
        if (token.type == Token::NUMBER) {
            pos++;
            return make_shared<NumberNode>(stod(token.value));
        }
        if (token.type == Token::VARIABLE) {
            pos++;
            return make_shared<VariableNode>(token.value);
        }
        if (token.type == Token::FUNC) {
            string funcName = token.value; pos++;
            if (pos >= tokens.size() || tokens[pos].type != Token::LPAREN) {
                throw runtime_error("ERROR Syntax error: expected '(' after function " + funcName);
            }
            pos++;
            auto arg = parseExpression();
            if (pos >= tokens.size() || tokens[pos].type != Token::RPAREN) {
                throw runtime_error("ERROR Syntax error: expected ')'");
            }
            pos++;
            return make_shared<FunctionNode>(funcName, arg);
        }
        if (token.type == Token::LPAREN) {
            pos++;
            auto expr = parseExpression();
            if (pos >= tokens.size() || tokens[pos].type != Token::RPAREN) {
                throw runtime_error("ERROR Syntax error: expected ')'");
            }
            pos++;
            return expr;
        }
        throw runtime_error("ERROR Syntax error: unexpected token " + token.value);
    }
};

int runCalculator() { 
    try {
        string firstLine;
        if (!getline(cin, firstLine)) return 0;
        
        bool isLexerMode = false;
        // Проверяем, является ли первая строка командой
        if (firstLine == "evaluate" || firstLine == "derivative" || firstLine == "evaluate_derivative") {
            // Это обычный режим с командой
            isLexerMode = false;
        } else {
            // Проверяем, может ли это быть числом n для обычного режима
            bool looksLikeNumber = true;
            for (char c : firstLine) {
                if (!isdigit(c) && c != '-' && c != '+') {
                    looksLikeNumber = false;
                    break;
                }
            }
            
            if (looksLikeNumber && !firstLine.empty()) {
                // Похоже на число, нужно проверить следующую строку
                string secondLine;
                if (!getline(cin, secondLine)) {
                    isLexerMode = true;
                } else {
                    // Если вторая строка похожа на имя переменной (только буквы и _), то это обычный режим
                    bool looksLikeVarName = true;
                    for (char c : secondLine) {
                        if (!isalpha(c) && c != '_') {
                            looksLikeVarName = false;
                            break;
                        }
                    }
                    if (looksLikeVarName && !secondLine.empty()) {

                        isLexerMode = false;
                        
                    } else {
                        isLexerMode = true;
                    }
                }
            } else {
                isLexerMode = true;
            }
        }
        
        if (isLexerMode) {

            string expression = firstLine;
            string line;
            while (getline(cin, line)) {
                expression += "\n" + line;
            }
            vector<Token> tokens = tokenize(expression);
            for (size_t i = 0; i < tokens.size(); i++) {
                cout << tokens[i].value;
                if (i != tokens.size() - 1) cout << endl;
            }
            return 0;
        }
        
        string command = firstLine;
        int n;
        
        string nextToken;
        if (!(cin >> n)) {
            string n_line;
            if (!getline(cin, n_line)) return 0;
            stringstream ss(n_line);
            if (!(ss >> n)) return 0;
        }
        
        map<string, double> vars;
        vector<string> var_names(n);
        for (int i = 0; i < n; i++) {
            if (!(cin >> var_names[i])) return 0;
        }
        
        for (int i = 0; i < n; i++) {
            double val;
            cin >> val;
            vars[var_names[i]] = val;
        }
        
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        string expression;
        getline(cin, expression);
        
        vector<Token> tokens = tokenize(expression);
        Parser parser(tokens);
        auto ast = parser.parse();
        
        double result = 0;
        
        if (command == "evaluate") {
            result = ast->evaluate(vars);
            cout << formatNumber(result) << endl;
        }
        else if (command == "evaluate_derivative") {
            if (n > 0) {
                string diff_var = var_names[0];
                auto deriv = ast->differentiate(diff_var);
                result = deriv->evaluate(vars);
                cout << formatNumber(result) << endl;
            }
        }
        else if (command == "derivative") {
            if (n > 0) {
                string diff_var = var_names[0];
                auto deriv = ast->differentiate(diff_var);
                cout << deriv->toString() << endl;
            } else {
                cout << "ERROR No variables to differentiate" << endl;
            }
        }
        else {
            cout << "ERROR Unknown command: " << command << endl;
        }
        
    } catch (const exception& e) {
        cout << e.what() << endl;
    }
    return 0;
}

int main(int argc, char* argv[]) {
    return runCalculator();
}