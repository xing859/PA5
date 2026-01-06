class Main inherits IO {
    
    -- 测试 if-then-else
    abs(x : Int) : Int {
        if x < 0 then ~x else x fi
    };
    
    -- 测试 while 循环
    factorial(n : Int) : Int {
        let result : Int <- 1,
            i : Int <- 1
        in {
            while i <= n loop {
                result <- result * i;
                i <- i + 1;
            } pool;
            result;
        }
    };
    
    main() : Object {
        {
            out_string("abs(-5) = ");
            out_int(abs(~5));
            out_string("\n");
            
            out_string("abs(5) = ");
            out_int(abs(5));
            out_string("\n");
            
            out_string("factorial(5) = ");
            out_int(factorial(5));
            out_string("\n");
            
            out_string("factorial(10) = ");
            out_int(factorial(10));
            out_string("\n");
        }
    };
};