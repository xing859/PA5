class Main inherits IO {
    
    -- 递归版本
    fib_recursive(n : Int) : Int {
        if n <= 1 then
            n
        else
            fib_recursive(n - 1) + fib_recursive(n - 2)
        fi
    };
    
    -- 迭代版本
    fib_iterative(n : Int) : Int {
        if n <= 1 then
            n
        else
            let prev : Int <- 0,
                curr : Int <- 1,
                i : Int <- 2,
                temp : Int <- 0
            in {
                while i <= n loop {
                    temp <- curr;
                    curr <- prev + curr;
                    prev <- temp;
                    i <- i + 1;
                } pool;
                curr;
            }
        fi
    };
    
    main() : Object {
        {
            out_string("Fibonacci sequence (recursive):\n");
            let i : Int <- 0 in
                while i <= 10 loop {
                    out_string("fib(");
                    out_int(i);
                    out_string(") = ");
                    out_int(fib_recursive(i));
                    out_string("\n");
                    i <- i + 1;
                } pool;
            
            out_string("\nFibonacci sequence (iterative):\n");
            let i : Int <- 0 in
                while i <= 20 loop {
                    out_string("fib(");
                    out_int(i);
                    out_string(") = ");
                    out_int(fib_iterative(i));
                    out_string("\n");
                    i <- i + 1;
                } pool;
        }
    };
};