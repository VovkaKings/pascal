// compiler.cpp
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
#include <iomanip>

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

string tokenTypeToName(TokenType tt) {
    switch(tt) {
        case TokenType::EOF_TOKEN: return "EOF";
        case TokenType::ID: return "ID";
        case TokenType::NUM: return "NUM";
        case TokenType::ASSIGN: return "ASSIGN";
        case TokenType::PLUS: return "PLUS";
        case TokenType::MINUS: return "MINUS";
        case TokenType::MUL: return "MUL";
        case TokenType::DIV: return "DIV";
        case TokenType::LPAREN: return "LPAREN";
        case TokenType::RPAREN: return "RPAREN";
        case TokenType::SEMICOLON: return "SEMICOLON";
        case TokenType::COMMA: return "COMMA";
        case TokenType::COLON: return "COLON";
        case TokenType::DOT: return "DOT";
        case TokenType::LT: return "LT";
        case TokenType::GT: return "GT";
        case TokenType::LE: return "LE";
        case TokenType::GE: return "GE";
        case TokenType::EQ: return "EQ";
        case TokenType::NE: return "NE";
        case TokenType::FUNCTION: return "FUNCTION";
        case TokenType::BEGIN: return "BEGIN";
        case TokenType::END: return "END";
        case TokenType::IF: return "IF";
        case TokenType::THEN: return "THEN";
        case TokenType::ELSE: return "ELSE";
        case TokenType::READ: return "READ";
        case TokenType::WRITE: return "WRITE";
        case TokenType::INTEGER: return "INTEGER";
        default: return "UNKNOWN";
    }
}

struct Token {
    TokenType type;
    string value;
    int line, col;
    
    Token() : type(TokenType::EOF_TOKEN), value(""), line(0), col(0) {}
    Token(TokenType t, const string& v, int l, int c) : type(t), value(v), line(l), col(c) {}
    Token(TokenType t, int v, int l, int c) : type(t), value(to_string(v)), line(l), col(c) {}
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
        
        if (text.length() > 0 && (unsigned char)text[0] == 0xEF && 
            (unsigned char)text[1] == 0xBB && (unsigned char)text[2] == 0xBF) {
            pos = 3; col = 4;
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
            return Token(TokenType::NUM, text.substr(start, pos - start), line, start_col);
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
                throw runtime_error(string("Недопустимый символ '") + ch + "'");
        }
    }
};

// ============================================================
// 2. УЗЛЫ AST
// ============================================================

struct ASTNode { virtual ~ASTNode() {} };
struct ProgramNode : ASTNode {
    vector<shared_ptr<ASTNode>> functions;
    shared_ptr<ASTNode> main_block;
    ProgramNode(const vector<shared_ptr<ASTNode>>& f, shared_ptr<ASTNode> m) : functions(f), main_block(m) {}
};
struct BlockNode : ASTNode { vector<shared_ptr<ASTNode>> statements; BlockNode(const vector<shared_ptr<ASTNode>>& s) : statements(s) {} };
struct FunctionDeclNode : ASTNode { string name, param_name; shared_ptr<ASTNode> body; FunctionDeclNode(const string& n, const string& p, shared_ptr<ASTNode> b) : name(n), param_name(p), body(b) {} };
struct AssignNode : ASTNode { string target; shared_ptr<ASTNode> expr; AssignNode(const string& t, shared_ptr<ASTNode> e) : target(t), expr(e) {} };
struct IfNode : ASTNode { shared_ptr<ASTNode> condition, then_stmt, else_stmt; IfNode(shared_ptr<ASTNode> c, shared_ptr<ASTNode> t, shared_ptr<ASTNode> e) : condition(c), then_stmt(t), else_stmt(e) {} };
struct ReadNode : ASTNode { vector<string> variables; ReadNode(const vector<string>& v) : variables(v) {} };
struct WriteNode : ASTNode { vector<shared_ptr<ASTNode>> expressions; WriteNode(const vector<shared_ptr<ASTNode>>& e) : expressions(e) {} };
struct BinaryOpNode : ASTNode { string op; shared_ptr<ASTNode> left, right; BinaryOpNode(const string& o, shared_ptr<ASTNode> l, shared_ptr<ASTNode> r) : op(o), left(l), right(r) {} };
struct UnaryOpNode : ASTNode { string op; shared_ptr<ASTNode> operand; UnaryOpNode(const string& o, shared_ptr<ASTNode> opd) : op(o), operand(opd) {} };
struct VariableNode : ASTNode { string name; VariableNode(const string& n) : name(n) {} };
struct ConstNode : ASTNode { int value; ConstNode(int v) : value(v) {} };
struct CallNode : ASTNode { string func_name; shared_ptr<ASTNode> arg; CallNode(const string& f, shared_ptr<ASTNode> a) : func_name(f), arg(a) {} };

// ============================================================
// 3. ПАРСЕР
// ============================================================

class Parser {
private:
    Lexer lexer;
    Token current_token;
    
    void nextToken() { current_token = lexer.nextToken(); }
    void match(TokenType expected) {
        if (current_token.type == expected) nextToken();
        else throw runtime_error("Синтаксическая ошибка: ожидался " + tokenTypeToName(expected));
    }
    string matchAndGetValue(TokenType expected) {
        if (current_token.type == expected) { string val = current_token.value; nextToken(); return val; }
        throw runtime_error("Синтаксическая ошибка");
    }
    int matchAndGetNum() {
        if (current_token.type == TokenType::NUM) { int val = stoi(current_token.value); nextToken(); return val; }
        throw runtime_error("Ожидалось число");
    }
    
public:
    Parser(const string& source) : lexer(source) { nextToken(); }
    
    void printTokens() {
        Lexer tempLexer = lexer;
        cout << "\n" << string(70, '=') << "\n";
        cout << "ТАБЛИЦА ЛЕКСЕМ (ТОКЕНОВ)\n";
        cout << string(70, '=') << "\n";
        cout << left << setw(6) << "№" << setw(20) << "Тип токена" << setw(15) << "Значение" << setw(8) << "Строка" << "Столбец\n";
        cout << string(70, '-') << "\n";
        
        int i = 1;
        try {
            while (true) {
                Token tok = tempLexer.nextToken();
                if (tok.type == TokenType::EOF_TOKEN) {
                    cout << left << setw(6) << i << setw(20) << "EOF" << setw(15) << "" << setw(8) << tok.line << tok.col << "\n";
                    break;
                }
                cout << left << setw(6) << i++ << setw(20) << tokenTypeToName(tok.type) << setw(15) << tok.value << setw(8) << tok.line << tok.col << "\n";
            }
        } catch (const exception& e) {
            cout << "\n❌ Ошибка: " << e.what() << "\n";
        }
    }
    
    void printAST(shared_ptr<ASTNode> node, int indent = 0) {
        string indentStr = string(indent * 2, ' ');
        
        if (auto pn = dynamic_pointer_cast<ProgramNode>(node)) {
            cout << indentStr << "ProgramNode\n";
            for (auto& f : pn->functions) printAST(f, indent + 1);
            cout << indentStr << "└── MainBlock\n";
            printAST(pn->main_block, indent + 1);
        }
        else if (auto bn = dynamic_pointer_cast<BlockNode>(node)) {
            cout << indentStr << "BlockNode\n";
            for (auto& s : bn->statements) printAST(s, indent + 1);
        }
        else if (auto fd = dynamic_pointer_cast<FunctionDeclNode>(node)) {
            cout << indentStr << "FunctionDeclNode(name=" << fd->name << ", param=" << fd->param_name << ")\n";
            printAST(fd->body, indent + 1);
        }
        else if (auto an = dynamic_pointer_cast<AssignNode>(node)) {
            cout << indentStr << "AssignNode\n";
            cout << indentStr << "  target: Var(" << an->target << ")\n";
            cout << indentStr << "  expr: "; printAST(an->expr, 0);
        }
        else if (auto in = dynamic_pointer_cast<IfNode>(node)) {
            cout << indentStr << "IfNode\n";
            cout << indentStr << "  condition: "; printAST(in->condition, 0);
            cout << "\n" << indentStr << "  then:\n"; printAST(in->then_stmt, indent + 2);
            cout << indentStr << "  else:\n"; printAST(in->else_stmt, indent + 2);
        }
        else if (auto rn = dynamic_pointer_cast<ReadNode>(node)) {
            cout << indentStr << "ReadNode(variables=[";
            for (size_t i = 0; i < rn->variables.size(); i++) {
                if (i > 0) cout << ", ";
                cout << rn->variables[i];
            }
            cout << "])\n";
        }
        else if (auto wn = dynamic_pointer_cast<WriteNode>(node)) {
            cout << indentStr << "WriteNode(expressions=[";
            for (size_t i = 0; i < wn->expressions.size(); i++) {
                if (i > 0) cout << ", ";
                printAST(wn->expressions[i], 0);
            }
            cout << "])\n";
        }
        else if (auto bn = dynamic_pointer_cast<BinaryOpNode>(node)) {
            cout << "BinaryOpNode(" << bn->op << ", ";
            printAST(bn->left, 0);
            cout << ", ";
            printAST(bn->right, 0);
            cout << ")";
        }
        else if (auto un = dynamic_pointer_cast<UnaryOpNode>(node)) {
            cout << "UnaryOpNode(" << un->op << ", ";
            printAST(un->operand, 0);
            cout << ")";
        }
        else if (auto vn = dynamic_pointer_cast<VariableNode>(node)) {
            cout << "Var(" << vn->name << ")";
        }
        else if (auto cn = dynamic_pointer_cast<ConstNode>(node)) {
            cout << "Const(" << cn->value << ")";
        }
        else if (auto cn = dynamic_pointer_cast<CallNode>(node)) {
            cout << "Call(" << cn->func_name << ", ";
            printAST(cn->arg, 0);
            cout << ")";
        }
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
            case TokenType::LT: op = "<"; break;
            case TokenType::GT: op = ">"; break;
            case TokenType::LE: op = "<="; break;
            case TokenType::GE: op = ">="; break;
            case TokenType::EQ: op = "="; break;
            case TokenType::NE: op = "<>"; break;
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
// 4. ГЕНЕРАТОР ASM КОДА
// ============================================================

class AsmGenerator {
private:
    ostringstream output;
    set<string> variables;
    int labelCounter = 0;
    
    string newLabel() { return "L" + to_string(++labelCounter); }
    
    string exprToAsm(shared_ptr<ASTNode> node) {
        if (auto cn = dynamic_pointer_cast<ConstNode>(node)) {
            return "mov ax, " + to_string(cn->value);
        }
        if (auto vn = dynamic_pointer_cast<VariableNode>(node)) {
            variables.insert(vn->name);
            return "mov ax, var_" + vn->name;
        }
        if (auto bn = dynamic_pointer_cast<BinaryOpNode>(node)) {
            string left = exprToAsm(bn->left);
            string right = exprToAsm(bn->right);
            string code = left + "\n    push ax\n" + right + "\n    pop bx\n";
            if (bn->op == "+") code += "add ax, bx\n";
            else if (bn->op == "-") code += "sub bx, ax\nmov ax, bx\n";
            else if (bn->op == "*") code += "imul bx\n";
            else if (bn->op == "/") code += "xchg ax, bx\ncwd\nidiv bx\n";
            return code;
        }
        if (auto un = dynamic_pointer_cast<UnaryOpNode>(node)) {
            string code = exprToAsm(un->operand);
            if (un->op == "-") code += "\nneg ax";
            return code;
        }
        return "";
    }
    
    void collectVariables(shared_ptr<ASTNode> node) {
        if (auto bn = dynamic_pointer_cast<BlockNode>(node)) {
            for (auto& s : bn->statements) collectVariables(s);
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
            for (const string& v : rn->variables) variables.insert(v);
        }
        else if (auto wn = dynamic_pointer_cast<WriteNode>(node)) {
            for (auto& e : wn->expressions) collectVariables(e);
        }
        else if (auto in = dynamic_pointer_cast<IfNode>(node)) {
            collectVariables(in->condition);
            collectVariables(in->then_stmt);
            collectVariables(in->else_stmt);
        }
    }
    
    void generateBlock(shared_ptr<ASTNode> node) {
        auto bn = dynamic_pointer_cast<BlockNode>(node);
        if (!bn) return;
        for (auto& stmt : bn->statements) generateStmt(stmt);
    }
    
    void generateStmt(shared_ptr<ASTNode> stmt) {
        if (auto an = dynamic_pointer_cast<AssignNode>(stmt)) {
            output << exprToAsm(an->expr) << "\n";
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
                output << exprToAsm(e) << "\n";
                output << "    WRITE_INT\n";
            }
        }
        else if (auto in = dynamic_pointer_cast<IfNode>(stmt)) {
            string elseLabel = newLabel();
            string endifLabel = newLabel();
            
            auto cond = dynamic_pointer_cast<BinaryOpNode>(in->condition);
            if (cond) {
                output << exprToAsm(cond->left) << "\n";
                output << "    push ax\n";
                output << exprToAsm(cond->right) << "\n";
                output << "    pop bx\n";
                output << "    cmp bx, ax\n";
                if (cond->op == "<") output << "    jge " << elseLabel << "\n";
                else if (cond->op == ">") output << "    jle " << elseLabel << "\n";
                else if (cond->op == "=") output << "    jne " << elseLabel << "\n";
                else if (cond->op == "<>") output << "    je " << elseLabel << "\n";
            }
            generateBlock(in->then_stmt);
            output << "    jmp " << endifLabel << "\n";
            output << elseLabel << ":\n";
            generateBlock(in->else_stmt);
            output << endifLabel << ":\n";
        }
        else if (auto bn = dynamic_pointer_cast<BlockNode>(stmt)) {
            generateBlock(stmt);
        }
    }
    
public:
    string generate(shared_ptr<ASTNode> ast) {
        auto pn = dynamic_pointer_cast<ProgramNode>(ast);
        
        collectVariables(pn->main_block);
        for (auto& f : pn->functions) {
            auto fd = dynamic_pointer_cast<FunctionDeclNode>(f);
            if (fd) collectVariables(fd->body);
        }
        
        output << ".MODEL SMALL\n";
        output << ".STACK 100h\n";
        output << ".DATA\n\n";
        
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
        
        for (const string& var : variables) {
            output << "var_" << var << " DW ?\n";
        }
        
        output << "\n.CODE\n\n";
        output << "main:\n";
        output << "    mov ax, @data\n";
        output << "    mov ds, ax\n\n";
        
        generateBlock(pn->main_block);
        
        output << "\n    mov ax, 4C00h\n";
        output << "    int 21h\n";
        output << "END main\n";
        
        return output.str();
    }
};

// ============================================================
// 5. СЕМАНТИЧЕСКИЙ АНАЛИЗ
// ============================================================

class SemanticAnalyzer {
private:
    map<string, string> symbols;
    bool hasError = false;
    
    void checkExpr(shared_ptr<ASTNode> node, const string& currentFunc) {
        if (auto vn = dynamic_pointer_cast<VariableNode>(node)) {
            if (currentFunc.empty() || vn->name != currentFunc) {
                if (symbols.find(vn->name) == symbols.end()) {
                    symbols[vn->name] = "var";
                }
            }
        }
        else if (auto bn = dynamic_pointer_cast<BinaryOpNode>(node)) {
            checkExpr(bn->left, currentFunc);
            checkExpr(bn->right, currentFunc);
        }
        else if (auto un = dynamic_pointer_cast<UnaryOpNode>(node)) {
            checkExpr(un->operand, currentFunc);
        }
        else if (auto cn = dynamic_pointer_cast<CallNode>(node)) {
            if (symbols.find(cn->func_name) == symbols.end() || symbols[cn->func_name] != "func") {
                cout << "❌ Семантическая ошибка: вызов необъявленной функции '" << cn->func_name << "'\n";
                hasError = true;
            }
            checkExpr(cn->arg, currentFunc);
        }
    }
    
    void checkStmt(shared_ptr<ASTNode> node, const string& currentFunc) {
        if (auto an = dynamic_pointer_cast<AssignNode>(node)) {
            if (currentFunc.empty() || an->target != currentFunc) {
                if (symbols.find(an->target) == symbols.end()) {
                    symbols[an->target] = "var";
                }
            }
            checkExpr(an->expr, currentFunc);
        }
        else if (auto in = dynamic_pointer_cast<IfNode>(node)) {
            checkExpr(in->condition, currentFunc);
            checkStmt(in->then_stmt, currentFunc);
            checkStmt(in->else_stmt, currentFunc);
        }
        else if (auto rn = dynamic_pointer_cast<ReadNode>(node)) {
            for (const string& v : rn->variables) {
                if (symbols.find(v) == symbols.end()) symbols[v] = "var";
            }
        }
        else if (auto wn = dynamic_pointer_cast<WriteNode>(node)) {
            for (auto& e : wn->expressions) checkExpr(e, currentFunc);
        }
        else if (auto bn = dynamic_pointer_cast<BlockNode>(node)) {
            for (auto& s : bn->statements) checkStmt(s, currentFunc);
        }
    }
    
public:
    bool analyze(shared_ptr<ASTNode> ast) {
        hasError = false;
        auto pn = dynamic_pointer_cast<ProgramNode>(ast);
        
        for (auto& f : pn->functions) {
            auto fd = dynamic_pointer_cast<FunctionDeclNode>(f);
            if (fd) {
                if (symbols.find(fd->name) != symbols.end()) {
                    cout << "❌ Семантическая ошибка: функция '" << fd->name << "' уже объявлена\n";
                    hasError = true;
                }
                symbols[fd->name] = "func";
            }
        }
        
        for (auto& f : pn->functions) {
            auto fd = dynamic_pointer_cast<FunctionDeclNode>(f);
            if (fd) {
                symbols[fd->param_name] = "var";
                auto block = dynamic_pointer_cast<BlockNode>(fd->body);
                if (block) {
                    for (auto& stmt : block->statements) checkStmt(stmt, fd->name);
                }
                symbols.erase(fd->param_name);
            }
        }
        
        auto block = dynamic_pointer_cast<BlockNode>(pn->main_block);
        if (block) {
            for (auto& stmt : block->statements) checkStmt(stmt, "");
        }
        
        return !hasError;
    }
};

// ============================================================
// 6. ГЛАВНАЯ ФУНКЦИЯ
// ============================================================

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Использование:\n";
        cout << "  compiler.exe <input.pas>                    - вывод токенов и AST\n";
        cout << "  compiler.exe <input.pas> <output.asm>       - генерация ASM файла\n";
        return 1;
    }
    
    ifstream file(argv[1]);
    if (!file.is_open()) {
        cerr << "Ошибка: не удалось открыть файл " << argv[1] << endl;
        return 1;
    }
    
    string source((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
    file.close();
    
    cout << "\n📄 Анализируемый файл: " << argv[1] << "\n";
    cout << string(70, '-') << "\n";
    cout << source << "\n";
    cout << string(70, '-') << "\n";
    
    try {
        Parser parser(source);
        parser.printTokens();
        
        cout << "\n" << string(70, '=') << "\n";
        cout << "РЕЗУЛЬТАТ СИНТАКСИЧЕСКОГО АНАЛИЗА (AST)\n";
        cout << string(70, '=') << "\n\n";
        
        // Создаем новый парсер для AST
        Parser parser2(source);
        auto ast = parser2.parse();
        
        SemanticAnalyzer semantic;
        bool valid = semantic.analyze(ast);
        
        if (!valid) {
            cout << "\n❌ Семантические ошибки обнаружены\n";
            return 1;
        }
        
        cout << "✅ Синтаксический и семантический анализ успешен!\n\n";
        cout << "📊 Абстрактное синтаксическое дерево (AST):\n\n";
        parser2.printAST(ast);
        cout << "\n";
        
        if (argc >= 3) {
            AsmGenerator generator;
            string asmCode = generator.generate(ast);
            
            ofstream out(argv[2]);
            if (!out.is_open()) {
                cerr << "Ошибка: не удалось создать файл " << argv[2] << endl;
                return 1;
            }
            out << asmCode;
            out.close();
            
            cout << "\n✅ ASM код сгенерирован: " << argv[2] << "\n";
        }
        
    } catch (const exception& e) {
        cout << "\n❌ Ошибка: " << e.what() << "\n";
        return 1;
    }
    
    cout << "\n" << string(70, '=') << "\n";
    cout << "АНАЛИЗ ЗАВЕРШЁН УСПЕШНО\n";
    cout << string(70, '=') << "\n";
    
    return 0;
}