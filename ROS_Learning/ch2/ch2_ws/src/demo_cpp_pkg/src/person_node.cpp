#include <rclcpp/rclcpp.hpp>

class PersonNode : public rclcpp::Node
{
private:
    std::string name_;
    int age_;

public:
    PersonNode(const std::string &node_name, const std::string &name, const int age) : Node(node_name)
    {
        this->name_ = name;
        this->age_ = age;
    }

    void print_info(const int &id)
    {
        RCLCPP_INFO(this->get_logger(), "Person %d: My name is %s, and I am %d years old.", 
                    id, this->name_.c_str(), this->age_);
    }
};

int main(int argc, char **argv)
{
    rclcpp::init(argc,argv);
    auto person_node = std::make_shared<PersonNode>("person_node","Micas",3);
    RCLCPP_INFO(person_node->get_logger(), "Hello, ROS2 from PersonNode!");
    person_node->print_info(1);
    rclcpp::spin(person_node);
    rclcpp::shutdown();
    return 0;
}