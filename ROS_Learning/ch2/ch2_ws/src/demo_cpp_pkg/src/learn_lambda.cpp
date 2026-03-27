#include<iostream>
#include<functional>
#include<algorithm>

int main(){

    auto add = [](int x, int y) -> int { return x + y; };
    auto sum=add(3, 4);
    auto print_sum = [&]() -> void {
        std::cout << "The sum is: " << sum << std::endl;
    };

    print_sum();
    return 0;
}