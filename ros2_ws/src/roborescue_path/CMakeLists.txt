cmake_minimum_required(VERSION 3.8)
project(roborescue_path)

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(turtlesim REQUIRED)

add_executable(letter_tracer src/letter_tracer.cpp)
ament_target_dependencies(letter_tracer rclcpp geometry_msgs turtlesim)

install(TARGETS
  letter_tracer
  DESTINATION lib/${PROJECT_NAME}
)

# Linters (mínimo)
find_package(ament_lint_auto REQUIRED)
ament_lint_auto_find_test_dependencies()

ament_package()
