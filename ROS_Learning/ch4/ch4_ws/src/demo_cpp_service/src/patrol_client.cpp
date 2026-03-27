#include <rclcpp/rclcpp.hpp>
#include <ch4_interfaces/srv/patrol.hpp>
#include <chrono>
#include <ctime>
using Patrol = ch4_interfaces::srv::Patrol;
using namespace std::chrono_literals;

class PatrolClient : public rclcpp::Node
{
private:
  rclcpp::Client<Patrol>::SharedPtr client_;
  rclcpp::TimerBase::SharedPtr timer_;

public:
  PatrolClient() : Node("turtle_controller")
  {
    srand(std::time(nullptr));
    client_ = this->create_client<Patrol>("patrol");
    timer_ = this->create_wall_timer(10s, [this]() -> void {
      while (!this->client_->wait_for_service(1s))
      {
        if (!rclcpp::ok())
        {
          RCLCPP_ERROR(this->get_logger(), "Interrupted while waiting for the service. Exiting.");
          return;
        }
        RCLCPP_INFO(this->get_logger(), "Service not available, waiting...");
      }

      auto request = std::make_shared<Patrol::Request>();
      request->target_x = static_cast<float>((rand() % 1101) / 100.0 + 1.0);
      request->target_y = static_cast<float>((rand() % 1101) / 100.0 + 1.0);
      RCLCPP_INFO(this->get_logger(), "Requesting patrol to (%.2f, %.2f)", request->target_x, request->target_y);

      this->client_->async_send_request(request, [this](rclcpp::Client<Patrol>::SharedFuture future) -> void {
        auto response = future.get();
        if (response->result == Patrol::Response::SUCCESS)
        {
          RCLCPP_INFO(this->get_logger(), "Patrol request succeeded.");
        }
        if (response->result == Patrol::Response::FAILED)
        {
          RCLCPP_WARN(this->get_logger(), "Patrol request failed. Target may be out of bounds.");
        }
      });
    });
  };
};

int main(int argc, char** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<PatrolClient>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}