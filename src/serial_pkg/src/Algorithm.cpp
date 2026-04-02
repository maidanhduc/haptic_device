/**
 * Node responsible for process algorithm
 * receiver loadcell signal feedback (sub_)
 * caculate I ( pid) dependence mode
 * public command to driver node handle
 */
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/int32.hpp>
#include <std_msgs/msg/float32.hpp>
#include <msg_interfaces/msg/loadcell_msg.hpp>
#include <msg_interfaces/msg/driver_msg.hpp>

using namespace std::chrono_literals;

class Algorithm : public rclcpp::Node
{
    public:
        Algorithm() : Node("process_algorithm")
        {
            pub_ = this->create_publisher<msg_interfaces::msg::DriverMsg>("/serial/driver",10);
            sub_ = this->create_subscription<msg_interfaces::msg::DriverMsg>(
                "/serial/driver",10,std::bind(&Algorithm::sub_callback,this,std::placeholders::_1)
            );
        }
    private:
        rclcpp::Subscription<msg_interfaces::msg::DriverMsg>::SharedPtr sub_;  // receive data from dirver (/serial/driver)
        rclcpp::Publisher<msg_interfaces::msg::DriverMsg>::SharedPtr pub_;
        rclcpp::TimerBase::SharedPtr timer_;

        void sub_callback(){

        }

};