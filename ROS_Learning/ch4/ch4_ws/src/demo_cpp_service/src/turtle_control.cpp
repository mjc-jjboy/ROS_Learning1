#include <rclcpp/rclcpp.hpp>
#include <geometry_msgs/msg/twist.hpp>
#include <chrono>
#include <turtlesim/msg/pose.hpp>
#include <algorithm>
#include <cmath>
#include <ch4_interfaces/srv/patrol.hpp>
#include <rcl_interfaces/msg/set_parameters.hpp>

using Patrol = ch4_interfaces::srv::Patrol;

class TurtleControl : public rclcpp::Node
{
private:
    rclcpp::Service<Patrol>::SharedPtr patrol_service_;
    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr publisher_;
    rclcpp::Subscription<turtlesim::msg::Pose>::SharedPtr subscription_;
    // Simple proportional controller parameters.
    // target_x_/target_y_: goal position in turtlesim world coordinates.
    // k_: linear speed gain, max_speed_: linear speed limit, max_angular_speed_: angular speed limit.
    double target_x_ = 5.0;
    double target_y_ = 5.0;
    double k_ = 1.0;
    double max_speed_ = 1.0;
    double max_angular_speed_ = 2.0;
    // Normalize any angle into [-pi, pi] so turn direction is always the shortest path.
    double normalize_angle(double angle)
    {
        constexpr double kPi = 3.14159265358979323846;
        while (angle > kPi)
        {
        angle -= 2.0 * kPi;
        }
        while (angle < -kPi)
        {
        angle += 2.0 * kPi;
        }
        return angle;
  }

public:
    explicit TurtleControl(const std::string& node_name) : Node(node_name)
    {   
        this->declare_parameter("k", 1.0);
        this->declare_parameter("max_speed", 1.0);
        this->declare_parameter("max_angular_speed", 2.0);
        this->get_parameter("k", k_);
        this->get_parameter("max_speed", max_speed_);
        this->get_parameter("max_angular_speed", max_angular_speed_);
        patrol_service_ = this->create_service<Patrol>(
            "patrol",
            [&](const Patrol::Request::SharedPtr request,
                    Patrol::Response::SharedPtr response) -> void
            {
                if(0<request->target_x && request->target_x < 12.0f && 0<request->target_y && request->target_y < 12.0f)
                {
                    this->target_x_ = request->target_x;
                    this->target_y_ = request->target_y;
                    response->result = Patrol::Response::SUCCESS;
                }
                else
                {
                    response->result = Patrol::Response::FAILED;
                }
            });
        publisher_ = this->create_publisher<geometry_msgs::msg::Twist>("turtle1/cmd_vel", 10);
        subscription_ = this->create_subscription<turtlesim::msg::Pose>(
            "turtle1/pose", 10, [this](const turtlesim::msg::Pose::SharedPtr msg) { this->on_pose_receive(msg); });
    };

    void on_pose_receive(const turtlesim::msg::Pose::SharedPtr msg)
    {
        // Current robot pose.
        auto current_x = msg->x;
        auto current_y = msg->y;
        RCLCPP_INFO(this->get_logger(), "Current pose: x=%.2f, y=%.2f", current_x, current_y);

        // Euclidean distance to target.
        auto distance = std::sqrt(std::pow(target_x_ - current_x, 2) + std::pow(target_y_ - current_y, 2));
        // Heading error between current heading and target direction.
        auto angle_to_target = std::atan2(target_y_ - current_y, target_x_ - current_x);
        auto angle_diff = normalize_angle(angle_to_target - msg->theta);

        auto message = geometry_msgs::msg::Twist();
        // Control strategy:
        // 1) If far from target and heading error is large, rotate first.
        // 2) If heading is roughly aligned, move forward while doing small heading correction.
        // 3) If close enough (distance <= 0.1), publish zero velocity (stop).
        if (distance > 0.1)
        {
        if (std::abs(angle_diff) > 0.2)
        {
            message.angular.z = std::clamp(angle_diff, -max_angular_speed_, max_angular_speed_);
            message.linear.x = 0.0;
        }
        else
        {
            message.angular.z = std::clamp(2.0 * angle_diff, -max_angular_speed_, max_angular_speed_);
            message.linear.x = k_ * distance;
        }
        }

        // Linear speed saturation for safety and stability.
        if (message.linear.x > max_speed_)
        {
        message.linear.x = max_speed_;
        }

        publisher_->publish(message);
    }
};

int main(int argc, char** argv)
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<TurtleControl>("turtle_control");
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}