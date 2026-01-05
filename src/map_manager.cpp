#include "testbed_navigation/map_manager.hpp"
#include <tf2/LinearMath/Quaternion.h>

MapManager::MapManager()
: node_(nullptr)
{
}

MapManager::MapManager(rclcpp::Node::SharedPtr node)
: node_(node)
{
  load_map_client_ =
    node_->create_client<nav2_msgs::srv::LoadMap>("/map_server/load_map");

  reset_amcl_client_ =
    node_->create_client<std_srvs::srv::Empty>(
      "/reinitialize_global_localization");

  initial_pose_pub_ =
    node_->create_publisher<
      geometry_msgs::msg::PoseWithCovarianceStamped
    >("/initialpose", 10);

  amcl_pose_sub_ =
    node_->create_subscription<geometry_msgs::msg::PoseWithCovarianceStamped>(
      "/amcl_pose", 10,
      [this](const geometry_msgs::msg::PoseWithCovarianceStamped::SharedPtr msg) {
        last_amcl_pose_ = msg;
        amcl_received_count_++;
      });
}

bool MapManager::switchMap(
  const std::string &map_yaml,
  double x,
  double y,
  double yaw
)
{
  // Construct full path to map file
  std::string map_path = "/home/aero/assignment_ws/testbed_navigation/maps/" + map_yaml;
  
  RCLCPP_INFO(node_->get_logger(), "Switching map to: %s",
              map_path.c_str());

  if (!load_map_client_->wait_for_service(std::chrono::seconds(5)))
  {
    RCLCPP_ERROR(node_->get_logger(), "Map server not available");
    return false;
  }

  auto req = std::make_shared<nav2_msgs::srv::LoadMap::Request>();
  req->map_url = map_path;

  auto result = load_map_client_->async_send_request(req);

  // Poll for result without spinning (we're already in a spinning context)
  auto start_time = std::chrono::system_clock::now();
  while (std::chrono::system_clock::now() - start_time < std::chrono::seconds(5))
  {
    if (result.wait_for(std::chrono::milliseconds(100)) == std::future_status::ready)
    {
      break;
    }
  }

  if (result.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
  {
    RCLCPP_ERROR(node_->get_logger(), "Failed to load map - timeout");
    return false;
  }

  auto map_response = result.get();
  if (!map_response)
  {
    RCLCPP_ERROR(node_->get_logger(), "Failed to load map - null response");
    return false;
  }

  RCLCPP_INFO(node_->get_logger(), "Map loaded successfully");

  if (!reset_amcl_client_->wait_for_service(std::chrono::seconds(5)))
  {
    RCLCPP_ERROR(node_->get_logger(), "AMCL reset service not available");
    return false;
  }

  auto reset_req = std::make_shared<std_srvs::srv::Empty::Request>();
  reset_amcl_client_->async_send_request(reset_req);

  // Initial sleep to let AMCL reset
  rclcpp::sleep_for(std::chrono::milliseconds(300));

  // Reset AMCL pose tracking
  amcl_received_count_ = 0;
  last_amcl_pose_ = nullptr;

  publishInitialPose(x, y, yaw);

  RCLCPP_INFO(node_->get_logger(), "Initial pose published, waiting for AMCL convergence...");

  // Wait for AMCL to converge (receive multiple pose updates)
  // This ensures the robot's position is properly estimated in the new map
  auto convergence_start = std::chrono::system_clock::now();
  int last_count = 0;

  while (std::chrono::system_clock::now() - convergence_start < std::chrono::seconds(5))
  {
    // Check if we're getting consistent AMCL updates
    if (amcl_received_count_ > last_count)
    {
      last_count = amcl_received_count_;
      if (amcl_received_count_ >= 10)
      {
        // We've received enough AMCL updates to consider it converged
        RCLCPP_INFO(node_->get_logger(), 
          "AMCL converged after %d pose updates", amcl_received_count_);
        break;
      }
    }

    rclcpp::sleep_for(std::chrono::milliseconds(100));
  }

  if (amcl_received_count_ < 10)
  {
    RCLCPP_WARN(node_->get_logger(),
      "AMCL convergence timeout (received %d updates, need 10). Proceeding anyway.",
      amcl_received_count_);
  }

  // Additional wait to ensure transforms are established
  rclcpp::sleep_for(std::chrono::milliseconds(500));

  RCLCPP_INFO(node_->get_logger(), "Map switch complete, ready for navigation");
  return true;
}

void MapManager::publishInitialPose(double x, double y, double yaw)
{
  geometry_msgs::msg::PoseWithCovarianceStamped pose;
  pose.header.frame_id = "map";
  pose.header.stamp = node_->now();

  pose.pose.pose.position.x = x;
  pose.pose.pose.position.y = y;

  tf2::Quaternion q;
  q.setRPY(0.0, 0.0, yaw);

  pose.pose.pose.orientation.x = q.x();
  pose.pose.pose.orientation.y = q.y();
  pose.pose.pose.orientation.z = q.z();
  pose.pose.pose.orientation.w = q.w();

  // Reasonable covariance
  pose.pose.covariance[0] = 0.25;
  pose.pose.covariance[7] = 0.25;
  pose.pose.covariance[35] = 0.1;

  initial_pose_pub_->publish(pose);
}
