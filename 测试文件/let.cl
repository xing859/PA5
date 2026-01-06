

class Main inherits IO {
    
    x : Int <- 100;  -- 类属性
    
    main() : Object {
        {
            out_string("Class attribute x = ");
            out_int(x);
            out_string("\n");
            
            -- 简单 let
            let y : Int <- 10 in {
                out_string("let y = ");
                out_int(y);
                out_string("\n");
            };
            
            -- 嵌套 let
            let a : Int <- 1 in
                let b : Int <- 2 in
                    let c : Int <- 3 in {
                        out_string("a + b + c = ");
                        out_int(a + b + c);
                        out_string("\n");
                    };
            
            -- 变量遮蔽
            let x : Int <- 50 in {
                out_string("Shadowed x = ");
                out_int(x);
                out_string("\n");
                
                let x : Int <- 25 in {
                    out_string("Double shadowed x = ");
                    out_int(x);
                    out_string("\n");
                };
                
                out_string("Back to first shadow x = ");
                out_int(x);
                out_string("\n");
            };
            
            out_string("Original class x = ");
            out_int(x);
            out_string("\n");
        }
    };
};