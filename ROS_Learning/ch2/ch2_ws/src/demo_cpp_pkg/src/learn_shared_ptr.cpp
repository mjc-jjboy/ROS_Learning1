#include<iostream>
#include<memory>

int main(){
    auto p1 = std::make_shared<std::string>("Hello, shared_ptr!"); //std::make_shared<type>(args...) return the corresponding object of type
    std::cout << p1.use_count() << "    " << p1.get() << "  " << *p1 << std::endl;

    auto p2=p1;
    std::cout << p1.use_count() << "    " << p1.get() << "  " <<std::endl;
    std::cout << p2.use_count() << "    " << p2.get() << "  " << *p2 << std::endl;

    p1.reset();
    std::cout << p1.use_count() << "    " << p1.get() << "  " << (p1 ? *p1 : "nullptr") << std::endl;
    std::cout << p2.use_count() << "    " << p2.get() << "  " << *p2 << std::endl; 

    std::cout<<p2->c_str()<<std::endl;

    return 0;
}