//**************************************************************
// cgen_main.cc - COOL 代码生成器主程序
//**************************************************************

#include <iostream>
#include <fstream>
#include <cstdlib>
#include <cstring>
#include "cgen.h"

using namespace std;

// 全局变量
char *curr_filename = nullptr;  // 当前处理的文件名
int omerrs = 0;                 // 错误计数
bool cgen_debug = false;        // 调试模式标志

// 函数声明
void usage(const char *program);
Program parse_file(const char *filename);
void print_version();

//--------------------------------------------------------------
// 打印使用说明
//--------------------------------------------------------------
void usage(const char *program) {
    cerr << "Usage: " << program << " [options] <source.cl>" << endl;
    cerr << "Options:" << endl;
    cerr << "  -o <file>    输出到指定文件 (默认: stdout)" << endl;
    cerr << "  -d           启用调试模式" << endl;
    cerr << "  -v           显示版本信息" << endl;
    cerr << "  -h           显示此帮助信息" << endl;
    exit(1);
}

//--------------------------------------------------------------
// 打印版本信息
//--------------------------------------------------------------
void print_version() {
    cout << "COOL Code Generator v1.0" << endl;
    cout << "Target: MIPS32 Assembly" << endl;
    cout << "Build: " << __DATE__ << " " << __TIME__ << endl;
    exit(0);
}

//--------------------------------------------------------------
// 简化的 AST 构建（实际项目中应从 parser 获取）
// 这里提供一个示例程序用于测试
//--------------------------------------------------------------
Program build_sample_program() {
    // 创建一个简单的示例程序：
    // class Main inherits IO {
    //     main(): Object {
    //         out_string("Hello, World!\n")
    //     };
    // };
    
    Classes classes;
    
    // Main 类的 main 方法
    // 方法体：out_string("Hello, World!\n")
    Expression hello_str = new string_const_class("Hello, World!\\n");
    vector<Expression> args;
    args.push_back(hello_str);
    
    Expression self_expr = new object_class("self");
    Expression dispatch = new dispatch_class(self_expr, "out_string", args);
    
    Formals no_formals;
    Feature main_method = new method_class("main", no_formals, "Object", dispatch);
    
    Features main_features;
    main_features.push_back(main_method);
    
    Class_ main_class = new Class__class("Main", "IO", main_features, "test.cl");
    classes.push_back(main_class);
    
    return new program_class(classes);
}

//--------------------------------------------------------------
// 从文件读取并解析 COOL 程序
// 注意：完整实现需要集成 lexer 和 parser
//--------------------------------------------------------------
Program parse_file(const char *filename) {
    // 检查文件是否存在
    ifstream file(filename);
    if (!file.good()) {
        cerr << "Error: Cannot open file '" << filename << "'" << endl;
        exit(1);
    }
    file.close();
    
    // 在实际项目中，这里应该调用词法分析器和语法分析器
    // 返回带有类型标注的 AST
    // 
    // 示例代码：
    // Lexer lexer(filename);
    // Parser parser(lexer);
    // Program ast = parser.parse();
    // SemanticAnalyzer semant;
    // semant.analyze(ast);
    // return ast;
    
    // 这里使用示例程序代替
    cerr << "Warning: Using sample program (parser not integrated)" << endl;
    return build_sample_program();
}

//--------------------------------------------------------------
// 主函数
//--------------------------------------------------------------
int main(int argc, char *argv[]) {
    char *input_file = nullptr;
    char *output_file = nullptr;
    ostream *output = &cout;
    ofstream file_output;
    
    // 解析命令行参数
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            usage(argv[0]);
        }
        else if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--version") == 0) {
            print_version();
        }
        else if (strcmp(argv[i], "-d") == 0 || strcmp(argv[i], "--debug") == 0) {
            cgen_debug = true;
        }
        else if (strcmp(argv[i], "-o") == 0) {
            if (i + 1 < argc) {
                output_file = argv[++i];
            } else {
                cerr << "Error: -o requires an argument" << endl;
                usage(argv[0]);
            }
        }
        else if (argv[i][0] == '-') {
            cerr << "Error: Unknown option '" << argv[i] << "'" << endl;
            usage(argv[0]);
        }
        else {
            if (input_file != nullptr) {
                cerr << "Error: Multiple input files specified" << endl;
                usage(argv[0]);
            }
            input_file = argv[i];
        }
    }
    
    // 检查是否指定了输入文件
    if (input_file == nullptr) {
        cerr << "Error: No input file specified" << endl;
        usage(argv[0]);
    }
    
    // 设置输出流
    if (output_file != nullptr) {
        file_output.open(output_file);
        if (!file_output.good()) {
            cerr << "Error: Cannot open output file '" << output_file << "'" << endl;
            exit(1);
        }
        output = &file_output;
    }
    
    curr_filename = input_file;
    
    // 调试信息
    if (cgen_debug) {
        cerr << "Debug mode enabled" << endl;
        cerr << "Input file: " << input_file << endl;
        if (output_file) {
            cerr << "Output file: " << output_file << endl;
        }
    }
    
    // 解析输入文件
    if (cgen_debug) {
        cerr << "Parsing input file..." << endl;
    }
    Program ast = parse_file(input_file);
    
    if (ast == nullptr) {
        cerr << "Error: Failed to parse input file" << endl;
        exit(1);
    }
    
    // 生成代码
    if (cgen_debug) {
        cerr << "Generating code..." << endl;
    }
    
    // 输出文件头注释
    *output << "# -*- MIPS Assembly -*-" << endl;
    *output << "# Generated by COOL Code Generator" << endl;
    *output << "# Source: " << input_file << endl;
    *output << "#" << endl;
    *output << endl;
    
    // 调用代码生成
    ast->cgen(*output);
    
    // 关闭输出文件
    if (file_output.is_open()) {
        file_output.close();
    }
    
    if (cgen_debug) {
        cerr << "Code generation completed successfully" << endl;
    }
    
    return 0;
}

//--------------------------------------------------------------
// 错误处理辅助函数
//--------------------------------------------------------------
void fatal_error(const char *msg) {
    cerr << "Fatal error: " << msg << endl;
    exit(1);
}

void semantic_error(const char *msg) {
    cerr << curr_filename << ": " << msg << endl;
    omerrs++;
}

void runtime_error_code(ostream &s, const char *error_type) {
    // 生成运行时错误处理代码
    s << "\tla\t$a0, " << error_type << "_error_msg" << endl;
    s << "\tli\t$v0, 4" << endl;
    s << "\tsyscall" << endl;
    s << "\tli\t$v0, 10" << endl;
    s << "\tsyscall" << endl;
}