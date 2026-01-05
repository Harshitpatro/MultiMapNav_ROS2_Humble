#pragma once

#include <rclcpp/rclcpp.hpp>
#include <rclcpp_action/rclcpp_action.hpp>
#include <nav2_msgs/action/navigate_to_pose.hpp>
#include <geometry_msgs/msg/pose_stamped.hpp>

#include "testbed_navigation/wormhole_db.hpp"
#include "testbed_navigation/map_manager.hpp"
#include "testbed_navigation/action/multi_map_navigate.hpp"

class MultiMapActionServer : public rclcpp::Node
{
public:
  using NavigateAction = testbed_navigation::action::MultiMapNavigate;
  using GoalHandle = rclcpp_action::ServerGoalHandle<NavigateAction>;

  MultiMapActionServer();

private:
  void init();

  rclcpp::TimerBase::SharedPtr init_timer_;
  rclcpp_action::Server<NavigateAction>::SharedPtr action_server_;
  rclcpp_action::Client<nav2_msgs::action::NavigateToPose>::SharedPtr nav_client_;

  WormholeDB wormhole_db_;
  MapManager map_manager_;

  std::string current_map_;

  rclcpp_action::GoalResponse handleGoal(
    const rclcpp_action::GoalUUID &,
    std::shared_ptr<const NavigateAction::Goal> goal
  );

  rclcpp_action::CancelResponse handleCancel(
    const std::shared_ptr<GoalHandle> goal_handle
  );

  void handleAccepted(
    const std::shared_ptr<GoalHandle> goal_handle
  );

  void execute(
    const std::shared_ptr<GoalHandle> goal_handle
  );

  bool sendNavGoal(const geometry_msgs::msg::PoseStamped &pose);
};
