#include <QApplication>
#include <QLabel>
#include <QString>
#include <QtGlobal>
#include <sstream>
#include <thread>

#include <rclcpp/rclcpp.hpp>
#include <status_interfaces/msg/system_status.hpp>

using SystemStatus = status_interfaces::msg::SystemStatus;

class SysStatusDisplay : public rclcpp::Node
{
private:
  rclcpp::Subscription<SystemStatus>::SharedPtr subscriber_;
  QLabel * label_;

public:
  SysStatusDisplay() : Node("sys_status_display")
  {
    label_ = new QLabel();
    subscriber_ = this->create_subscription<SystemStatus>(
      "sys_status", 10,
      [this](const SystemStatus::SharedPtr msg) {
        label_->setText(get_qstr_from_msg(msg));
      });

    label_->setText(get_qstr_from_msg(std::make_shared<SystemStatus>()));
    label_->show();
  }

  ~SysStatusDisplay() override
  {
    delete label_;
  }

  QString get_qstr_from_msg(const SystemStatus::SharedPtr msg) const
  {
    std::stringstream show_str;
    show_str << "============================\n";
    show_str << "time: " << msg->timestamp.sec << "." << msg->timestamp.nanosec << "\n";
    show_str << "cpu_usage: " << msg->cpu_usage << "%\n";
    show_str << "memory_usage: " << msg->memory_usage << "%\n";
    show_str << "memory_total: " << msg->memory_total << "MB\n";
    show_str << "memory_available: " << msg->memory_available << "MB\n";
    show_str << "net_sent: " << msg->net_sent << "Mbps\n";
    show_str << "net_received: " << msg->net_received << "Mbps\n";
    show_str << "=============================\n";
    return QString::fromStdString(show_str.str());
  }
};

int main(int argc, char * argv[])
{
  qunsetenv("GTK_PATH");
  qunsetenv("GTK_EXE_PREFIX");
  qunsetenv("GIO_MODULE_DIR");
  qunsetenv("GTK_IM_MODULE_FILE");
  qunsetenv("LOCPATH");
  qunsetenv("GSETTINGS_SCHEMA_DIR");

  QApplication app(argc, argv);
  rclcpp::init(argc, argv);

  auto node = std::make_shared<SysStatusDisplay>();
  std::thread spin_thread([node]() { rclcpp::spin(node); });

  const int ret = app.exec();

  rclcpp::shutdown();
  spin_thread.join();
  return ret;
}