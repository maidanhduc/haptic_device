/**
 * node for Driver bldc motor
 * task 1: read feedback from driver and publish to ...
 * task 2: process the commands from the algorithm file after after algorithm excution 
 */
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/int32.hpp>
#include <std_msgs/msg/float32.hpp>
#include <msg_interfaces/msg/driver_msg.hpp>

#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#include <string.h>
#include <sstream>
#include <vector>

class SerialDriverNode : public rclcpp::Node
{
public:
  SerialDriverNode() : Node("serial_driver_node")
  {  // Constructor
    // ===== Parameters =====
    this->declare_parameter<std::string>("port", "/dev/ttyUSB0");   // usb : esp32
    this->declare_parameter<int>("baudrate", 115200);

    port_ = this->get_parameter("port").as_string();
    baudrate_ = this->get_parameter("baudrate").as_int();

    // ===== Open serial =====
    fd_ = open_serial(port_.c_str(), baudrate_);
    if (fd_ < 0) {
      RCLCPP_FATAL(this->get_logger(), "Cannot open serial port");
      rclcpp::shutdown();
      return;
    }

    // ===== QoS: sensor data =====
    rclcpp::QoS qos(10);  // Quality of Service
    qos.best_effort();  
    driver_pub_ = this->create_publisher<msg_interfaces::msg::DriverMsg>(
       "/serial/driver", qos);
    // ===== Timer =====
    timer_ = this->create_wall_timer(
        std::chrono::milliseconds(1),
        std::bind(&SerialDriverNode::read_serial, this));
    drive_timer_ = this->create_wall_timer(
        std::chrono::milliseconds(1),
        std::bind(&SerialDriverNode::process_command, this));       
    RCLCPP_INFO(this->get_logger(), "Serial raw node started");

  }

  ~SerialDriverNode()  // destructor giai phong tai nguyen
  {
    if (fd_ > 0)
      close(fd_);
  }

private:
  int fd_;
  int baudrate_;
  std::string port_;
  std::string buffer_;

  rclcpp::Subscription<std_msgs::msg::Int32>::SharedPtr sub_;
  rclcpp::Publisher<msg_interfaces::msg::DriverMsg>::SharedPtr driver_pub_;
  rclcpp::TimerBase::SharedPtr timer_;
    rclcpp::TimerBase::SharedPtr drive_timer_;
  // ===== Open serial port =====
  int open_serial(const char *device, int baud)
  {
    int fd = open(device, O_RDWR | O_NOCTTY | O_SYNC);
    if (fd < 0) return -1;

    struct termios tty{};
    tcgetattr(fd, &tty);

    speed_t speed = B115200;
    if (baud == 9600) speed = B9600;

    cfsetospeed(&tty, speed);
    cfsetispeed(&tty, speed);

    tty.c_cflag = (tty.c_cflag & ~CSIZE) | CS8;
    tty.c_cflag |= (CLOCAL | CREAD);
    tty.c_cflag &= ~(PARENB | CSTOPB | CRTSCTS);

    tty.c_lflag = 0;
    tty.c_oflag = 0;
    tty.c_iflag = 0;

    tty.c_cc[VMIN]  = 0;
    tty.c_cc[VTIME] = 1;

    tcsetattr(fd, TCSANOW, &tty);
    return fd;
  }

  // ===== Read serial =====
void read_serial()
{
  char c;
  if (read(fd_, &c, 1) > 0) {

    if (c == '\r') return;

    if (c == '\n') {
      try {
        std::stringstream ss(buffer_);
        std::string item;
        std::vector<double> values;

        // ===== Tách dữ liệu theo dấu ',' =====
        while (std::getline(ss, item, ',')) {
          values.push_back(std::stod(item));  // dùng stod cho cả float32/64
        }

        // ===== Kiểm tra đủ 6 giá trị =====
        if (values.size() != 6) {
          RCLCPP_WARN(this->get_logger(),
                      "Expected 6 values but got %ld: '%s'",
                      values.size(), buffer_.c_str());
        } else {
          msg_interfaces::msg::DriverMsg msg;

          // ===== Gán giá trị =====
          msg.mr_angle_feedback   = static_cast<float>(values[0]);
          msg.mr_current_feedback = values[1];  // float64
          msg.mr_speed_feedback   = static_cast<float>(values[2]);

          msg.ml_angle_feedback   = static_cast<float>(values[3]);
          msg.ml_current_feedback = values[4];  // float64
          msg.ml_speed_feedback   = static_cast<float>(values[5]);

          // ===== Publish =====
          driver_pub_->publish(msg);
        }

      } catch (...) {
        RCLCPP_WARN(this->get_logger(),
                    "Parse error: '%s'", buffer_.c_str());
      }

      buffer_.clear();
    } else {
      buffer_ += c;
    }
  }
}

void process_command(){
/**
 * 
 */
}
};
int main(int argc, char *argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<SerialDriverNode>());
  rclcpp::shutdown();
  return 0;
}