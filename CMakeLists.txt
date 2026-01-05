cmake_minimum_required(VERSION 3.8)
project(testbed_navigation)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(ament_cmake_python REQUIRED)
find_package(rosidl_default_generators REQUIRED)
find_package(rosidl_default_runtime REQUIRED)
find_package(SQLite3 REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_action REQUIRED)
find_package(nav2_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(std_srvs REQUIRED)
find_package(std_msgs REQUIRED)
find_package(tf2 REQUIRED)

# Generate action interfaces
rosidl_generate_interfaces(${PROJECT_NAME}
  "action/MultiMapNavigate.action"
  DEPENDENCIES geometry_msgs std_msgs
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  # the following line skips the linter which checks for copyrights
  # comment the line when a copyright and license is added to all source files
  set(ament_cmake_copyright_FOUND TRUE)
  # the following line skips cpplint (only works in a git repo)
  # comment the line when this package is in a git repo and when
  # a copyright and license is added to all source files
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

include_directories(
  include
  ${SQLite3_INCLUDE_DIRS}
)
add_library(wormhole_db
  src/wormhole_db.cpp
)

target_link_libraries(wormhole_db
  ${SQLite3_LIBRARIES}
)
add_library(map_manager
  src/map_manager.cpp
)

target_link_libraries(map_manager
  ${SQLite3_LIBRARIES}
)

ament_target_dependencies(map_manager
  rclcpp
  nav2_msgs
  geometry_msgs
  std_srvs
  tf2
)
add_executable(multi_map_action_server
  src/main.cpp
  src/multi_map_action_server.cpp
)

target_link_libraries(multi_map_action_server
  wormhole_db
  map_manager
)

ament_target_dependencies(multi_map_action_server
  rclcpp
  rclcpp_action
  nav2_msgs
  geometry_msgs
)

rosidl_target_interfaces(multi_map_action_server
  ${PROJECT_NAME} "rosidl_typesupport_cpp"
)

install(TARGETS
  multi_map_action_server
  wormhole_db
  map_manager
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY
  launch
  config
  maps
  DESTINATION share/${PROJECT_NAME}
)

ament_package()
