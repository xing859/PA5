//**************************************************************
// emit.h - MIPS 汇编指令发射辅助函数
//**************************************************************

#ifndef EMIT_H
#define EMIT_H

#include <iostream>
#include <string>

using std::ostream;
using std::string;
using std::endl;

// 寄存器定义
#define ZERO "$zero"    // 常量0
#define ACC  "$a0"      // 累加器，存储表达式结果
#define A1   "$a1"      // 辅助寄存器
#define SELF "$s0"      // self指针
#define T1   "$t1"      // 临时寄存器
#define T2   "$t2"
#define T3   "$t3"
#define SP   "$sp"      // 栈指针
#define FP   "$fp"      // 帧指针
#define RA   "$ra"      // 返回地址

// 常量定义
#define WORD_SIZE        4
#define LOG_WORD_SIZE    2
#define DEFAULT_OBJFIELDS 3   // 标签、大小、分发表指针

// 后缀定义
#define CLASSINIT_SUFFIX "_init"
#define PROTOBJ_SUFFIX   "_protObj"
#define DISPTAB_SUFFIX   "_dispTab"
#define METHOD_SEP       "."
#define LABEL_SUFFIX     ":"

// 全局表名
#define CLASSNAMETAB     "class_nameTab"
#define CLASSOBJTAB      "class_objTab"
#define INTTAG           "_int_tag"
#define BOOLTAG          "_bool_tag"
#define STRINGTAG        "_string_tag"

//--------------------------------------------------------------
// 汇编指令发射函数
//--------------------------------------------------------------

// 发射标签
inline void emit_label_def(const string& label, ostream& s) {
    s << label << ":" << endl;
}

// 加载立即数
inline void emit_load_imm(const char* dest, int val, ostream& s) {
    s << "\tli\t" << dest << " " << val << endl;
}

// 加载地址
inline void emit_load_address(const char* dest, const string& addr, ostream& s) {
    s << "\tla\t" << dest << " " << addr << endl;
}

// 从内存加载 (偏移量以字为单位)
inline void emit_load(const char* dest, int offset, const char* src, ostream& s) {
    s << "\tlw\t" << dest << " " << (offset * WORD_SIZE) << "(" << src << ")" << endl;
}

// 存储到内存
inline void emit_store(const char* src, int offset, const char* dest, ostream& s) {
    s << "\tsw\t" << src << " " << (offset * WORD_SIZE) << "(" << dest << ")" << endl;
}

// 加载布尔值
inline void emit_load_bool(const char* dest, bool val, ostream& s) {
    s << "\tla\t" << dest << " bool_const" << (val ? 1 : 0) << endl;
}

// 加载字符串常量
inline void emit_load_string(const char* dest, int idx, ostream& s) {
    s << "\tla\t" << dest << " str_const" << idx << endl;
}

// 加载整数常量
inline void emit_load_int(const char* dest, int idx, ostream& s) {
    s << "\tla\t" << dest << " int_const" << idx << endl;
}

// 寄存器移动
inline void emit_move(const char* dest, const char* src, ostream& s) {
    s << "\tmove\t" << dest << " " << src << endl;
}

// 取反
inline void emit_neg(const char* dest, const char* src, ostream& s) {
    s << "\tneg\t" << dest << " " << src << endl;
}

// 算术指令
inline void emit_add(const char* dest, const char* src1, const char* src2, ostream& s) {
    s << "\tadd\t" << dest << " " << src1 << " " << src2 << endl;
}

inline void emit_addu(const char* dest, const char* src1, const char* src2, ostream& s) {
    s << "\taddu\t" << dest << " " << src1 << " " << src2 << endl;
}

inline void emit_addiu(const char* dest, const char* src, int imm, ostream& s) {
    s << "\taddiu\t" << dest << " " << src << " " << imm << endl;
}

inline void emit_sub(const char* dest, const char* src1, const char* src2, ostream& s) {
    s << "\tsub\t" << dest << " " << src1 << " " << src2 << endl;
}

inline void emit_mul(const char* dest, const char* src1, const char* src2, ostream& s) {
    s << "\tmul\t" << dest << " " << src1 << " " << src2 << endl;
}

inline void emit_div(const char* dest, const char* src1, const char* src2, ostream& s) {
    s << "\tdiv\t" << dest << " " << src1 << " " << src2 << endl;
}

// 逻辑指令
inline void emit_and(const char* dest, const char* src1, const char* src2, ostream& s) {
    s << "\tand\t" << dest << " " << src1 << " " << src2 << endl;
}

inline void emit_or(const char* dest, const char* src1, const char* src2, ostream& s) {
    s << "\tor\t" << dest << " " << src1 << " " << src2 << endl;
}

inline void emit_xor(const char* dest, const char* src1, const char* src2, ostream& s) {
    s << "\txor\t" << dest << " " << src1 << " " << src2 << endl;
}

inline void emit_not(const char* dest, const char* src, ostream& s) {
    s << "\tnot\t" << dest << " " << src << endl;
}

// 比较指令
inline void emit_slt(const char* dest, const char* src1, const char* src2, ostream& s) {
    s << "\tslt\t" << dest << " " << src1 << " " << src2 << endl;
}

inline void emit_slti(const char* dest, const char* src, int imm, ostream& s) {
    s << "\tslti\t" << dest << " " << src << " " << imm << endl;
}

// 分支指令
inline void emit_beq(const char* src1, const char* src2, const string& label, ostream& s) {
    s << "\tbeq\t" << src1 << " " << src2 << " " << label << endl;
}

inline void emit_bne(const char* src1, const char* src2, const string& label, ostream& s) {
    s << "\tbne\t" << src1 << " " << src2 << " " << label << endl;
}

inline void emit_blt(const char* src1, const char* src2, const string& label, ostream& s) {
    s << "\tblt\t" << src1 << " " << src2 << " " << label << endl;
}

inline void emit_ble(const char* src1, const char* src2, const string& label, ostream& s) {
    s << "\tble\t" << src1 << " " << src2 << " " << label << endl;
}

inline void emit_bgt(const char* src1, const char* src2, const string& label, ostream& s) {
    s << "\tbgt\t" << src1 << " " << src2 << " " << label << endl;
}

inline void emit_bge(const char* src1, const char* src2, const string& label, ostream& s) {
    s << "\tbge\t" << src1 << " " << src2 << " " << label << endl;
}

inline void emit_beqz(const char* src, const string& label, ostream& s) {
    s << "\tbeqz\t" << src << " " << label << endl;
}

inline void emit_bgez(const char* src, const string& label, ostream& s) {
    s << "\tbgez\t" << src << " " << label << endl;
}

// 跳转指令
inline void emit_jump(const string& label, ostream& s) {
    s << "\tj\t" << label << endl;
}

inline void emit_jal(const string& label, ostream& s) {
    s << "\tjal\t" << label << endl;
}

inline void emit_jalr(const char* reg, ostream& s) {
    s << "\tjalr\t" << reg << endl;
}

inline void emit_return(ostream& s) {
    s << "\tjr\t" << RA << endl;
}

// 栈操作
inline void emit_push(const char* reg, ostream& s) {
    emit_addiu(SP, SP, -WORD_SIZE, s);
    emit_store(reg, 0, SP, s);
}

inline void emit_pop(const char* reg, ostream& s) {
    emit_load(reg, 0, SP, s);
    emit_addiu(SP, SP, WORD_SIZE, s);
}

inline void emit_pop(ostream& s) {
    emit_addiu(SP, SP, WORD_SIZE, s);
}

// 系统调用
inline void emit_syscall(ostream& s) {
    s << "\tsyscall" << endl;
}

// 数据定义指令
inline void emit_word(int val, ostream& s) {
    s << "\t.word\t" << val << endl;
}

inline void emit_word(const string& label, ostream& s) {
    s << "\t.word\t" << label << endl;
}

inline void emit_ascii(const string& str, ostream& s) {
    s << "\t.ascii\t\"" << str << "\"" << endl;
}

inline void emit_asciiz(const string& str, ostream& s) {
    s << "\t.asciiz\t\"" << str << "\"" << endl;
}

inline void emit_align(int n, ostream& s) {
    s << "\t.align\t" << n << endl;
}

inline void emit_global(const string& label, ostream& s) {
    s << "\t.globl\t" << label << endl;
}

inline void emit_data(ostream& s) {
    s << "\t.data" << endl;
}

inline void emit_text(ostream& s) {
    s << "\t.text" << endl;
}

#endif // EMIT_H