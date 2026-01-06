class Animal {
    name : String <- "Animal";
    
    speak() : String {
        "..."
    };
    
    getName() : String {
        name
    };
};

class Dog inherits Animal {
    name : String <- "Dog";
    
    speak() : String {
        "Woof!"
    };
};

class Cat inherits Animal {
    name : String <- "Cat";
    
    speak() : String {
        "Meow!"
    };
};

class Main inherits IO {
    main() : Object {
        let animal : Animal <- new Animal,
            dog : Dog <- new Dog,
            cat : Cat <- new Cat,
            pet : Animal <- new Dog  -- 向上转型
        in {
            out_string("Animal says: ");
            out_string(animal.speak());
            out_string("\n");
            
            out_string("Dog says: ");
            out_string(dog.speak());
            out_string("\n");
            
            out_string("Cat says: ");
            out_string(cat.speak());
            out_string("\n");
            
            -- 测试动态分发
            out_string("Pet (Dog) says: ");
            out_string(pet.speak());
            out_string("\n");
        }
    };
};