# COOL 语言代码生成器

> 将 COOL (Classroom Object-Oriented Language) 程序编译为 MIPS 汇编代码的代码生成器

[![Language](https://img.shields.io/badge/Language-C++11-blue.svg)]()
[![Target](https://img.shields.io/badge/Target-MIPS32-green.svg)]()
[![License](https://img.shields.io/badge/License-Educational-yellow.svg)]()

---

## 📋 目录

- [项目简介](#项目简介)
- [功能特性](#功能特性)
- [目录结构](#目录结构)
- [环境要求](#环境要求)
- [编译与安装](#编译与安装)
- [使用方法](#使用方法)
- [技术实现](#技术实现)
- [测试用例](#测试用例)
- [示例](#示例)
- [常见问题](#常见问题)
- [参考资料](#参考资料)
- [作者信息](#作者信息)

---

## 项目简介

本项目实现了 COOL 语言编译器的**代码生成阶段**，是编译器后端的核心组件。代码生成器接收经过词法分析、语法分析和语义分析后的抽象语法树（AST），将其转换为可在 MIPS 处理器上执行的汇编代码。

### 什么是 COOL 语言？

COOL (Classroom Object-Oriented Language) 是斯坦福大学为编译原理课程设计的教学语言，具有以下特点：

- **面向对象**：支持类、继承、动态分发
- **强类型**：静态类型检查，运行时类型识别
- **表达式语言**：每个语句都是表达式，都有返回值
- **自动内存管理**：支持垃圾回收

---

## 功能特性

### ✅ 已实现功能

| 类别 | 功能 | 状态 |
|------|------|------|
| **基础类型** | Int, Bool, String, Object, IO | ✅ |
| **类定义** | 类声明、属性、方法 | ✅ |
| **继承** | 单继承、属性继承、方法继承 | ✅ |
| **方法重写** | 子类覆盖父类方法 | ✅ |
| **动态分发** | 根据运行时类型调用方法 | ✅ |
| **静态分发** | 指定父类方法调用 (@) | ✅ |
| **算术运算** | +, -, *, / | ✅ |
| **比较运算** | <, <=, = | ✅ |
| **逻辑运算** | not, 取反(~) | ✅ |
| **条件表达式** | if-then-else-fi | ✅ |
| **循环表达式** | while-loop-pool | ✅ |
| **块表达式** | { expr1; expr2; ... } | ✅ |
| **Let 表达式** | let-in 局部变量绑定 | ✅ |
| **Case 表达式** | case-of-esac 类型分支 | ✅ |
| **New 表达式** | 对象创建 | ✅ |
| **Isvoid 表达式** | 空值检查 | ✅ |
| **运行时检查** | void 分发、case 无匹配 | ✅ |

### 运行时支持

- 对象创建与初始化
- 虚函数表（分发表）
- 垃圾回收兼容的对象布局
- 运行时类型识别（RTTI）

---

## 目录结构

```
cool-codegen/
│
├── README.md              # 项目说明文档（本文件）
├── Makefile               # 构建脚本
│
├── emit.h                 # MIPS 指令发射辅助函数
├── cgen.h                 # 代码生成器类定义头文件
├── cgen.cc                # 代码生成器核心实现
├── cgen_main.cc           # 主程序入口
│
├── tests/                 # 测试用例目录
│   ├── hello.cl           # Hello World 测试
│   ├── arith.cl           # 算术运算测试
│   ├── control.cl         # 控制流测试
│   ├── inherit.cl         # 继承测试
│   ├── dispatch.cl        # 方法分发测试
│   ├── let.cl             # Let 表达式测试
│   ├── case.cl            # Case 表达式测试
│   ├── fib.cl             # 斐波那契数列测试
│   └── new_isvoid.cl      # New/Isvoid 测试
│
└── output/                # 生成的汇编文件目录（自动创建）
```

---

## 环境要求

### 必需软件

| 软件 | 版本要求 | 用途 |
|------|----------|------|
| g++ | 9.0+ | C++ 编译器（需支持 C++11） |
| Make | 3.8+ | 构建工具 |
| SPIM | 8.0+ | MIPS 模拟器（运行生成的代码） |

### 操作系统

- Linux (Ubuntu 18.04+, CentOS 7+)
- macOS (10.14+)
- Windows (需要 WSL 或 MinGW)

### 安装依赖

**Ubuntu/Debian:**
```bash
sudo apt-get update
sudo apt-get install g++ make spim
```

**macOS (Homebrew):**
```bash
brew install gcc make
# SPIM 需要从源码编译或下载预编译版本
```

**验证安装:**
```bash
g++ --version
make --version
spim -version
```

---

## 编译与安装

### 快速开始

```bash
# 1. 项目
cd cool-codegen

# 2. 编译
make

# 3. 验证
./cgen --version
```

### 编译选项

```bash
# 标准编译
make

# 调试模式编译（包含调试符号）
make debug

# 清理编译产物
make clean

# 重新编译
make rebuild

# 查看帮助
make help
```

### 编译产物

编译成功后会生成以下文件：

```
cgen          # 代码生成器可执行文件
cgen.o        # 目标文件
cgen_main.o   # 目标文件
```

---

## 使用方法

### 基本用法

```bash
# 语法
./cgen [选项] <源文件.cl>

# 示例：编译并输出到标准输出
./cgen input.cl

# 示例：编译并输出到文件
./cgen input.cl > output.s

# 示例：使用 -o 指定输出文件
./cgen -o output.s input.cl
```

### 命令行选项

| 选项 | 说明 |
|------|------|
| `-o <file>` | 指定输出文件 |
| `-d` | 启用调试模式 |
| `-v` | 显示版本信息 |
| `-h` | 显示帮助信息 |

### 运行生成的代码

```bash
# 使用 SPIM 模拟器运行
spim -file output.s

# 或者进入 SPIM 交互模式
spim
(spim) load "output.s"
(spim) run
```

### 完整工作流程

```bash
# 1. 编写 COOL 程序
vim myprogram.cl

# 2. 生成 MIPS 汇编
./cgen myprogram.cl > myprogram.s

# 3. 运行程序
spim -file myprogram.s
```

---

## 技术实现

### 整体架构

```
┌─────────────────────────────────────────────────────────────┐
│                       代码生成器架构                          │
├─────────────────────────────────────────────────────────────┤
│                                                             │
│   ┌──────────────┐                                          │
│   │ 带类型的 AST  │  (来自语义分析阶段)                        │
│   └──────┬───────┘                                          │
│          │                                                  │
│          ▼                                                  │
│   ┌──────────────────────────────────────────────────────┐  │
│   │                  CgenClassTable                       │  │
│   │  • 构建继承图                                          │  │
│   │  • 构建属性表（属性名 → 偏移量）                         │  │
│   │  • 构建分发表（方法名 → 地址）                           │  │
│   └──────────────────────────────────────────────────────┘  │
│          │                                                  │
│          ▼                                                  │
│   ┌──────────────────────────────────────────────────────┐  │
│   │                    代码输出                            │  │
│   │  ┌────────────┐  ┌────────────┐  ┌────────────┐       │  │
│   │  │ .data 段   │  │  全局表     │  │ .text 段   │       │  │
│   │  │ 常量定义    │  │ dispTab    │  │ 初始化方法  │       │  │
│   │  │ 字符串     │  │ protObj    │  │ 类方法     │       │  │
│   │  └────────────┘  └────────────┘  └────────────┘       │  │
│   └──────────────────────────────────────────────────────┘  │
│          │                                                  │
│          ▼                                                  │
│   ┌──────────────┐                                          │
│   │ MIPS 汇编代码 │                                          │
│   └──────────────┘                                          │
│                                                             │
└─────────────────────────────────────────────────────────────┘
```

### 对象内存布局

每个对象在内存中采用统一布局：

```
         偏移量
        ┌───────┬─────────────────────────────────┐
    0   │   →   │ Class Tag (类标签)               │
        ├───────┼─────────────────────────────────┤
    1   │   →   │ Object Size (对象大小，以字为单位) │
        ├───────┼─────────────────────────────────┤
    2   │   →   │ Dispatch Table Pointer (分发表)  │
        ├───────┼─────────────────────────────────┤
    3   │   →   │ 属性 1                           │
        ├───────┼─────────────────────────────────┤
    4   │   →   │ 属性 2                           │
        ├───────┼─────────────────────────────────┤
   ...  │   →   │ ...                             │
        └───────┴─────────────────────────────────┘
```

### 寄存器使用约定

| 寄存器 | 名称 | 用途 | 保存责任 |
|--------|------|------|----------|
| `$a0` | ACC | 累加器，存储表达式结果 | 调用者 |
| `$a1` | - | 辅助寄存器 | 调用者 |
| `$s0` | SELF | self 对象指针 | 被调用者 |
| `$sp` | SP | 栈指针 | - |
| `$fp` | FP | 帧指针 | 被调用者 |
| `$ra` | RA | 返回地址 | 被调用者 |
| `$t1-$t3` | - | 临时寄存器 | 调用者 |

### 栈帧结构

```
                      高地址
                 ┌─────────────────┐
                 │    参数 n       │ ← FP + (n+2)*4
                 ├─────────────────┤
                 │      ...        │
                 ├─────────────────┤
                 │    参数 1       │ ← FP + 3*4
                 ├─────────────────┤
         FP ───► │    旧的 FP      │
                 ├─────────────────┤
                 │    SELF ($s0)   │ ← FP - 4
                 ├─────────────────┤
                 │    RA ($ra)     │ ← FP - 8
                 ├─────────────────┤
                 │   临时变量 1     │
                 ├─────────────────┤
                 │      ...        │
                 ├─────────────────┤
         SP ───► │   临时变量 n     │
                 └─────────────────┘
                      低地址
```

---

## 测试用例

### 运行测试

```bash
# 运行所有测试
make test

# 运行单个测试
make test-hello
make test-arith
make test-fib

# 手动运行特定测试
./cgen tests/hello.cl > output/hello.s
spim -file output/hello.s
```

### 测试用例说明

| 文件 | 测试内容 | 说明 |
|------|----------|------|
| `hello.cl` | 基础 I/O | Hello World 程序 |
| `arith.cl` | 算术运算 | +, -, *, / 运算 |
| `control.cl` | 控制流 | if-else, while 循环 |
| `inherit.cl` | 继承 | 类继承、方法重写 |
| `dispatch.cl` | 方法分发 | 动态/静态分发 |
| `let.cl` | Let 表达式 | 局部变量、作用域 |
| `case.cl` | Case 表达式 | 类型分支匹配 |
| `fib.cl` | 递归 | 斐波那契数列 |
| `new_isvoid.cl` | 对象操作 | new、isvoid |

### 预期输出示例

**hello.cl:**
```
Hello, World!
```

**arith.cl:**
```
a = 10
b = 3
a + b = 13
a - b = 7
a * b = 30
a / b = 3
```

---

## 示例

### 示例 1: Hello World

**输入 (hello.cl):**
```cool
class Main inherits IO {
    main(): Object {
        out_string("Hello, World!\n")
    };
};
```

**生成的汇编 (部分):**
```assembly
    .text
    .globl Main.main

Main.main:
    addiu   $sp, $sp, -12
    sw      $fp, 12($sp)
    sw      $s0, 8($sp)
    sw      $ra, 4($sp)
    addiu   $fp, $sp, 4
    move    $s0, $a0
    
    # out_string("Hello, World!\n")
    la      $a0, str_const0
    addiu   $sp, $sp, -4
    sw      $a0, 0($sp)
    move    $a0, $s0
    lw      $t1, 8($a0)
    lw      $t1, 12($t1)
    jalr    $t1
    
    lw      $fp, 12($sp)
    lw      $s0, 8($sp)
    lw      $ra, 4($sp)
    addiu   $sp, $sp, 16
    jr      $ra
```

### 示例 2: 斐波那契数列

**输入 (fib.cl):**
```cool
class Main inherits IO {
    fib(n: Int): Int {
        if n <= 1 then n
        else fib(n - 1) + fib(n - 2)
        fi
    };
    
    main(): Object {
        {
            out_string("fib(10) = ");
            out_int(fib(10));
            out_string("\n");
        }
    };
};
```

**运行结果:**
```
fib(10) = 55
```

### 示例 3: 继承与多态

**输入 (animal.cl):**
```cool
class Animal {
    speak(): String { "..." };
};

class Dog inherits Animal {
    speak(): String { "Woof!" };
};

class Cat inherits Animal {
    speak(): String { "Meow!" };
};

class Main inherits IO {
    main(): Object {
        let pet: Animal <- new Dog in {
            out_string(pet.speak());  -- 输出 "Woof!" (动态分发)
            out_string("\n");
        }
    };
};
```

---

## 常见问题

### Q1: 编译时出现 "g++: command not found"

**解决方案:**
```bash
# Ubuntu/Debian
sudo apt-get install g++

# macOS
xcode-select --install
```

### Q2: 运行 SPIM 时出现 "spim: command not found"

**解决方案:**
```bash
# Ubuntu/Debian
sudo apt-get install spim

# 或从源码编译
wget https://sourceforge.net/projects/spimsimulator/files/spim.tar.gz
tar -xzf spim.tar.gz
cd spim
make
sudo make install
```

### Q3: 生成的代码运行时出错

**可能原因:**
1. 未正确链接运行时库
2. 对象布局不正确
3. 方法分发表构建错误

**调试方法:**
```bash
# 启用调试模式
./cgen -d input.cl > output.s

# 使用 SPIM 单步调试
spim
(spim) load "output.s"
(spim) step
```

### Q4: 如何添加自定义测试？

1. 在 `tests/` 目录下创建 `.cl` 文件
2. 运行 `make test` 或手动测试：
   ```bash
   ./cgen tests/mytest.cl > output/mytest.s
   spim -file output/mytest.s
   ```

---

## 参考资料

### 官方文档

- [The Cool Reference Manual](https://theory.stanford.edu/~aiken/software/cool/cool-manual.pdf) - COOL 语言规范
- [A Tour of the Cool Support Code](https://web.stanford.edu/class/cs143/handouts/cool-tour.pdf) - COOL 编译器指南
- [SPIM MIPS Simulator](http://spimsimulator.sourceforge.net/) - SPIM 官方网站

### 教材

- Aho, Lam, Sethi, Ullman. *Compilers: Principles, Techniques, and Tools* (2nd Edition) - 龙书
- Cooper, Torczon. *Engineering a Compiler* (2nd Edition) - 编译器工程
- Patterson, Hennessy. *Computer Organization and Design* - MIPS 架构参考

### 在线资源

- [Stanford CS143 Compilers](https://web.stanford.edu/class/cs143/) - 斯坦福编译原理课程
- [MIPS Instruction Reference](https://www.mips.com/products/architectures/) - MIPS 指令集参考

---

## 作者信息

| 项目 | 信息 |
|------|------|
| **姓名** | [潘城心] |
| **学号** | [20238131088] |
| **课程** | 编译原理 |
| **指导教师** | [薛博桓] |
| **完成日期** | [2025.12.27] |

---

## 许可证

本项目仅用于教学目的。

```
Copyright (c) 2024
本项目是编译原理课程的实验作业，仅供学习交流使用。
```

---

## 更新日志

| 版本 | 日期 | 更新内容 |
|------|------|----------|
| v1.0 | 2025-12-27 | 初始版本，完成所有基本功能 |

---

<p align="center">
  <i>如有问题或建议，请联系作者。</i>
</p>
```