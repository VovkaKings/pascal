// compiller.cpp (исправленный)
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <memory>
#include <cctype>
#include <algorithm>
#include <sstream>

using namespace std;

// ============================================================
// 1. ЛЕКСИЧЕСКИЙ АНАЛИЗАТОР
// ============================================================

enum class TokenType {
    EOF_TOKEN, ID, NUM, ASSIGN, PLUS, MINUS, MUL, DIV,
    LPAREN, RPAREN, SEMICOLON, COMMA, COLON, DOT,
    LT, GT, LE, GE, EQ, NE,
    FUNCTION, BEGIN, END, IF, THEN, ELSE, READ, WRITE, INTEGER
};

struct Token {
    TokenType type;
    string value;
    int line, col;
    
    // Конструктор по умолчанию
    Token() : type(TokenType::EOF_TOKEN), value(""), line(0), col(0) {}
    
    Token(TokenType t, const string& v, int l, int c) 
        : type(t), value(v), line(l), col(c) {}
    
    Token(TokenType t, int v, int l, int c) 
        : type(t), value(to_string(v)), line(l), col(c) {}
};

class Lexer {
private:
    string text;
    int pos, line, col;
    map<string, TokenType> keywords;
    
public:
    Lexer(const string& t) : text(t), pos(0), line(1), col(1) {
        keywords["function"] = TokenType::FUNCTION;
        keywords["begin"] = TokenType::BEGIN;
        keywords["end"] = TokenType::END;
        keywords["if"] = TokenType::IF;
        keywords["then"] = TokenType::THEN;
        keywords["else"] = TokenType::ELSE;
        keywords["read"] = TokenType::READ;
        keywords["write"] = TokenType::WRITE;
        keywords["integer"] = TokenType::INTEGER;
        
        // Пропуск BOM
        if (text.length() > 0 && (unsigned char)text[0] == 0xEF && 
            (unsigned char)text[1] == 0xBB && (unsigned char)text[2] == 0xBF) {
            pos = 3;
            col = 4;
        }
    }
    
    Token nextToken() {
        while (pos < (int)text.length() && isspace(text[pos])) {
            if (text[pos] == '\n') { line++; col = 1; }
            else { col++; }
            pos++;
        }
        
        if (pos >= (int)text.length()) {
            return Token(TokenType::EOF_TOKEN, "", line, col);
        }
        
        char ch = text[pos];
        int start_col = col;
        
        if (isalpha(ch)) {
            int start = pos;
            while (pos < (int)text.length() && (isalnum(text[pos]) || text[pos] == '_')) pos++;
            string word = text.substr(start, pos - start);
            auto it = keywords.find(word);
            if (it != keywords.end()) return Token(it->second, word, line, start_col);
            return Token(TokenType::ID, word, line, start_col);
        }
        
        if (isdigit(ch)) {
            int start = pos;
            while (pos < (int)text.length() && isdigit(text[pos])) pos++;
            int val = stoi(text.substr(start, pos - start));
            return Token(TokenType::NUM, val, line, start_col);
        }
        
        if (pos + 1 < (int)text.length()) {
            string two = text.substr(pos, 2);
            if (two == ":=") { pos += 2; return Token(TokenType::ASSIGN, ":=", line, start_col); }
            if (two == "<=") { pos += 2; return Token(TokenType::LE, "<=", line, start_col); }
            if (two == ">=") { pos += 2; return Token(TokenType::GE, ">=", line, start_col); }
            if (two == "<>") { pos += 2; return Token(TokenType::NE, "<>", line, start_col); }
        }
        
        switch (ch) {
            case '+': pos++; return Token(TokenType::PLUS, "+", line, start_col);
            case '-': pos++; return Token(TokenType::MINUS, "-", line, start_col);
            case '*': pos++; return Token(TokenType::MUL, "*", line, start_col);
            case '/': pos++; return Token(TokenType::DIV, "/", line, start_col);
            case '(': pos++; return Token(TokenType::LPAREN, "(", line, start_col);
            case ')': pos++; return Token(TokenType::RPAREN, ")", line, start_col);
            case ';': pos++; return Token(TokenType::SEMICOLON, ";", line, start_col);
            case ',': pos++; return Token(TokenType::COMMA, ",", line, start_col);
            case '<': pos++; return Token(TokenType::LT, "<", line, start_col);
            case '>': pos++; return Token(TokenType::GT, ">", line, start_col);
            case '=': pos++; return Token(TokenType::EQ, "=", line, start_col);
            case '.': pos++; return Token(TokenType::DOT, ".", line, start_col);
            case ':': pos++; return Token(TokenType::COLON, ":", line, start_col);
            default:
                throw runtime_error("Недопустимый символ");
        }
    }
};

// ============================================================
// 2. УЗЛЫ AST
// ============================================================

struct ASTNode {
    virtual ~ASTNode() {}
    virtual string toString() const { return ""; }
};

struct ProgramNode : ASTNode {
    vector<shared_ptr<ASTNode>> functions;
    shared_ptr<ASTNode> main_block;
    ProgramNode(const vector<shared_ptr<ASTNode>>& f, shared_ptr<ASTNode> m) 
        : functions(f), main_block(m) {}
};

struct BlockNode : ASTNode {
    vector<shared_ptr<ASTNode>> statements;
    BlockNode(const vector<shared_ptr<ASTNode>>& s) : statements(s) {}
};

struct FunctionDeclNode : ASTNode {
    string name, param_name;
    shared_ptr<ASTNode> body;
    FunctionDeclNode(const string& n, const string& p, shared_ptr<ASTNode> b) 
        : name(n), param_name(p), body(b) {}
};

struct AssignNode : ASTNode {
    string target;
    shared_ptr<ASTNode> expr;
    AssignNode(const string& t, shared_ptr<ASTNode> e) : target(t), expr(e) {}
};

struct IfNode : ASTNode {
    shared_ptr<ASTNode> condition;
    shared_ptr<ASTNode> then_stmt, else_stmt;
    IfNode(shared_ptr<ASTNode> c, shared_ptr<ASTNode> t, shared_ptr<ASTNode> e) 
        : condition(c), then_stmt(t), else_stmt(e) {}
};

struct ReadNode : ASTNode {
    vector<string> variables;
    ReadNode(const vector<string>& v) : variables(v) {}
};

struct WriteNode : ASTNode {
    vector<shared_ptr<ASTNode>> expressions;
    WriteNode(const vector<shared_ptr<ASTNode>>& e) : expressions(e) {}
};

struct BinaryOpNode : ASTNode {
    string op;
    shared_ptr<ASTNode> left, right;
    BinaryOpNode(const string& o, shared_ptr<ASTNode> l, shared_ptr<ASTNode> r) 
        : op(o), left(l), right(r) {}
};

struct UnaryOpNode : ASTNode {
    string op;
    shared_ptr<ASTNode> operand;
    UnaryOpNode(const string& o, shared_ptr<ASTNode> opd) : op(o), operand(opd) {}
};

struct VariableNode : ASTNode {
    string name;
    VariableNode(const string& n) : name(n) {}
};

struct ConstNode : ASTNode {
    int value;
    ConstNode(int v) : value(v) {}
};

struct CallNode : ASTNode {
    string func_name;
    shared_ptr<ASTNode> arg;
    CallNode(const string& f, shared_ptr<ASTNode> a) : func_name(f), arg(a) {}
};

// ============================================================
// 3. ПАРСЕР
// ============================================================

class Parser {
private:
    Lexer lexer;
    Token current_token;
    
    void nextToken() { 
        current_token = lexer.nextToken(); 
    }
    
    void match(TokenType expected) {
        if (current_token.type == expected) {
            nextToken();
        } else {
            throw runtime_error("Синтаксическая ошибка: ожидался " + 
                              to_string((int)expected));
        }
    }
    
    string matchAndGetValue(TokenType expected) {
        if (current_token.type == expected) {
            string val = current_token.value;
            nextToken();
            return val;
        }
        throw runtime_error("Синтаксическая ошибка");
    }
    
    int matchAndGetNum() {
        if (current_token.type == TokenType::NUM) {
            int val = stoi(current_token.value);
            nextToken();
            return val;
        }
        throw runtime_error("Ожидалось число");
    }
    
public:
    Parser(const string& source) : lexer(source) {
        nextToken();  // Инициализируем current_token
    }
    
    shared_ptr<ASTNode> parse() {
        vector<shared_ptr<ASTNode>> functions;
        while (current_token.type == TokenType::FUNCTION) {
            functions.push_back(parseFunctionDecl());
        }
        auto main_block = parseBlock();
        match(TokenType::DOT);
        return make_shared<ProgramNode>(functions, main_block);
    }
    
    shared_ptr<ASTNode> parseFunctionDecl() {
        match(TokenType::FUNCTION);
        string name = matchAndGetValue(TokenType::ID);
        match(TokenType::LPAREN);
        string param = matchAndGetValue(TokenType::ID);
        match(TokenType::COLON);
        match(TokenType::INTEGER);
        match(TokenType::RPAREN);
        match(TokenType::COLON);
        match(TokenType::INTEGER);
        match(TokenType::SEMICOLON);
        auto body = parseBlock();
        match(TokenType::SEMICOLON);
        return make_shared<FunctionDeclNode>(name, param, body);
    }
    
    shared_ptr<ASTNode> parseBlock() {
        match(TokenType::BEGIN);
        auto stmts = parseStmtList();
        match(TokenType::END);
        return make_shared<BlockNode>(stmts);
    }
    
    vector<shared_ptr<ASTNode>> parseStmtList() {
        vector<shared_ptr<ASTNode>> stmts;
        stmts.push_back(parseStmt());
        while (current_token.type == TokenType::SEMICOLON) {
            match(TokenType::SEMICOLON);
            stmts.push_back(parseStmt());
        }
        return stmts;
    }
    
    shared_ptr<ASTNode> parseStmt() {
        switch (current_token.type) {
            case TokenType::ID: return parseAssign();
            case TokenType::IF: return parseIf();
            case TokenType::READ: return parseRead();
            case TokenType::WRITE: return parseWrite();
            case TokenType::BEGIN: return parseBlock();
            default: throw runtime_error("Неожиданный токен");
        }
    }
    
    shared_ptr<ASTNode> parseAssign() {
        string name = matchAndGetValue(TokenType::ID);
        match(TokenType::ASSIGN);
        auto expr = parseExpr();
        return make_shared<AssignNode>(name, expr);
    }
    
    shared_ptr<ASTNode> parseIf() {
        match(TokenType::IF);
        auto cond = parseCond();
        match(TokenType::THEN);
        auto then_stmt = parseStmt();
        match(TokenType::ELSE);
        auto else_stmt = parseStmt();
        return make_shared<IfNode>(cond, then_stmt, else_stmt);
    }
    
    shared_ptr<ASTNode> parseCond() {
        auto left = parseExpr();
        string op;
        switch (current_token.type) {
            case TokenType::LT: op = "LT"; break;
            case TokenType::GT: op = "GT"; break;
            case TokenType::LE: op = "LE"; break;
            case TokenType::GE: op = "GE"; break;
            case TokenType::EQ: op = "EQ"; break;
            case TokenType::NE: op = "NE"; break;
            default: throw runtime_error("Ожидался оператор отношения");
        }
        nextToken();
        auto right = parseExpr();
        return make_shared<BinaryOpNode>(op, left, right);
    }
    
    shared_ptr<ASTNode> parseRead() {
        match(TokenType::READ);
        match(TokenType::LPAREN);
        vector<string> vars;
        vars.push_back(matchAndGetValue(TokenType::ID));
        while (current_token.type == TokenType::COMMA) {
            match(TokenType::COMMA);
            vars.push_back(matchAndGetValue(TokenType::ID));
        }
        match(TokenType::RPAREN);
        return make_shared<ReadNode>(vars);
    }
    
    shared_ptr<ASTNode> parseWrite() {
        match(TokenType::WRITE);
        match(TokenType::LPAREN);
        vector<shared_ptr<ASTNode>> exprs;
        exprs.push_back(parseExpr());
        while (current_token.type == TokenType::COMMA) {
            match(TokenType::COMMA);
            exprs.push_back(parseExpr());
        }
        match(TokenType::RPAREN);
        return make_shared<WriteNode>(exprs);
    }
    
    shared_ptr<ASTNode> parseExpr() {
        auto node = parseTerm();
        while (current_token.type == TokenType::PLUS || current_token.type == TokenType::MINUS) {
            string op = (current_token.type == TokenType::PLUS) ? "+" : "-";
            nextToken();
            auto right = parseTerm();
            node = make_shared<BinaryOpNode>(op, node, right);
        }
        return node;
    }
    
    shared_ptr<ASTNode> parseTerm() {
        auto node = parseFactor();
        while (current_token.type == TokenType::MUL || current_token.type == TokenType::DIV) {
            string op = (current_token.type == TokenType::MUL) ? "*" : "/";
            nextToken();
            auto right = parseFactor();
            node = make_shared<BinaryOpNode>(op, node, right);
        }
        return node;
    }
    
    shared_ptr<ASTNode> parseFactor() {
        if (current_token.type == TokenType::PLUS || current_token.type == TokenType::MINUS) {
            string op = (current_token.type == TokenType::PLUS) ? "+" : "-";
            nextToken();
            auto sub = parseFactor();
            return make_shared<UnaryOpNode>(op, sub);
        }
        return parsePrimary();
    }
    
    shared_ptr<ASTNode> parsePrimary() {
        if (current_token.type == TokenType::ID) {
            string name = matchAndGetValue(TokenType::ID);
            if (current_token.type == TokenType::LPAREN) {
                match(TokenType::LPAREN);
                auto arg = parseExpr();
                match(TokenType::RPAREN);
                return make_shared<CallNode>(name, arg);
            }
            return make_shared<VariableNode>(name);
        } else if (current_token.type == TokenType::NUM) {
            int val = matchAndGetNum();
            return make_shared<ConstNode>(val);
        } else if (current_token.type == TokenType::LPAREN) {
            match(TokenType::LPAREN);
            auto expr = parseExpr();
            match(TokenType::RPAREN);
            return expr;
        }
        throw runtime_error("Ожидалось первичное выражение");
    }
};

// ============================================================
// 4. ГЕНЕРАТОР ASM КОДА (упрощенная версия)
// ============================================================

class AsmGenerator {
private:
    ostringstream output;
    set<string> variables;
    
    string exprToAsm(shared_ptr<ASTNode> node) {
        if (auto cn = dynamic_pointer_cast<ConstNode>(node)) {
            return "mov ax, " + to_string(cn->value);
        }
        if (auto vn = dynamic_pointer_cast<VariableNode>(node)) {
            variables.insert(vn->name);
            return "mov ax, var_" + vn->name;
        }
        if (auto bn = dynamic_pointer_cast<BinaryOpNode>(node)) {
            string left_code = exprToAsm(bn->left);
            string right_code = exprToAsm(bn->right);
            
            string code = left_code + "\n";
            code += "push ax\n";
            code += right_code + "\n";
            code += "pop bx\n";
            
            if (bn->op == "+") code += "add ax, bx\n";
            else if (bn->op == "-") code += "sub bx, ax\nmov ax, bx\n";
            else if (bn->op == "*") code += "imul bx\n";
            else if (bn->op == "/") {
                code += "xchg ax, bx\n";
                code += "cwd\n";
                code += "idiv bx\n";
            }
            return code;
        }
        if (auto un = dynamic_pointer_cast<UnaryOpNode>(node)) {
            string code = exprToAsm(un->operand);
            if (un->op == "-") code += "\nneg ax";
            return code;
        }
        return "";
    }
    
public:
    string generate(shared_ptr<ASTNode> ast) {
        auto pn = dynamic_pointer_cast<ProgramNode>(ast);
        
        output << ".MODEL SMALL\n";
        output << ".STACK 100h\n";
        output << ".DATA\n\n";
        
        // Макросы
        output << "READ_INT MACRO\n";
        output << "    mov ah, 01h\n";
        output << "    int 21h\n";
        output << "    sub al, '0'\n";
        output << "    cbw\n";
        output << "ENDM\n\n";
        
        output << "WRITE_INT MACRO\n";
        output << "    push ax\n";
        output << "    add al, '0'\n";
        output << "    mov dl, al\n";
        output << "    mov ah, 02h\n";
        output << "    int 21h\n";
        output << "    pop ax\n";
        output << "ENDM\n\n";
        
        // Сначала проходим по AST для сбора переменных
        collectVariables(pn->main_block);
        for (auto& f : pn->functions) {
            auto fd = dynamic_pointer_cast<FunctionDeclNode>(f);
            if (fd) collectVariables(fd->body);
        }
        
        // Объявляем переменные
        for (const string& var : variables) {
            output << "var_" << var << " DW ?\n";
        }
        
        output << "\n.CODE\n\n";
        
        // Основная программа
        output << "main:\n";
        output << "    mov ax, @data\n";
        output << "    mov ds, ax\n\n";
        
        generateBlock(pn->main_block);
        
        output << "\n    mov ax, 4C00h\n";
        output << "    int 21h\n";
        output << "END main\n";
        
        return output.str();
    }
    
    void collectVariables(shared_ptr<ASTNode> node) {
        if (auto bn = dynamic_pointer_cast<BlockNode>(node)) {
            for (auto& stmt : bn->statements) {
                collectVariables(stmt);
            }
        }
        else if (auto an = dynamic_pointer_cast<AssignNode>(node)) {
            variables.insert(an->target);
            collectVariables(an->expr);
        }
        else if (auto vn = dynamic_pointer_cast<VariableNode>(node)) {
            variables.insert(vn->name);
        }
        else if (auto bn2 = dynamic_pointer_cast<BinaryOpNode>(node)) {
            collectVariables(bn2->left);
            collectVariables(bn2->right);
        }
        else if (auto un = dynamic_pointer_cast<UnaryOpNode>(node)) {
            collectVariables(un->operand);
        }
        else if (auto rn = dynamic_pointer_cast<ReadNode>(node)) {
            for (const string& v : rn->variables) {
                variables.insert(v);
            }
        }
        else if (auto wn = dynamic_pointer_cast<WriteNode>(node)) {
            for (auto& e : wn->expressions) {
                collectVariables(e);
            }
        }
        else if (auto in = dynamic_pointer_cast<IfNode>(node)) {
            collectVariables(in->condition);
            collectVariables(in->then_stmt);
            collectVariables(in->else_stmt);
        }
    }
    
    void generateBlock(shared_ptr<ASTNode> block) {
        auto bn = dynamic_pointer_cast<BlockNode>(block);
        if (!bn) return;
        
        for (auto& stmt : bn->statements) {
            generateStmt(stmt);
        }
    }
    
    void generateStmt(shared_ptr<ASTNode> stmt) {
        if (auto an = dynamic_pointer_cast<AssignNode>(stmt)) {
            string code = exprToAsm(an->expr);
            output << code << "\n";
            output << "    mov var_" << an->target << ", ax\n";
        }
        else if (auto rn = dynamic_pointer_cast<ReadNode>(stmt)) {
            for (const string& v : rn->variables) {
                output << "    READ_INT\n";
                output << "    mov var_" << v << ", ax\n";
            }
        }
        else if (auto wn = dynamic_pointer_cast<WriteNode>(stmt)) {
            for (auto& e : wn->expressions) {
                string code = exprToAsm(e);
                output << code << "\n";
                output << "    WRITE_INT\n";
            }
        }
        else if (auto in = dynamic_pointer_cast<IfNode>(stmt)) {
            // Упрощенная обработка IF
            if (auto cond = dynamic_pointer_cast<BinaryOpNode>(in->condition)) {
                string left_code = exprToAsm(cond->left);
                output << left_code << "\n";
                output << "    push ax\n";
                string right_code = exprToAsm(cond->right);
                output << right_code << "\n";
                output << "    pop bx\n";
                output << "    cmp bx, ax\n";
                output << "    jne else_label\n";
            }
            generateBlock(in->then_stmt);
            output << "    jmp endif_label\n";
            output << "else_label:\n";
            generateBlock(in->else_stmt);
            output << "endif_label:\n";
        }
        else if (auto bn = dynamic_pointer_cast<BlockNode>(stmt)) {
            generateBlock(stmt);
        }
    }
};

// ============================================================
// 5. ГЛАВНАЯ ФУНКЦИЯ
// ============================================================

int main(int argc, char* argv[]) {
    if (argc != 3) {
        cerr << "Использование: compiler.exe <input.pas> <output.asm>" << endl;
        cerr << "Пример: compiler.exe test1.pas test1.asm" << endl;
        return 1;
    }
    
    ifstream file(argv[1]);
    if (!file.is_open()) {
        cerr << "Ошибка: не удалось открыть файл " << argv[1] << endl;
        return 1;
    }
    
    string source((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
    file.close();
    
    try {
        Parser parser(source);
        auto ast = parser.parse();
        
        AsmGenerator generator;
        string asm_code = generator.generate(ast);
        
        ofstream out(argv[2]);
        if (!out.is_open()) {
            cerr << "Ошибка: не удалось создать файл " << argv[2] << endl;
            return 1;
        }
        
        out << asm_code;
        out.close();
        
        cout << "✅ Успешно скомпилирован: " << argv[1] << " -> " << argv[2] << endl;
        
    } catch (const exception& e) {
        cerr << "❌ Ошибка: " << e.what() << endl;
        return 1;
    }
    
    return 0;
}