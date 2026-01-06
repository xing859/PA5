class A {
    value : Int <- 1;
    
    getValue() : Int { value };
    
    describe() : String { "Class A" };
    
    test() : Int { getValue() * 10 };
};

class B inherits A {
    value : Int <- 2;
    
    getValue() : Int { value };
    
    describe() : String { "Class B" };
};

class C inherits B {
    value : Int <- 3;
    
    describe() : String { "Class C" };
    
    -- 测试静态分发
    getParentValue() : Int {
        self@A.getValue()
    };
};

class Main inherits IO {
    main() : Object {
        let a : A <- new A,
            b : B <- new B,
            c : C <- new C,
            x : A <- new C  -- 向上转型
        in {
            out_string("a.getValue() = ");
            out_int(a.getValue());
            out_string("\n");
            
            out_string("b.getValue() = ");
            out_int(b.getValue());
            out_string("\n");
            
            out_string("c.getValue() = ");
            out_int(c.getValue());
            out_string("\n");
            
            out_string("x.getValue() (dynamic) = ");
            out_int(x.getValue());
            out_string("\n");
            
            out_string("c.getParentValue() (static) = ");
            out_int(c.getParentValue());
            out_string("\n");
            
            out_string("x.describe() = ");
            out_string(x.describe());
            out_string("\n");
        }
    };
};