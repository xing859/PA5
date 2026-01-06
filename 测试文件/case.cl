-- case.cl
-- 测试 case 表达式

class A {
    describe() : String { "I am A" };
};

class B inherits A {
    describe() : String { "I am B" };
};

class C inherits B {
    describe() : String { "I am C" };
};

class Main inherits IO {
    
    -- 测试类型分支
    typeTest(obj : A) : String {
        case obj of
            c : C => "Matched C";
            b : B => "Matched B";
            a : A => "Matched A";
        esac
    };
    
    main() : Object {
        let a : A <- new A,
            b : A <- new B,
            c : A <- new C
        in {
            out_string("Testing A: ");
            out_string(typeTest(a));
            out_string("\n");
            
            out_string("Testing B: ");
            out_string(typeTest(b));
            out_string("\n");
            
            out_string("Testing C: ");
            out_string(typeTest(c));
            out_string("\n");
            
            -- 测试不同类型的值
            let x : Object <- 42 in
                case x of
                    i : Int => {
                        out_string("Integer: ");
                        out_int(i);
                        out_string("\n");
                    };
                    s : String => {
                        out_string("String: ");
                        out_string(s);
                        out_string("\n");
                    };
                    o : Object => {
                        out_string("Other object\n");
                    };
                esac;
        }
    };
};