#pragma once

#include <rclcpp/rclcpp.hpp>
#include <geometry_msgs/msg/pose_with_covariance_stamped.hpp>
#include <nav2_msgs/srv/load_map.hpp>
#include <std_srvs/srv/empty.hpp>

class MapManager
{
public:
  MapManager();
  explicit MapManager(rclcpp::Node::SharedPtr node);

  bool switchMap(
    const std::string &map_yaml,
    double x,
    double y,
    double yaw
  );

private:
  void publishInitialPose(double x, double y, double yaw);

  rclcpp::Node::SharedPtr node_;

  rclcpp::Client<nav2_msgs::srv::LoadMap>::SharedPtr load_map_client_;
  rclcpp::Client<std_srvs::srv::Empty>::SharedPtr reset_amcl_client_;
  rclcpp::Publisher<geometry_msgs::msg::PoseWithCovarianceStamped>::SharedPtr
    initial_pose_pub_;
  rclcpp::Subscription<geometry_msgs::msg::PoseWithCovarianceStamped>::SharedPtr
    amcl_pose_sub_;

  // Track AMCL convergence after map switch
  geometry_msgs::msg::PoseWithCovarianceStamped::SharedPtr last_amcl_pose_;
  int amcl_received_count_ = 0;
};
