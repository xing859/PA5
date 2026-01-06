
class Box {
    value : Int;
    
    init(v : Int) : SELF_TYPE {
        {
            value <- v;
            self;
        }
    };
    
    getValue() : Int { value };
};

class Main inherits IO {
    
    testVoid(obj : Box) : String {
        if isvoid obj then
            "Object is void"
        else
            "Object is not void"
        fi
    };
    
    main() : Object {
        let box1 : Box,           -- 未初始化，应该是 void
            box2 : Box <- new Box  -- 已初始化
        in {
            out_string("box1 (uninitialized): ");
            out_string(testVoid(box1));
            out_string("\n");
            
            out_string("box2 (new Box): ");
            out_string(testVoid(box2));
            out_string("\n");
            
            -- 初始化 box1
            box1 <- new Box;
            out_string("box1 (after new): ");
            out_string(testVoid(box1));
            out_string("\n");
            
            -- 使用 init 方法
            let box3 : Box <- (new Box).init(42) in {
                out_string("box3.getValue() = ");
                out_int(box3.getValue());
                out_string("\n");
            };
        }
    };
};