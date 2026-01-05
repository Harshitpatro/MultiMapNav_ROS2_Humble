#include <rclcpp/rclcpp.hpp>
#include "testbed_navigation/multi_map_action_server.hpp"

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<MultiMapActionServer>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
