//**************************************************************
// cgen.h - 代码生成器类定义
//**************************************************************

#ifndef CGEN_H
#define CGEN_H

#include <iostream>
#include <map>
#include <vector>
#include <string>
#include <list>
#include "emit.h"

using std::ostream;
using std::map;
using std::vector;
using std::string;
using std::list;
using std::pair;

// 前向声明
class CgenNode;
class CgenClassTable;
class Environment;

// 符号类型定义
typedef string Symbol;

// 基础类名
extern Symbol Object;
extern Symbol IO;
extern Symbol Int;
extern Symbol Bool;
extern Symbol Str;
extern Symbol Main;
extern Symbol No_class;
extern Symbol SELF_TYPE;
extern Symbol self;
extern Symbol prim_slot;

//--------------------------------------------------------------
// 表达式节点基类
//--------------------------------------------------------------
class Expression_class {
public:
    Symbol type;  // 表达式类型
    virtual ~Expression_class() {}
    virtual void code(ostream& s, Environment& env) = 0;
};

typedef Expression_class* Expression;

//--------------------------------------------------------------
// 特征（Feature）节点基类
//--------------------------------------------------------------
class Feature_class {
public:
    Symbol name;
    virtual ~Feature_class() {}
    virtual bool is_method() = 0;
};

typedef Feature_class* Feature;
typedef vector<Feature> Features;

//--------------------------------------------------------------
// 属性节点
//--------------------------------------------------------------
class attr_class : public Feature_class {
public:
    Symbol type_decl;
    Expression init;
    
    attr_class(Symbol n, Symbol t, Expression i)
        : type_decl(t), init(i) { name = n; }
    bool is_method() override { return false; }
};

//--------------------------------------------------------------
// 形式参数
//--------------------------------------------------------------
class Formal_class {
public:
    Symbol name;
    Symbol type_decl;
    Formal_class(Symbol n, Symbol t) : name(n), type_decl(t) {}
};

typedef Formal_class* Formal;
typedef vector<Formal> Formals;

//--------------------------------------------------------------
// 方法节点
//--------------------------------------------------------------
class method_class : public Feature_class {
public:
    Formals formals;
    Symbol return_type;
    Expression expr;
    
    method_class(Symbol n, Formals f, Symbol r, Expression e)
        : formals(f), return_type(r), expr(e) { name = n; }
    bool is_method() override { return true; }
};

//--------------------------------------------------------------
// 类节点
//--------------------------------------------------------------
class Class__class {
public:
    Symbol name;
    Symbol parent;
    Features features;
    Symbol filename;
    
    Class__class(Symbol n, Symbol p, Features f, Symbol fn)
        : name(n), parent(p), features(f), filename(fn) {}
};

typedef Class__class* Class_;
typedef vector<Class_> Classes;

//--------------------------------------------------------------
// 程序节点
//--------------------------------------------------------------
class program_class {
public:
    Classes classes;
    program_class(Classes c) : classes(c) {}
};

typedef program_class* Program;

//--------------------------------------------------------------
// 环境类 - 管理变量绑定
//--------------------------------------------------------------
class Environment {
private:
    // let变量表：变量名 -> 栈偏移量列表（支持嵌套作用域）
    map<Symbol, list<int>> var_table;
    
    // 参数表：变量名 -> FP偏移量列表
    map<Symbol, list<int>> param_table;
    
    // 当前栈偏移量
    int current_offset;
    
public:
    CgenNode* class_node;           // 当前类节点
    CgenClassTable* class_table;    // 类表引用
    
    Environment() : current_offset(0), class_node(nullptr), class_table(nullptr) {}
    
    // 作用域管理
    void enter_scope() {
        // 使用list头部追踪作用域
    }
    
    void exit_scope() {
        // 清理当前作用域的变量
    }
    
    // 添加let变量，返回SP偏移量
    int add_var(Symbol sym) {
        current_offset++;
        var_table[sym].push_front(current_offset);
        return current_offset;
    }
    
    // 移除let变量
    void remove_var(Symbol sym) {
        if (!var_table[sym].empty()) {
            var_table[sym].pop_front();
            current_offset--;
        }
    }
    
    // 添加参数（FP正偏移）
    void add_param(Symbol sym, int offset) {
        param_table[sym].push_front(offset);
    }
    
    // 移除参数
    void remove_param(Symbol sym) {
        if (!param_table[sym].empty()) {
            param_table[sym].pop_front();
        }
    }
    
    // 查找let变量，返回SP偏移量，-1表示未找到
    int lookup_var(Symbol sym) {
        auto it = var_table.find(sym);
        if (it != var_table.end() && !it->second.empty()) {
            return it->second.front();
        }
        return -1;
    }
    
    // 查找参数，返回FP偏移量，-1表示未找到
    int lookup_param(Symbol sym) {
        auto it = param_table.find(sym);
        if (it != param_table.end() && !it->second.empty()) {
            return it->second.front();
        }
        return -1;
    }
    
    // 查找属性偏移量（在class_node中查找）
    int lookup_attrib(Symbol sym);
    
    // 获取当前栈深度
    int get_stack_depth() const { return current_offset; }
    
    // 重置栈深度
    void reset_stack() { current_offset = 0; }
};

//--------------------------------------------------------------
// 代码生成类节点
//--------------------------------------------------------------
class CgenNode {
private:
    Class_ class_def;
    CgenNode* parent_nd;
    vector<CgenNode*> children;
    int class_tag;
    
    // 属性表：属性名 -> 对象内偏移量
    map<Symbol, int> attrib_table;
    
    // 方法分发表：方法名 -> (定义类名, 索引)
    map<Symbol, pair<Symbol, int>> dispatch_table;
    
    // 所有方法列表（按顺序）
    vector<pair<Symbol, Symbol>> method_list; // (方法名, 定义类名)
    
    // 所有属性列表（按顺序）
    vector<Symbol> attrib_list;
    
public:
    CgenNode(Class_ c, int tag)
        : class_def(c), parent_nd(nullptr), class_tag(tag) {}
    
    Symbol get_name() const { return class_def->name; }
    Symbol get_parent_name() const { return class_def->parent; }
    CgenNode* get_parent() const { return parent_nd; }
    void set_parent(CgenNode* p) { parent_nd = p; }
    void add_child(CgenNode* c) { children.push_back(c); }
    int get_tag() const { return class_tag; }
    Features get_features() const { return class_def->features; }
    
    // 构建属性表
    void build_attrib_table();
    
    // 构建分发表
    void build_dispatch_table();
    
    // 获取对象大小（字数）
    int get_object_size() const { 
        return DEFAULT_OBJFIELDS + attrib_list.size(); 
    }
    
    // 获取属性偏移量
    int get_attrib_offset(Symbol name) const {
        auto it = attrib_table.find(name);
        return (it != attrib_table.end()) ? it->second : -1;
    }
    
    // 获取方法索引
    int get_method_index(Symbol name) const {
        auto it = dispatch_table.find(name);
        return (it != dispatch_table.end()) ? it->second.second : -1;
    }
    
    // 获取方法定义类
    Symbol get_method_class(Symbol name) const {
        auto it = dispatch_table.find(name);
        return (it != dispatch_table.end()) ? it->second.first : "";
    }
    
    // 获取属性列表
    const vector<Symbol>& get_attrib_list() const { return attrib_list; }
    
    // 获取方法列表
    const vector<pair<Symbol, Symbol>>& get_method_list() const { return method_list; }
    
    // 代码生成
    void code_protobj(ostream& s, CgenClassTable& ct);     // 原型对象
    void code_dispatch_table(ostream& s);                   // 分发表
    void code_init(ostream& s, Environment& env);           // 初始化方法
    void code_methods(ostream& s, Environment& env);        // 所有方法
};

//--------------------------------------------------------------
// 类表 - 管理所有类信息
//--------------------------------------------------------------
class CgenClassTable {
private:
    map<Symbol, CgenNode*> class_map;
    vector<CgenNode*> class_list;  // 按标签排序
    CgenNode* root;                // Object类
    int next_tag;
    int next_label;
    
    // 常量表
    map<int, int> int_table;           // 整数值 -> 常量索引
    map<string, int> string_table;     // 字符串 -> 常量索引
    int next_int_const;
    int next_str_const;
    
public:
    CgenClassTable(Classes classes);
    
    // 安装基础类
    void install_basic_classes();
    
    // 构建继承图
    void build_inheritance_graph();
    
    // 构建所有表
    void build_all_tables();
    
    // 代码生成
    void code(ostream& s);
    void code_global_data(ostream& s);
    void code_global_text(ostream& s);
    void code_constants(ostream& s);
    void code_class_name_table(ostream& s);
    void code_class_obj_table(ostream& s);
    void code_dispatch_tables(ostream& s);
    void code_prototype_objects(ostream& s);
    void code_initializers(ostream& s);
    void code_class_methods(ostream& s);
    
    // 查找类节点
    CgenNode* lookup(Symbol name) {
        auto it = class_map.find(name);
        return (it != class_map.end()) ? it->second : nullptr;
    }
    
    // 获取唯一标签
    int get_new_label() { return next_label++; }
    
    // 常量管理
    int get_or_create_int_const(int val);
    int get_or_create_string_const(const string& str);
    
    // 获取类列表
    const vector<CgenNode*>& get_class_list() const { return class_list; }
};

//--------------------------------------------------------------
// 各种表达式类定义
//--------------------------------------------------------------

// 整数常量
class int_const_class : public Expression_class {
public:
    int value;
    int_const_class(int v) : value(v) { type = "Int"; }
    void code(ostream& s, Environment& env) override;
};

// 字符串常量
class string_const_class : public Expression_class {
public:
    string value;
    string_const_class(const string& v) : value(v) { type = "String"; }
    void code(ostream& s, Environment& env) override;
};

// 布尔常量
class bool_const_class : public Expression_class {
public:
    bool value;
    bool_const_class(bool v) : value(v) { type = "Bool"; }
    void code(ostream& s, Environment& env) override;
};

// 对象引用
class object_class : public Expression_class {
public:
    Symbol name;
    object_class(Symbol n) : name(n) {}
    void code(ostream& s, Environment& env) override;
};

// 赋值表达式
class assign_class : public Expression_class {
public:
    Symbol name;
    Expression expr;
    assign_class(Symbol n, Expression e) : name(n), expr(e) {}
    void code(ostream& s, Environment& env) override;
};

// 加法
class plus_class : public Expression_class {
public:
    Expression e1, e2;
    plus_class(Expression a, Expression b) : e1(a), e2(b) { type = "Int"; }
    void code(ostream& s, Environment& env) override;
};

// 减法
class sub_class : public Expression_class {
public:
    Expression e1, e2;
    sub_class(Expression a, Expression b) : e1(a), e2(b) { type = "Int"; }
    void code(ostream& s, Environment& env) override;
};

// 乘法
class mul_class : public Expression_class {
public:
    Expression e1, e2;
    mul_class(Expression a, Expression b) : e1(a), e2(b) { type = "Int"; }
    void code(ostream& s, Environment& env) override;
};

// 除法
class divide_class : public Expression_class {
public:
    Expression e1, e2;
    divide_class(Expression a, Expression b) : e1(a), e2(b) { type = "Int"; }
    void code(ostream& s, Environment& env) override;
};

// 取反
class neg_class : public Expression_class {
public:
    Expression e1;
    neg_class(Expression a) : e1(a) { type = "Int"; }
    void code(ostream& s, Environment& env) override;
};

// 小于比较
class lt_class : public Expression_class {
public:
    Expression e1, e2;
    lt_class(Expression a, Expression b) : e1(a), e2(b) { type = "Bool"; }
    void code(ostream& s, Environment& env) override;
};

// 小于等于比较
class leq_class : public Expression_class {
public:
    Expression e1, e2;
    leq_class(Expression a, Expression b) : e1(a), e2(b) { type = "Bool"; }
    void code(ostream& s, Environment& env) override;
};

// 相等比较
class eq_class : public Expression_class {
public:
    Expression e1, e2;
    eq_class(Expression a, Expression b) : e1(a), e2(b) { type = "Bool"; }
    void code(ostream& s, Environment& env) override;
};

// 逻辑非
class comp_class : public Expression_class {
public:
    Expression e1;
    comp_class(Expression a) : e1(a) { type = "Bool"; }
    void code(ostream& s, Environment& env) override;
};

// new 表达式
class new__class : public Expression_class {
public:
    Symbol type_name;
    new__class(Symbol t) : type_name(t) { type = t; }
    void code(ostream& s, Environment& env) override;
};

// isvoid 表达式
class isvoid_class : public Expression_class {
public:
    Expression e1;
    isvoid_class(Expression a) : e1(a) { type = "Bool"; }
    void code(ostream& s, Environment& env) override;
};

// 条件表达式
class cond_class : public Expression_class {
public:
    Expression pred, then_exp, else_exp;
    cond_class(Expression p, Expression t, Expression e)
        : pred(p), then_exp(t), else_exp(e) {}
    void code(ostream& s, Environment& env) override;
};

// 循环表达式
class loop_class : public Expression_class {
public:
    Expression pred, body;
    loop_class(Expression p, Expression b) : pred(p), body(b) {}
    void code(ostream& s, Environment& env) override;
};

// 块表达式
class block_class : public Expression_class {
public:
    vector<Expression> body;
    block_class(vector<Expression> b) : body(b) {}
    void code(ostream& s, Environment& env) override;
};

// let 表达式
class let_class : public Expression_class {
public:
    Symbol identifier;
    Symbol type_decl;
    Expression init;
    Expression body;
    let_class(Symbol id, Symbol t, Expression i, Expression b)
        : identifier(id), type_decl(t), init(i), body(b) {}
    void code(ostream& s, Environment& env) override;
};

// case 分支
class branch_class {
public:
    Symbol name;
    Symbol type_decl;
    Expression expr;
    branch_class(Symbol n, Symbol t, Expression e)
        : name(n), type_decl(t), expr(e) {}
};

typedef branch_class* Case;
typedef vector<Case> Cases;

// case 表达式
class typcase_class : public Expression_class {
public:
    Expression expr;
    Cases cases;
    typcase_class(Expression e, Cases c) : expr(e), cases(c) {}
    void code(ostream& s, Environment& env) override;
};

// 方法调用
class dispatch_class : public Expression_class {
public:
    Expression expr;
    Symbol name;
    vector<Expression> actual;
    dispatch_class(Expression e, Symbol n, vector<Expression> a)
        : expr(e), name(n), actual(a) {}
    void code(ostream& s, Environment& env) override;
};

// 静态方法调用
class static_dispatch_class : public Expression_class {
public:
    Expression expr;
    Symbol type_name;
    Symbol name;
    vector<Expression> actual;
    static_dispatch_class(Expression e, Symbol t, Symbol n, vector<Expression> a)
        : expr(e), type_name(t), name(n), actual(a) {}
    void code(ostream& s, Environment& env) override;
};

// 无初始化表达式
class no_expr_class : public Expression_class {
public:
    no_expr_class() {}
    void code(ostream& s, Environment& env) override;
};

#endif // CGEN_H