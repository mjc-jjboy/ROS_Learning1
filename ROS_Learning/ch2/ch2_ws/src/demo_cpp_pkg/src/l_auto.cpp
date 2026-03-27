#include<iostream>

int main(){
    auto a = 10; // C++11 and later: type inference with auto
    auto b = 20.5; // C++11 and later: type inference with auto
    auto c = "Hello, C++17!"; // C++11 and later: type inference with auto
    std::cout << a << " " << b << " " << c << std::endl;
    return 0;
}