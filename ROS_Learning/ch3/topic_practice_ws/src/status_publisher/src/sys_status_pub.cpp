#include <chrono>
#include <functional>
#include <string>
#include <fstream>
#include <sstream>
#include <cstdint>
#include <algorithm>

#include <rclcpp/rclcpp.hpp>
#include <status_interfaces/msg/system_status.hpp>

#include <unistd.h>

class SysStatusPublisher : public rclcpp::Node
{
public:
    SysStatusPublisher() : Node("sys_status_pub")
    {
        publisher_ = this->create_publisher<status_interfaces::msg::SystemStatus>("sys_status", 10);
        timer_ = this->create_wall_timer(std::chrono::seconds(1), std::bind(&SysStatusPublisher::timer_callback, this));
    }

private:
    struct CpuSnapshot
    {
        uint64_t total{0};
        uint64_t idle{0};
    };

    void timer_callback()
    {
        if (!rclcpp::ok()) {
            return;
        }

        auto message = status_interfaces::msg::SystemStatus();
        message.host_name = get_hostname();
        message.timestamp = this->get_clock()->now();

        float memory_total_mb = 0.0f;
        float memory_available_mb = 0.0f;
        float memory_usage_percent = 0.0f;
        get_memory_info(memory_total_mb, memory_available_mb, memory_usage_percent);

        message.cpu_usage = get_cpu_usage();
        message.memory_usage = memory_usage_percent;
        message.memory_total = memory_total_mb;
        message.memory_available = memory_available_mb;

        float sent_mbps = 0.0f;
        float recv_mbps = 0.0f;
        get_network_rate(sent_mbps, recv_mbps);
        message.net_sent = sent_mbps;
        message.net_received = recv_mbps;

        RCLCPP_INFO(
            this->get_logger(),
            "Hostname: %s\n Timestamp: %u\n CPU Usage: %.2f%%\n Memory Usage: %.2f%%\n Memory total: %.2f MB\n Memory available: %.2f MB\n Network Sent: %.2f Mbps\n Network Received: %.2f Mbps",
            message.host_name.c_str(),
            message.timestamp.nanosec,
            message.cpu_usage,
            message.memory_usage,
            message.memory_total,
            message.memory_available,
            message.net_sent,
            message.net_received);
        publisher_->publish(message);
    }

    std::string get_hostname() const
    {
        char host_name[256] = {0};
        if (gethostname(host_name, sizeof(host_name)) == 0) {
            return std::string(host_name);
        }
        return "unknown";
    }

    bool read_cpu_snapshot(CpuSnapshot & snap) const
    {
        std::ifstream file("/proc/stat");
        if (!file.is_open()) {
            return false;
        }

        std::string label;
        uint64_t user = 0, nice = 0, system = 0, idle = 0, iowait = 0;
        uint64_t irq = 0, softirq = 0, steal = 0;
        file >> label >> user >> nice >> system >> idle >> iowait >> irq >> softirq >> steal;
        if (label != "cpu") {
            return false;
        }

        const uint64_t idle_all = idle + iowait;
        const uint64_t total = user + nice + system + idle + iowait + irq + softirq + steal;

        snap.total = total;
        snap.idle = idle_all;
        return true;
    }

    float get_cpu_usage()
    {
        CpuSnapshot now{};
        if (!read_cpu_snapshot(now)) {
            return 0.0f;
        }

        if (!has_prev_cpu_) {
            prev_cpu_ = now;
            has_prev_cpu_ = true;
            return 0.0f;  // 首次采样无有效增量
        }

        const uint64_t delta_total = now.total - prev_cpu_.total;
        const uint64_t delta_idle = now.idle - prev_cpu_.idle;
        prev_cpu_ = now;

        if (delta_total == 0) {
            return 0.0f;
        }

        const float usage = 100.0f * static_cast<float>(delta_total - delta_idle) / static_cast<float>(delta_total);
        return std::clamp(usage, 0.0f, 100.0f);
    }

    void get_memory_info(float & total_mb, float & available_mb, float & usage_percent) const
    {
        total_mb = 0.0f;
        available_mb = 0.0f;
        usage_percent = 0.0f;

        std::ifstream file("/proc/meminfo");
        if (!file.is_open()) {
            return;
        }

        std::string key;
        uint64_t value_kb = 0;
        std::string unit;
        uint64_t mem_total_kb = 0;
        uint64_t mem_available_kb = 0;

        while (file >> key >> value_kb >> unit) {
            if (key == "MemTotal:") {
                mem_total_kb = value_kb;
            } else if (key == "MemAvailable:") {
                mem_available_kb = value_kb;
            }
        }

        if (mem_total_kb == 0) {
            return;
        }

        total_mb = static_cast<float>(mem_total_kb) / 1024.0f;
        available_mb = static_cast<float>(mem_available_kb) / 1024.0f;
        const float used_mb = total_mb - available_mb;
        usage_percent = (used_mb / total_mb) * 100.0f;
        usage_percent = std::clamp(usage_percent, 0.0f, 100.0f);
    }

    bool read_net_bytes(uint64_t & tx_bytes, uint64_t & rx_bytes) const
    {
        tx_bytes = 0;
        rx_bytes = 0;

        std::ifstream file("/proc/net/dev");
        if (!file.is_open()) {
            return false;
        }

        std::string line;
        // 跳过前两行头
        std::getline(file, line);
        std::getline(file, line);

        while (std::getline(file, line)) {
            if (line.empty()) {
                continue;
            }

            std::replace(line.begin(), line.end(), ':', ' ');
            std::istringstream iss(line);

            std::string iface;
            uint64_t r_bytes = 0, r_packets = 0, r_errs = 0, r_drop = 0, r_fifo = 0, r_frame = 0, r_compressed = 0, r_multicast = 0;
            uint64_t t_bytes = 0, t_packets = 0, t_errs = 0, t_drop = 0, t_fifo = 0, t_colls = 0, t_carrier = 0, t_compressed = 0;

            if (!(iss >> iface
                      >> r_bytes >> r_packets >> r_errs >> r_drop >> r_fifo >> r_frame >> r_compressed >> r_multicast
                      >> t_bytes >> t_packets >> t_errs >> t_drop >> t_fifo >> t_colls >> t_carrier >> t_compressed)) {
                continue;
            }

            if (iface == "lo") {
                continue; // 忽略回环网卡
            }

            rx_bytes += r_bytes;
            tx_bytes += t_bytes;
        }

        return true;
    }

    void get_network_rate(float & sent_mbps, float & recv_mbps)
    {
        sent_mbps = 0.0f;
        recv_mbps = 0.0f;

        uint64_t now_tx = 0;
        uint64_t now_rx = 0;
        if (!read_net_bytes(now_tx, now_rx)) {
            return;
        }

        const auto now_tp = std::chrono::steady_clock::now();

        if (!has_prev_net_) {
            prev_tx_bytes_ = now_tx;
            prev_rx_bytes_ = now_rx;
            prev_net_tp_ = now_tp;
            has_prev_net_ = true;
            return; // 首次采样无速率
        }

        const std::chrono::duration<double> dt = now_tp - prev_net_tp_;
        const double sec = dt.count();
        if (sec <= 0.0) {
            return;
        }

        const uint64_t delta_tx = now_tx - prev_tx_bytes_;
        const uint64_t delta_rx = now_rx - prev_rx_bytes_;

        // Bytes/s -> Mbps
        sent_mbps = static_cast<float>((static_cast<double>(delta_tx) * 8.0) / sec / 1'000'000.0);
        recv_mbps = static_cast<float>((static_cast<double>(delta_rx) * 8.0) / sec / 1'000'000.0);

        prev_tx_bytes_ = now_tx;
        prev_rx_bytes_ = now_rx;
        prev_net_tp_ = now_tp;
    }

    rclcpp::Publisher<status_interfaces::msg::SystemStatus>::SharedPtr publisher_;
    rclcpp::TimerBase::SharedPtr timer_;

    bool has_prev_cpu_{false};
    CpuSnapshot prev_cpu_{};

    bool has_prev_net_{false};
    uint64_t prev_tx_bytes_{0};
    uint64_t prev_rx_bytes_{0};
    std::chrono::steady_clock::time_point prev_net_tp_{};
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    try {
        auto node = std::make_shared<SysStatusPublisher>();
        rclcpp::spin(node);
    } catch (const rclcpp::exceptions::RCLError & e) {
        RCLCPP_WARN(rclcpp::get_logger("sys_status_pub"), "ROS context closed during shutdown: %s", e.what());
    }

    if (rclcpp::ok()) {
        rclcpp::shutdown();
    }
    return 0;
}