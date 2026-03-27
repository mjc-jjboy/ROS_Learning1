#include<rclcpp/rclcpp.hpp>
#include<geometry_msgs/msg/twist.hpp>
#include<chrono>
#include<turtlesim/msg/pose.hpp>
#include<algorithm>
#include<cmath>


class TurtleControl: public rclcpp::Node
{
private:
    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr publisher_;
    rclcpp::Subscription<turtlesim::msg::Pose>::SharedPtr subscription_;
    // Simple proportional controller parameters.
    // target_x_/target_y_: goal position in turtlesim world coordinates.
    // k_: linear speed gain, max_speed_: linear speed limit, max_angular_speed_: angular speed limit.
    double target_x_{1.0}, target_y_{1.0},k_{1.0}, max_speed_{3.0}, max_angular_speed_{2.0};

    // Normalize any angle into [-pi, pi] so turn direction is always the shortest path.
    double normalize_angle(double angle)
    {
        constexpr double kPi = 3.14159265358979323846;
        while (angle > kPi) {
            angle -= 2.0 * kPi;
        }
        while (angle < -kPi) {
            angle += 2.0 * kPi;
        }
        return angle;
    }

public:
    explicit TurtleControl(const std::string& node_name) : Node(node_name)
    {
        publisher_ = this->create_publisher<geometry_msgs::msg::Twist>("turtle1/cmd_vel", 10);
        subscription_=this->create_subscription<turtlesim::msg::Pose>("turtle1/pose", 10, [this](const turtlesim::msg::Pose::SharedPtr msg){
            this->on_pose_receive(msg); 
        });
    };

    void on_pose_receive(const turtlesim::msg::Pose::SharedPtr msg){
        // Current robot pose.
        auto current_x=msg->x;
        auto current_y=msg->y;
        RCLCPP_INFO(this->get_logger(), "Current pose: x=%.2f, y=%.2f", current_x, current_y);

        // Euclidean distance to target.
        auto distance=std::sqrt(std::pow(target_x_-current_x, 2)+std::pow(target_y_-current_y, 2));
        // Heading error between current heading and target direction.
        auto angle_to_target=std::atan2(target_y_-current_y, target_x_-current_x);
        auto angle_diff=normalize_angle(angle_to_target-msg->theta);
        
        auto message=geometry_msgs::msg::Twist();
        // Control strategy:
        // 1) If far from target and heading error is large, rotate first.
        // 2) If heading is roughly aligned, move forward while doing small heading correction.
        // 3) If close enough (distance <= 0.1), publish zero velocity (stop).
        if(distance>0.1){
            if (std::abs(angle_diff) > 0.2) {
                message.angular.z = std::clamp(angle_diff, -max_angular_speed_, max_angular_speed_);
                message.linear.x = 0.0;
            } else {
                message.angular.z = std::clamp(2.0 * angle_diff, -max_angular_speed_, max_angular_speed_);
                message.linear.x = k_ * distance;
            }
        }

        // Linear speed saturation for safety and stability.
        if(message.linear.x>max_speed_){
            message.linear.x=max_speed_;
        }
        
        publisher_->publish(message);
    }    

};

int main(int argc, char** argv){
    rclcpp::init(argc, argv);
    auto node = std::make_shared<TurtleControl>("turtle_control");
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}