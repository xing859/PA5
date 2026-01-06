class Main inherits IO {
    main(): Object {
        let a : Int <- 10,
            b : Int <- 3,
            sum : Int <- a + b,
            diff : Int <- a - b,
            prod : Int <- a * b,
            quot : Int <- a / b
        in {
            out_string("a = ");
            out_int(a);
            out_string("\n");
            
            out_string("b = ");
            out_int(b);
            out_string("\n");
            
            out_string("a + b = ");
            out_int(sum);
            out_string("\n");
            
            out_string("a - b = ");
            out_int(diff);
            out_string("\n");
            
            out_string("a * b = ");
            out_int(prod);
            out_string("\n");
            
            out_string("a / b = ");
            out_int(quot);
            out_string("\n");
        }
    };
};