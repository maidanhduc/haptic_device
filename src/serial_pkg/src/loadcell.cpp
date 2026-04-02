/**
* node used for read sensor loadcell data and public to topic serial/loadcell
*/
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/int32.hpp>
#include <std_msgs/msg/float32.hpp>
#include <msg_interfaces/msg/loadcell_msg.hpp>

#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#include <string.h>
class SerialRlcNode : public rclcpp::Node
{
public:
  SerialRlcNode() : Node("serial_Rlc_node")
  {  // Constructor
    // ===== Parameters =====
    this->declare_parameter<std::string>("port", "/dev/ttyACM0");   // ACM : arduino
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
    loadcell_pub_ = this->create_publisher<msg_interfaces::msg::LoadcellMsg>(
       "/serial/loadcell", qos);
    // ===== Timer =====
    timer_ = this->create_wall_timer(
        std::chrono::milliseconds(1),
        std::bind(&SerialRlcNode::read_serial, this));
    RCLCPP_INFO(this->get_logger(), "Serial raw node started");

  }

  ~SerialRlcNode()  // destructor giai phong tai nguyen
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
  rclcpp::Publisher<msg_interfaces::msg::LoadcellMsg>::SharedPtr loadcell_pub_;
  rclcpp::TimerBase::SharedPtr timer_;
  rclcpp::TimerBase::SharedPtr tx_timer_;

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
        // ===== Tách chuỗi theo dấu phẩy =====
        size_t comma_pos = buffer_.find(',');

        if (comma_pos != std::string::npos) {
          std::string left_str  = buffer_.substr(0, comma_pos);
          std::string right_str = buffer_.substr(comma_pos + 1);
          msg_interfaces::msg::LoadcellMsg msg;
          msg.value_l_lc = std::stof(left_str);
          msg.value_r_lc = std::stof(right_str);

          // ===== Publish 2 giá trị =====
         
          loadcell_pub_->publish(msg);
        } else {
          RCLCPP_WARN(this->get_logger(),
                      "Invalid format: '%s'", buffer_.c_str());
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
};
int main(int argc, char *argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<SerialRlcNode>());
  rclcpp::shutdown();
  return 0;
}
