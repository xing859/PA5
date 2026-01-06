//**************************************************************
// cgen.cc - 代码生成器实现
//**************************************************************

#include "cgen.h"
#include <algorithm>
#include <sstream>

// 全局符号定义
Symbol Object = "Object";
Symbol IO = "IO";
Symbol Int = "Int";
Symbol Bool = "Bool";
Symbol Str = "String";
Symbol Main = "Main";
Symbol No_class = "No_class";
Symbol SELF_TYPE = "SELF_TYPE";
Symbol self = "self";
Symbol prim_slot = "prim_slot";

//==============================================================
// Environment 实现
//==============================================================

int Environment::lookup_attrib(Symbol sym) {
    if (class_node) {
        return class_node->get_attrib_offset(sym);
    }
    return -1;
}

//==============================================================
// CgenNode 实现
//==============================================================

void CgenNode::build_attrib_table() {
    // 首先继承父类的属性
    if (parent_nd) {
        attrib_list = parent_nd->get_attrib_list();
        attrib_table = parent_nd->attrib_table;
    }
    
    // 添加当前类的属性
    for (Feature f : get_features()) {
        if (!f->is_method()) {
            Symbol name = f->name;
            int offset = DEFAULT_OBJFIELDS + attrib_list.size();
            attrib_table[name] = offset;
            attrib_list.push_back(name);
        }
    }
}

void CgenNode::build_dispatch_table() {
    // 继承父类的方法表
    if (parent_nd) {
        method_list = parent_nd->get_method_list();
        dispatch_table = parent_nd->dispatch_table;
    }
    
    // 处理当前类的方法
    for (Feature f : get_features()) {
        if (f->is_method()) {
            Symbol name = f->name;
            auto it = dispatch_table.find(name);
            
            if (it != dispatch_table.end()) {
                // 方法重写：更新定义类，索引保持不变
                int idx = it->second.second;
                dispatch_table[name] = {get_name(), idx};
                method_list[idx] = {name, get_name()};
            } else {
                // 新方法：追加到末尾
                int idx = method_list.size();
                dispatch_table[name] = {get_name(), idx};
                method_list.push_back({name, get_name()});
            }
        }
    }
}

//--------------------------------------------------------------
// 生成原型对象
//--------------------------------------------------------------
void CgenNode::code_protobj(ostream& s, CgenClassTable& ct) {
    s << get_name() << PROTOBJ_SUFFIX << ":" << endl;
    
    // 类标签
    emit_word(class_tag, s);
    
    // 对象大小
    emit_word(get_object_size(), s);
    
    // 分发表指针
    emit_word(string(get_name()) + DISPTAB_SUFFIX, s);
    
    // 属性初始值
    for (Symbol attr_name : attrib_list) {
        // 查找属性类型
        Symbol attr_type = "";
        CgenNode* cn = this;
        while (cn) {
            for (Feature f : cn->get_features()) {
                if (!f->is_method() && f->name == attr_name) {
                    attr_type = static_cast<attr_class*>(f)->type_decl;
                    break;
                }
            }
            if (attr_type != "") break;
            cn = cn->get_parent();
        }
        
        // 根据类型设置默认值
        if (attr_type == Int) {
            emit_word("int_const0", s);  // 默认为0
        } else if (attr_type == Bool) {
            emit_word("bool_const0", s); // 默认为false
        } else if (attr_type == Str) {
            emit_word("str_const0", s);  // 默认为空串
        } else {
            emit_word(0, s);             // 其他对象默认为void
        }
    }
}

//--------------------------------------------------------------
// 生成分发表
//--------------------------------------------------------------
void CgenNode::code_dispatch_table(ostream& s) {
    s << get_name() << DISPTAB_SUFFIX << ":" << endl;
    
    for (const auto& m : method_list) {
        Symbol method_name = m.first;
        Symbol class_name = m.second;
        s << "\t.word\t" << class_name << "." << method_name << endl;
    }
}

//--------------------------------------------------------------
// 生成初始化方法
//--------------------------------------------------------------
void CgenNode::code_init(ostream& s, Environment& env) {
    emit_label_def(string(get_name()) + CLASSINIT_SUFFIX, s);
    
    // 设置栈帧
    emit_addiu(SP, SP, -12, s);
    emit_store(FP, 3, SP, s);
    emit_store(SELF, 2, SP, s);
    emit_store(RA, 1, SP, s);
    emit_addiu(FP, SP, 4, s);
    emit_move(SELF, ACC, s);
    
    // 调用父类初始化
    if (parent_nd && get_parent_name() != No_class) {
        emit_jal(string(get_parent_name()) + CLASSINIT_SUFFIX, s);
    }
    
    // 初始化当前类的属性
    for (Feature f : get_features()) {
        if (!f->is_method()) {
            attr_class* attr = static_cast<attr_class*>(f);
            if (attr->init) {
                // 计算初始化表达式
                attr->init->code(s, env);
                // 存储到属性位置
                int offset = get_attrib_offset(attr->name);
                emit_store(ACC, offset, SELF, s);
            }
        }
    }
    
    // 返回self
    emit_move(ACC, SELF, s);
    
    // 恢复栈帧
    emit_load(FP, 3, SP, s);
    emit_load(SELF, 2, SP, s);
    emit_load(RA, 1, SP, s);
    emit_addiu(SP, SP, 12, s);
    emit_return(s);
}

//--------------------------------------------------------------
// 生成类方法
//--------------------------------------------------------------
void CgenNode::code_methods(ostream& s, Environment& env) {
    // 跳过基础类
    if (get_name() == Object || get_name() == IO || 
        get_name() == Int || get_name() == Bool || get_name() == Str) {
        return;
    }
    
    for (Feature f : get_features()) {
        if (f->is_method()) {
            method_class* method = static_cast<method_class*>(f);
            
            // 方法标签
            s << get_name() << "." << method->name << ":" << endl;
            
            // 设置栈帧
            emit_addiu(SP, SP, -12, s);
            emit_store(FP, 3, SP, s);
            emit_store(SELF, 2, SP, s);
            emit_store(RA, 1, SP, s);
            emit_addiu(FP, SP, 4, s);
            emit_move(SELF, ACC, s);
            
            // 绑定形式参数
            env.reset_stack();
            int param_offset = 2 + method->formals.size();
            for (Formal formal : method->formals) {
                env.add_param(formal->name, param_offset);
                param_offset--;
            }
            
            // 生成方法体代码
            method->expr->code(s, env);
            
            // 清理参数绑定
            for (Formal formal : method->formals) {
                env.remove_param(formal->name);
            }
            
            // 恢复栈帧
            emit_load(FP, 3, SP, s);
            emit_load(SELF, 2, SP, s);
            emit_load(RA, 1, SP, s);
            
            // 弹出参数
            int stack_cleanup = 12 + method->formals.size() * WORD_SIZE;
            emit_addiu(SP, SP, stack_cleanup, s);
            emit_return(s);
        }
    }
}

//==============================================================
// CgenClassTable 实现
//==============================================================

CgenClassTable::CgenClassTable(Classes classes)
    : root(nullptr), next_tag(0), next_label(0),
      next_int_const(0), next_str_const(0) {
    
    // 安装基础类
    install_basic_classes();
    
    // 添加用户定义的类
    for (Class_ c : classes) {
        CgenNode* node = new CgenNode(c, next_tag++);
        class_map[c->name] = node;
        class_list.push_back(node);
    }
    
    // 构建继承图
    build_inheritance_graph();
    
    // 构建所有表
    build_all_tables();
}

void CgenClassTable::install_basic_classes() {
    // 创建基础类
    
    // Object 类
    Features object_features;
    object_features.push_back(new method_class(
        "abort", {}, Object, new no_expr_class()));
    object_features.push_back(new method_class(
        "type_name", {}, Str, new no_expr_class()));
    object_features.push_back(new method_class(
        "copy", {}, SELF_TYPE, new no_expr_class()));
    
    Class_ object_class = new Class__class(Object, No_class, object_features, "");
    CgenNode* object_node = new CgenNode(object_class, next_tag++);
    class_map[Object] = object_node;
    class_list.push_back(object_node);
    root = object_node;
    
    // IO 类
    Features io_features;
    io_features.push_back(new method_class(
        "out_string", {new Formal_class("x", Str)}, SELF_TYPE, new no_expr_class()));
    io_features.push_back(new method_class(
        "out_int", {new Formal_class("x", Int)}, SELF_TYPE, new no_expr_class()));
    io_features.push_back(new method_class(
        "in_string", {}, Str, new no_expr_class()));
    io_features.push_back(new method_class(
        "in_int", {}, Int, new no_expr_class()));
    
    Class_ io_class = new Class__class(IO, Object, io_features, "");
    CgenNode* io_node = new CgenNode(io_class, next_tag++);
    class_map[IO] = io_node;
    class_list.push_back(io_node);
    
    // Int 类
    Features int_features;
    int_features.push_back(new attr_class("_val", prim_slot, nullptr));
    Class_ int_class = new Class__class(Int, Object, int_features, "");
    CgenNode* int_node = new CgenNode(int_class, next_tag++);
    class_map[Int] = int_node;
    class_list.push_back(int_node);
    
    // Bool 类
    Features bool_features;
    bool_features.push_back(new attr_class("_val", prim_slot, nullptr));
    Class_ bool_class = new Class__class(Bool, Object, bool_features, "");
    CgenNode* bool_node = new CgenNode(bool_class, next_tag++);
    class_map[Bool] = bool_node;
    class_list.push_back(bool_node);
    
    // String 类
    Features str_features;
    str_features.push_back(new attr_class("_val", Int, nullptr));
    str_features.push_back(new attr_class("_str_field", prim_slot, nullptr));
    str_features.push_back(new method_class(
        "length", {}, Int, new no_expr_class()));
    str_features.push_back(new method_class(
        "concat", {new Formal_class("s", Str)}, Str, new no_expr_class()));
    str_features.push_back(new method_class(
        "substr", {new Formal_class("i", Int), new Formal_class("l", Int)}, 
        Str, new no_expr_class()));
    
    Class_ str_class = new Class__class(Str, Object, str_features, "");
    CgenNode* str_node = new CgenNode(str_class, next_tag++);
    class_map[Str] = str_node;
    class_list.push_back(str_node);
}

void CgenClassTable::build_inheritance_graph() {
    for (CgenNode* node : class_list) {
        Symbol parent_name = node->get_parent_name();
        if (parent_name != No_class) {
            CgenNode* parent = lookup(parent_name);
            if (parent) {
                node->set_parent(parent);
                parent->add_child(node);
            }
        }
    }
}

void CgenClassTable::build_all_tables() {
    // 按继承顺序构建表（BFS）
    std::vector<CgenNode*> queue;
    queue.push_back(root);
    
    for (size_t i = 0; i < queue.size(); i++) {
        CgenNode* node = queue[i];
        node->build_attrib_table();
        node->build_dispatch_table();
        
        // 添加子类（实际实现中需要获取children）
    }
}

//--------------------------------------------------------------
// 常量管理
//--------------------------------------------------------------
int CgenClassTable::get_or_create_int_const(int val) {
    auto it = int_table.find(val);
    if (it != int_table.end()) {
        return it->second;
    }
    int idx = next_int_const++;
    int_table[val] = idx;
    return idx;
}

int CgenClassTable::get_or_create_string_const(const string& str) {
    auto it = string_table.find(str);
    if (it != string_table.end()) {
        return it->second;
    }
    int idx = next_str_const++;
    string_table[str] = idx;
    return idx;
}

//--------------------------------------------------------------
// 主代码生成入口
//--------------------------------------------------------------
void CgenClassTable::code(ostream& s) {
    // 数据段
    emit_data(s);
    emit_align(2, s);
    
    // 全局标签
    emit_global("class_nameTab", s);
    emit_global("Main_protObj", s);
    emit_global("Int_protObj", s);
    emit_global("String_protObj", s);
    emit_global("bool_const0", s);
    emit_global("bool_const1", s);
    emit_global("_int_tag", s);
    emit_global("_bool_tag", s);
    emit_global("_string_tag", s);
    s << endl;
    
    // 类标签
    s << "_int_tag:" << endl;
    emit_word(lookup(Int)->get_tag(), s);
    s << "_bool_tag:" << endl;
    emit_word(lookup(Bool)->get_tag(), s);
    s << "_string_tag:" << endl;
    emit_word(lookup(Str)->get_tag(), s);
    s << endl;
    
    // 常量
    code_constants(s);
    
    // 类名表
    code_class_name_table(s);
    
    // 类对象表
    code_class_obj_table(s);
    
    // 分发表
    code_dispatch_tables(s);
    
    // 原型对象
    code_prototype_objects(s);
    
    // 代码段
    emit_text(s);
    
    // 初始化方法
    code_initializers(s);
    
    // 类方法
    code_class_methods(s);
}

void CgenClassTable::code_constants(ostream& s) {
    // Bool 常量
    s << "bool_const0:" << endl;
    emit_word(lookup(Bool)->get_tag(), s);
    emit_word(4, s);
    emit_word("Bool_dispTab", s);
    emit_word(0, s);
    
    s << "bool_const1:" << endl;
    emit_word(lookup(Bool)->get_tag(), s);
    emit_word(4, s);
    emit_word("Bool_dispTab", s);
    emit_word(1, s);
    
    // Int 常量 0
    s << "int_const0:" << endl;
    emit_word(lookup(Int)->get_tag(), s);
    emit_word(4, s);
    emit_word("Int_dispTab", s);
    emit_word(0, s);
    
    // String 常量 (空串)
    s << "str_const0:" << endl;
    emit_word(lookup(Str)->get_tag(), s);
    emit_word(5, s);
    emit_word("String_dispTab", s);
    emit_word("int_const0", s);
    emit_asciiz("", s);
    emit_align(2, s);
    
    s << endl;
}

void CgenClassTable::code_class_name_table(ostream& s) {
    s << CLASSNAMETAB << ":" << endl;
    for (CgenNode* node : class_list) {
        // 需要创建类名字符串常量
        s << "\t.word\tstr_" << node->get_name() << "_name" << endl;
    }
    s << endl;
}

void CgenClassTable::code_class_obj_table(ostream& s) {
    s << CLASSOBJTAB << ":" << endl;
    for (CgenNode* node : class_list) {
        s << "\t.word\t" << node->get_name() << PROTOBJ_SUFFIX << endl;
        s << "\t.word\t" << node->get_name() << CLASSINIT_SUFFIX << endl;
    }
    s << endl;
}

void CgenClassTable::code_dispatch_tables(ostream& s) {
    for (CgenNode* node : class_list) {
        node->code_dispatch_table(s);
    }
    s << endl;
}

void CgenClassTable::code_prototype_objects(ostream& s) {
    for (CgenNode* node : class_list) {
        node->code_protobj(s, *this);
    }
    s << endl;
}

void CgenClassTable::code_initializers(ostream& s) {
    Environment env;
    env.class_table = this;
    
    for (CgenNode* node : class_list) {
        env.class_node = node;
        node->code_init(s, env);
    }
}

void CgenClassTable::code_class_methods(ostream& s) {
    Environment env;
    env.class_table = this;
    
    for (CgenNode* node : class_list) {
        env.class_node = node;
        node->code_methods(s, env);
    }
}

//==============================================================
// 表达式代码生成实现
//==============================================================

//--------------------------------------------------------------
// 常量表达式
//--------------------------------------------------------------
void int_const_class::code(ostream& s, Environment& env) {
    int idx = env.class_table->get_or_create_int_const(value);
    emit_load_int(ACC, idx, s);
}

void string_const_class::code(ostream& s, Environment& env) {
    int idx = env.class_table->get_or_create_string_const(value);
    emit_load_string(ACC, idx, s);
}

void bool_const_class::code(ostream& s, Environment& env) {
    emit_load_bool(ACC, value, s);
}

//--------------------------------------------------------------
// 对象引用
//--------------------------------------------------------------
void object_class::code(ostream& s, Environment& env) {
    if (name == self) {
        // self 对象
        emit_move(ACC, SELF, s);
    } else {
        // 检查 let 变量
        int var_offset = env.lookup_var(name);
        if (var_offset >= 0) {
            emit_load(ACC, var_offset, SP, s);
            return;
        }
        
        // 检查方法参数
        int param_offset = env.lookup_param(name);
        if (param_offset >= 0) {
            emit_load(ACC, param_offset, FP, s);
            return;
        }
        
        // 检查类属性
        int attrib_offset = env.lookup_attrib(name);
        if (attrib_offset >= 0) {
            emit_load(ACC, attrib_offset, SELF, s);
            return;
        }
    }
}

//--------------------------------------------------------------
// 赋值表达式
//--------------------------------------------------------------
void assign_class::code(ostream& s, Environment& env) {
    // 计算右值
    expr->code(s, env);
    
    // 确定存储位置
    int var_offset = env.lookup_var(name);
    if (var_offset >= 0) {
        emit_store(ACC, var_offset, SP, s);
        return;
    }
    
    int param_offset = env.lookup_param(name);
    if (param_offset >= 0) {
        emit_store(ACC, param_offset, FP, s);
        return;
    }
    
    int attrib_offset = env.lookup_attrib(name);
    if (attrib_offset >= 0) {
        emit_store(ACC, attrib_offset, SELF, s);
        return;
    }
}

//--------------------------------------------------------------
// 算术运算
//--------------------------------------------------------------
void plus_class::code(ostream& s, Environment& env) {
    // 计算 e1
    e1->code(s, env);
    emit_push(ACC, s);
    
    // 计算 e2
    e2->code(s, env);
    
    // 复制 e2 的 Int 对象作为结果
    emit_jal("Object.copy", s);
    
    // 恢复 e1
    emit_pop(T1, s);
    
    // 提取整数值
    emit_load(T1, 3, T1, s);  // e1 的值
    emit_load(T2, 3, ACC, s); // e2 的值
    
    // 相加
    emit_add(T1, T1, T2, s);
    
    // 存储结果
    emit_store(T1, 3, ACC, s);
}

void sub_class::code(ostream& s, Environment& env) {
    e1->code(s, env);
    emit_push(ACC, s);
    e2->code(s, env);
    emit_jal("Object.copy", s);
    emit_pop(T1, s);
    emit_load(T1, 3, T1, s);
    emit_load(T2, 3, ACC, s);
    emit_sub(T1, T1, T2, s);
    emit_store(T1, 3, ACC, s);
}

void mul_class::code(ostream& s, Environment& env) {
    e1->code(s, env);
    emit_push(ACC, s);
    e2->code(s, env);
    emit_jal("Object.copy", s);
    emit_pop(T1, s);
    emit_load(T1, 3, T1, s);
    emit_load(T2, 3, ACC, s);
    emit_mul(T1, T1, T2, s);
    emit_store(T1, 3, ACC, s);
}

void divide_class::code(ostream& s, Environment& env) {
    e1->code(s, env);
    emit_push(ACC, s);
    e2->code(s, env);
    emit_jal("Object.copy", s);
    emit_pop(T1, s);
    emit_load(T1, 3, T1, s);
    emit_load(T2, 3, ACC, s);
    emit_div(T1, T1, T2, s);
    emit_store(T1, 3, ACC, s);
}

void neg_class::code(ostream& s, Environment& env) {
    e1->code(s, env);
    emit_jal("Object.copy", s);
    emit_load(T1, 3, ACC, s);
    emit_neg(T1, T1, s);
    emit_store(T1, 3, ACC, s);
}

//--------------------------------------------------------------
// 比较运算
//--------------------------------------------------------------
void lt_class::code(ostream& s, Environment& env) {
    e1->code(s, env);
    emit_push(ACC, s);
    e2->code(s, env);
    emit_pop(T1, s);
    
    emit_load(T1, 3, T1, s);
    emit_load(T2, 3, ACC, s);
    
    int label_true = env.class_table->get_new_label();
    int label_end = env.class_table->get_new_label();
    
    emit_blt(T1, T2, "label" + std::to_string(label_true), s);
    emit_load_bool(ACC, false, s);
    emit_jump("label" + std::to_string(label_end), s);
    emit_label_def("label" + std::to_string(label_true), s);
    emit_load_bool(ACC, true, s);
    emit_label_def("label" + std::to_string(label_end), s);
}

void leq_class::code(ostream& s, Environment& env) {
    e1->code(s, env);
    emit_push(ACC, s);
    e2->code(s, env);
    emit_pop(T1, s);
    
    emit_load(T1, 3, T1, s);
    emit_load(T2, 3, ACC, s);
    
    int label_true = env.class_table->get_new_label();
    int label_end = env.class_table->get_new_label();
    
    emit_ble(T1, T2, "label" + std::to_string(label_true), s);
    emit_load_bool(ACC, false, s);
    emit_jump("label" + std::to_string(label_end), s);
    emit_label_def("label" + std::to_string(label_true), s);
    emit_load_bool(ACC, true, s);
    emit_label_def("label" + std::to_string(label_end), s);
}

void eq_class::code(ostream& s, Environment& env) {
    e1->code(s, env);
    emit_push(ACC, s);
    e2->code(s, env);
    emit_move(T2, ACC, s);
    emit_pop(T1, s);
    
    int label_true = env.class_table->get_new_label();
    int label_end = env.class_table->get_new_label();
    
    // 指针相等检查
    emit_beq(T1, T2, "label" + std::to_string(label_true), s);
    
    // 调用运行时比较函数
    emit_load_bool(ACC, true, s);
    emit_load_bool(A1, false, s);
    emit_jal("equality_test", s);
    emit_jump("label" + std::to_string(label_end), s);
    
    emit_label_def("label" + std::to_string(label_true), s);
    emit_load_bool(ACC, true, s);
    emit_label_def("label" + std::to_string(label_end), s);
}

void comp_class::code(ostream& s, Environment& env) {
    e1->code(s, env);
    emit_load(T1, 3, ACC, s);
    
    int label_true = env.class_table->get_new_label();
    int label_end = env.class_table->get_new_label();
    
    emit_beqz(T1, "label" + std::to_string(label_true), s);
    emit_load_bool(ACC, false, s);
    emit_jump("label" + std::to_string(label_end), s);
    emit_label_def("label" + std::to_string(label_true), s);
    emit_load_bool(ACC, true, s);
    emit_label_def("label" + std::to_string(label_end), s);
}

//--------------------------------------------------------------
// new 表达式
//--------------------------------------------------------------
void new__class::code(ostream& s, Environment& env) {
    if (type_name == SELF_TYPE) {
        // 动态类型创建
        emit_load_address(T1, CLASSOBJTAB, s);
        emit_load(T2, 0, SELF, s);  // 获取类标签
        emit_sll(T2, T2, 3, s);     // * 8
        emit_addu(T1, T1, T2, s);
        emit_load(ACC, 0, T1, s);   // 原型对象
        emit_jal("Object.copy", s);
        emit_load(T1, 1, T1, s);    // 初始化方法
        emit_jalr(T1, s);
    } else {
        // 静态类型创建
        emit_load_address(ACC, string(type_name) + PROTOBJ_SUFFIX, s);
        emit_jal("Object.copy", s);
        emit_jal(string(type_name) + CLASSINIT_SUFFIX, s);
    }
}

// 辅助函数: 逻辑左移
inline void emit_sll(const char* dest, const char* src, int amt, ostream& s) {
    s << "\tsll\t" << dest << " " << src << " " << amt << endl;
}

//--------------------------------------------------------------
// isvoid 表达式
//--------------------------------------------------------------
void isvoid_class::code(ostream& s, Environment& env) {
    e1->code(s, env);
    
    int label_true = env.class_table->get_new_label();
    int label_end = env.class_table->get_new_label();
    
    emit_beqz(ACC, "label" + std::to_string(label_true), s);
    emit_load_bool(ACC, false, s);
    emit_jump("label" + std::to_string(label_end), s);
    emit_label_def("label" + std::to_string(label_true), s);
    emit_load_bool(ACC, true, s);
    emit_label_def("label" + std::to_string(label_end), s);
}

//--------------------------------------------------------------
// 条件表达式
//--------------------------------------------------------------
void cond_class::code(ostream& s, Environment& env) {
    int label_else = env.class_table->get_new_label();
    int label_end = env.class_table->get_new_label();
    
    // 计算条件
    pred->code(s, env);
    emit_load(T1, 3, ACC, s);
    emit_beqz(T1, "label" + std::to_string(label_else), s);
    
    // then 分支
    then_exp->code(s, env);
    emit_jump("label" + std::to_string(label_end), s);
    
    // else 分支
    emit_label_def("label" + std::to_string(label_else), s);
    else_exp->code(s, env);
    
    emit_label_def("label" + std::to_string(label_end), s);
}

//--------------------------------------------------------------
// 循环表达式
//--------------------------------------------------------------
void loop_class::code(ostream& s, Environment& env) {
    int label_start = env.class_table->get_new_label();
    int label_end = env.class_table->get_new_label();
    
    emit_label_def("label" + std::to_string(label_start), s);
    
    // 计算条件
    pred->code(s, env);
    emit_load(T1, 3, ACC, s);
    emit_beqz(T1, "label" + std::to_string(label_end), s);
    
    // 循环体
    body->code(s, env);
    emit_jump("label" + std::to_string(label_start), s);
    
    emit_label_def("label" + std::to_string(label_end), s);
    
    // while 返回 void
    emit_load_imm(ACC, 0, s);
}

//--------------------------------------------------------------
// 块表达式
//--------------------------------------------------------------
void block_class::code(ostream& s, Environment& env) {
    for (Expression expr : body) {
        expr->code(s, env);
    }
}

//--------------------------------------------------------------
// let 表达式
//--------------------------------------------------------------
void let_class::code(ostream& s, Environment& env) {
    // 计算初始化表达式
    if (init) {
        init->code(s, env);
    } else {
        // 默认值
        if (type_decl == Int) {
            emit_load_int(ACC, 0, s);
        } else if (type_decl == Bool) {
            emit_load_bool(ACC, false, s);
        } else if (type_decl == Str) {
            emit_load_string(ACC, 0, s);
        } else {
            emit_load_imm(ACC, 0, s);
        }
    }
    
    // 压栈保存
    emit_push(ACC, s);
    
    // 绑定变量
    int offset = env.add_var(identifier);
    
    // 计算 body
    body->code(s, env);
    
    // 解绑变量
    env.remove_var(identifier);
    
    // 恢复栈
    emit_pop(s);
}

//--------------------------------------------------------------
// case 表达式
//--------------------------------------------------------------
void typcase_class::code(ostream& s, Environment& env) {
    // 计算表达式
    expr->code(s, env);
    
    // 检查 void
    int label_abort = env.class_table->get_new_label();
    emit_beqz(ACC, "label" + std::to_string(label_abort), s);
    
    // 保存表达式结果
    emit_push(ACC, s);
    
    // 获取对象标签
    emit_load(T1, 0, ACC, s);
    
    int label_end = env.class_table->get_new_label();
    
    // 按类标签从大到小排序分支（确保子类优先匹配）
    vector<Case> sorted_cases = cases;
    std::sort(sorted_cases.begin(), sorted_cases.end(),
        [&env](Case a, Case b) {
            CgenNode* node_a = env.class_table->lookup(a->type_decl);
            CgenNode* node_b = env.class_table->lookup(b->type_decl);
            return node_a->get_tag() > node_b->get_tag();
        });
    
    for (Case branch : sorted_cases) {
        int label_next = env.class_table->get_new_label();
        CgenNode* branch_node = env.class_table->lookup(branch->type_decl);
        int branch_tag = branch_node->get_tag();
        
        // 类型检查：tag >= branch_tag
        emit_load_imm(T2, branch_tag, s);
        emit_blt(T1, T2, "label" + std::to_string(label_next), s);
        
        // 绑定变量
        emit_load(ACC, 0, SP, s);
        emit_push(ACC, s);
        int offset = env.add_var(branch->name);
        
        // 执行分支体
        branch->expr->code(s, env);
        
        // 解绑
        env.remove_var(branch->name);
        emit_pop(s);
        
        emit_jump("label" + std::to_string(label_end), s);
        emit_label_def("label" + std::to_string(label_next), s);
    }
    
    // 没有匹配的分支 - 运行时错误
    emit_jal("_case_abort", s);
    
    emit_label_def("label" + std::to_string(label_abort), s);
    emit_jal("_case_abort2", s);
    
    emit_label_def("label" + std::to_string(label_end), s);
    emit_pop(s);  // 弹出保存的表达式
}

//--------------------------------------------------------------
// 方法调用
//--------------------------------------------------------------
void dispatch_class::code(ostream& s, Environment& env) {
    // 从右到左压入参数
    for (int i = actual.size() - 1; i >= 0; i--) {
        actual[i]->code(s, env);
        emit_push(ACC, s);
    }
    
    // 计算调用对象
    expr->code(s, env);
    
    // 检查 void
    int label_ok = env.class_table->get_new_label();
    emit_bne(ACC, ZERO, "label" + std::to_string(label_ok), s);
    
    // void 分发 - 运行时错误
    emit_load_address(ACC, "_filename_placeholder", s);  // 文件名
    emit_load_imm(T1, 0, s);  // 行号
    emit_jal("_dispatch_abort", s);
    
    emit_label_def("label" + std::to_string(label_ok), s);
    
    // 加载分发表
    emit_load(T1, 2, ACC, s);
    
    // 获取方法偏移量
    CgenNode* type_node = env.class_table->lookup(expr->type);
    if (expr->type == SELF_TYPE) {
        type_node = env.class_node;
    }
    int method_idx = type_node->get_method_index(name);
    
    // 调用方法
    emit_load(T1, method_idx, T1, s);
    emit_jalr(T1, s);
}

//--------------------------------------------------------------
// 静态方法调用
//--------------------------------------------------------------
void static_dispatch_class::code(ostream& s, Environment& env) {
    // 从右到左压入参数
    for (int i = actual.size() - 1; i >= 0; i--) {
        actual[i]->code(s, env);
        emit_push(ACC, s);
    }
    
    // 计算调用对象
    expr->code(s, env);
    
    // 检查 void
    int label_ok = env.class_table->get_new_label();
    emit_bne(ACC, ZERO, "label" + std::to_string(label_ok), s);
    emit_jal("_dispatch_abort", s);
    
    emit_label_def("label" + std::to_string(label_ok), s);
    
    // 使用指定类型的分发表
    emit_load_address(T1, string(type_name) + DISPTAB_SUFFIX, s);
    
    CgenNode* type_node = env.class_table->lookup(type_name);
    int method_idx = type_node->get_method_index(name);
    
    emit_load(T1, method_idx, T1, s);
    emit_jalr(T1, s);
}

//--------------------------------------------------------------
// 无操作表达式
//--------------------------------------------------------------
void no_expr_class::code(ostream& s, Environment& env) {
    emit_load_imm(ACC, 0, s);
}

//==============================================================
// 主函数
//==============================================================
void program_class::cgen(ostream& s) {
    CgenClassTable codegen_classtable(classes);
    codegen_classtable.code(s);
}