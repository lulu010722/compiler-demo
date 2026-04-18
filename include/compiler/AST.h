#ifndef COMPILER_AST_H
#define COMPILER_AST_H

#include <string>
#include <vector>
#include <memory>
#include <variant>

namespace compiler {
namespace ast {

enum class TypeKind {
    INT, FLOAT, DOUBLE, STRING, BOOL,
    ARRAY, STRUCT, VOID, ERROR
};

struct Type {
    TypeKind kind = TypeKind::INT;
    std::string structName;
    std::shared_ptr<Type> elementType;
    int arraySize = 0;

    static Type Int() { return Type{TypeKind::INT}; }
    static Type Float() { return Type{TypeKind::FLOAT}; }
    static Type Double() { return Type{TypeKind::DOUBLE}; }
    static Type String() { return Type{TypeKind::STRING}; }
    static Type Bool() { return Type{TypeKind::BOOL}; }
    static Type Void() { return Type{TypeKind::VOID}; }
    static Type Error() { return Type{TypeKind::ERROR}; }

    static Type Array(Type elemType, int size = 0) {
        Type t{TypeKind::ARRAY};
        t.elementType = std::make_shared<Type>(std::move(elemType));
        t.arraySize = size;
        return t;
    }

    static Type Struct(const std::string& name) {
        return Type{TypeKind::STRUCT, name};
    }

    std::string ToString() const;
    bool operator==(const Type& other) const;
};

struct Expr;
struct Stmt;

using ExprPtr = std::unique_ptr<Expr>;
using StmtPtr = std::unique_ptr<Stmt>;

struct VarExpr {
    std::string name;
};

struct LiteralExpr {
    std::variant<int, double, std::string, bool> value;
};

struct BinaryExpr {
    std::string op;
    ExprPtr left;
    ExprPtr right;
};

struct UnaryExpr {
    std::string op;
    ExprPtr operand;
};

struct CallExpr {
    std::string callee;
    std::vector<ExprPtr> args;
};

struct IndexExpr {
    ExprPtr array;
    ExprPtr index;
};

struct MemberExpr {
    ExprPtr object;
    std::string member;
};

struct AssignExpr {
    ExprPtr target;
    ExprPtr value;
};

struct Expr {
    std::variant<VarExpr, LiteralExpr, BinaryExpr, UnaryExpr,
                 CallExpr, IndexExpr, MemberExpr, AssignExpr> variant;
    Type type;

    template<typename T>
    T& as() { return std::get<T>(variant); }

    template<typename T>
    const T& as() const { return std::get<T>(variant); }

    template<typename T>
    bool is() const { return std::holds_alternative<T>(variant); }
};

struct IfStmt {
    ExprPtr condition;
    std::vector<StmtPtr> thenBranch;
    std::vector<StmtPtr> elseBranch;
};

struct WhileStmt {
    ExprPtr condition;
    std::vector<StmtPtr> body;
};

struct ForStmt {
    StmtPtr init;
    ExprPtr condition;
    ExprPtr update;
    std::vector<StmtPtr> body;
};

struct ReturnStmt {
    ExprPtr value;
};

struct ExprStmt {
    ExprPtr expr;
};

struct VarDecl {
    std::string name;
    Type type;
    ExprPtr init;
    bool isConst;
};

struct FuncDecl {
    std::string name;
    Type returnType;
    std::vector<std::pair<std::string, Type>> params;
    std::vector<StmtPtr> body;
};

struct StructDecl {
    std::string name;
    std::vector<std::pair<std::string, Type>> members;
};

struct Stmt {
    std::variant<IfStmt, WhileStmt, ForStmt, ReturnStmt,
                 ExprStmt, VarDecl> variant;

    template<typename T>
    T& as() { return std::get<T>(variant); }

    template<typename T>
    const T& as() const { return std::get<T>(variant); }

    template<typename T>
    bool is() const { return std::holds_alternative<T>(variant); }
};

struct Program {
    std::vector<FuncDecl> functions;
    std::vector<StructDecl> structs;
    std::vector<VarDecl> globalVars;
    std::vector<StmtPtr> statements;
};

inline bool Type::operator==(const Type& other) const {
    if (kind != other.kind) return false;
    if (kind == TypeKind::STRUCT && structName != other.structName) return false;
    if (kind == TypeKind::ARRAY) {
        if (!elementType || !other.elementType) return elementType.get() == other.elementType.get();
        return *elementType == *other.elementType;
    }
    return true;
}

inline bool operator!=(const Type& a, const Type& b) { return !(a == b); }

inline std::string Type::ToString() const {
    switch (kind) {
        case TypeKind::INT: return "int";
        case TypeKind::FLOAT: return "float";
        case TypeKind::DOUBLE: return "double";
        case TypeKind::STRING: return "string";
        case TypeKind::BOOL: return "bool";
        case TypeKind::VOID: return "void";
        case TypeKind::STRUCT: return structName;
        case TypeKind::ARRAY: return elementType ? elementType->ToString() + "[]" : "unknown[]";
        default: return "unknown";
    }
}

}  // namespace ast
}  // namespace compiler

#endif // COMPILER_AST_H
