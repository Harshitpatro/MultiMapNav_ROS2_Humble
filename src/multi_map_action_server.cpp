#include "testbed_navigation/multi_map_action_server.hpp"

using namespace std::chrono_literals;

MultiMapActionServer::MultiMapActionServer()
: Node("multi_map_action_server"),
  wormhole_db_(declare_parameter("db_path", "/home/aero/assignment_ws/testbed_navigation/db/wormholes.db")),
  current_map_(declare_parameter("start_map", "room1"))
{
  RCLCPP_INFO(get_logger(), "Initializing Multi-map Action Server");
  RCLCPP_INFO(get_logger(), "Starting in map: %s", current_map_.c_str());
  RCLCPP_INFO(get_logger(), "WormholeDB connected: %s", wormhole_db_.isConnected() ? "true" : "false");
  
  // Delay all initialization until after shared_ptr is ready
  init_timer_ = create_wall_timer(
    std::chrono::milliseconds(100),
    [this]() { 
      if (!action_server_) {
        this->init();
        init_timer_->cancel();
      }
    });
}

void MultiMapActionServer::init()
{
  RCLCPP_INFO(get_logger(), "Initializing action server and clients");
  
  map_manager_ = MapManager(shared_from_this());
  RCLCPP_INFO(get_logger(), "MapManager initialized");

  nav_client_ =
    rclcpp_action::create_client<nav2_msgs::action::NavigateToPose>(
      shared_from_this(), "navigate_to_pose");
  RCLCPP_INFO(get_logger(), "Nav2 action client created");

  action_server_ =
    rclcpp_action::create_server<NavigateAction>(
      shared_from_this(),
      "multi_map_navigate",
      std::bind(&MultiMapActionServer::handleGoal, this, std::placeholders::_1, std::placeholders::_2),
      std::bind(&MultiMapActionServer::handleCancel, this, std::placeholders::_1),
      std::bind(&MultiMapActionServer::handleAccepted, this, std::placeholders::_1)
    );
  RCLCPP_INFO(get_logger(), "Action server created");

  RCLCPP_INFO(get_logger(), "Multi-map action server started successfully");
}

rclcpp_action::GoalResponse
MultiMapActionServer::handleGoal(
  const rclcpp_action::GoalUUID &,
  std::shared_ptr<const NavigateAction::Goal> goal
)
{
  RCLCPP_INFO(get_logger(),
    "Goal received → map: %s", goal->target_map.c_str());
  return rclcpp_action::GoalResponse::ACCEPT_AND_EXECUTE;
}

rclcpp_action::CancelResponse
MultiMapActionServer::handleCancel(
  const std::shared_ptr<GoalHandle>
)
{
  RCLCPP_WARN(get_logger(), "Goal canceled");
  return rclcpp_action::CancelResponse::ACCEPT;
}

void
MultiMapActionServer::handleAccepted(
  const std::shared_ptr<GoalHandle> goal_handle
)
{
  std::thread{std::bind(&MultiMapActionServer::execute, this, goal_handle)}.detach();
}

void
MultiMapActionServer::execute(
  const std::shared_ptr<GoalHandle> goal_handle
)
{
  auto goal = goal_handle->get_goal();
  auto feedback = std::make_shared<NavigateAction::Feedback>();
  auto result = std::make_shared<NavigateAction::Result>();

  // Use default pose (0, 0, 0) if goal_pose is not set
  geometry_msgs::msg::PoseStamped final_goal = goal->goal_pose;
  if (final_goal.header.frame_id.empty())
  {
    final_goal.header.frame_id = "map";
    final_goal.pose.position.x = 0.0;
    final_goal.pose.position.y = 0.0;
    final_goal.pose.position.z = 0.0;
    final_goal.pose.orientation.w = 1.0;
    RCLCPP_INFO(get_logger(), "No goal pose specified, using default (0, 0, 0)");
  }

  if (goal->target_map == current_map_)
  {
    feedback->state = "Navigating in same map";
    goal_handle->publish_feedback(feedback);

    if (!sendNavGoal(final_goal))
    {
      result->success = false;
      result->message = "Navigation failed";
      goal_handle->abort(result);
      return;
    }

    result->success = true;
    result->message = "Goal reached";
    goal_handle->succeed(result);
    return;
  }

  feedback->state = "Searching wormhole";
  goal_handle->publish_feedback(feedback);

  auto wormhole = wormhole_db_.getWormhole(current_map_, goal->target_map);

  if (!wormhole)
  {
    result->success = false;
    result->message = "No wormhole found";
    goal_handle->abort(result);
    return;
  }

  geometry_msgs::msg::PoseStamped wormhole_pose;
  wormhole_pose.header.frame_id = "map";
  wormhole_pose.pose.position.x = wormhole->from_pose.x;
  wormhole_pose.pose.position.y = wormhole->from_pose.y;

  feedback->state = "Navigating to wormhole";
  goal_handle->publish_feedback(feedback);

  if (!sendNavGoal(wormhole_pose))
  {
    result->success = false;
    result->message = "Failed to reach wormhole";
    goal_handle->abort(result);
    return;
  }

  feedback->state = "Switching map";
  goal_handle->publish_feedback(feedback);

  if (!map_manager_.switchMap(
        goal->target_map + ".yaml",
        wormhole->to_pose.x,
        wormhole->to_pose.y,
        wormhole->to_pose.yaw))
  {
    result->success = false;
    result->message = "Map switch failed";
    goal_handle->abort(result);
    return;
  }

  current_map_ = goal->target_map;

  feedback->state = "Navigating to final goal";
  goal_handle->publish_feedback(feedback);

  if (!sendNavGoal(final_goal))
  {
    result->success = false;
    result->message = "Final navigation failed";
    goal_handle->abort(result);
    return;
  }

  result->success = true;
  result->message = "Target reached";
  goal_handle->succeed(result);
}

bool
MultiMapActionServer::sendNavGoal(
  const geometry_msgs::msg::PoseStamped &pose)
{
  if (!nav_client_->wait_for_action_server(5s))
  {
    RCLCPP_ERROR(get_logger(), "Nav2 action server not available");
    return false;
  }

  nav2_msgs::action::NavigateToPose::Goal goal;
  goal.pose = pose;

  RCLCPP_DEBUG(get_logger(), "Sending navigation goal");

  // Send goal
  auto goal_handle_future = nav_client_->async_send_goal(goal);
  
  // Wait for goal to be accepted (with timeout)
  auto deadline = std::chrono::system_clock::now() + 10s;
  while (std::chrono::system_clock::now() < deadline)
  {
    auto status = goal_handle_future.wait_for(std::chrono::milliseconds(50));
    if (status == std::future_status::ready)
    {
      break;
    }
  }

  if (goal_handle_future.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
  {
    RCLCPP_ERROR(get_logger(), "Failed to send navigation goal (timeout)");
    return false;
  }

  auto goal_handle = goal_handle_future.get();
  if (!goal_handle)
  {
    RCLCPP_ERROR(get_logger(), "Goal was rejected by server");
    return false;
  }

  RCLCPP_DEBUG(get_logger(), "Navigation goal accepted, waiting for result");

  // Get result
  auto result_future = nav_client_->async_get_result(goal_handle);
  
  // Wait for result (with longer timeout for actual navigation)
  deadline = std::chrono::system_clock::now() + 120s;
  while (std::chrono::system_clock::now() < deadline)
  {
    auto status = result_future.wait_for(std::chrono::milliseconds(100));
    if (status == std::future_status::ready)
    {
      break;
    }
  }

  if (result_future.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
  {
    RCLCPP_ERROR(get_logger(), "Navigation timeout");
    return false;
  }

  auto wrapped_result = result_future.get();
  if (wrapped_result.code == rclcpp_action::ResultCode::SUCCEEDED)
  {
    RCLCPP_INFO(get_logger(), "Navigation succeeded");
    return true;
  }

  RCLCPP_ERROR(get_logger(), "Navigation failed with code: %d", static_cast<int>(wrapped_result.code));
  return false;
}
