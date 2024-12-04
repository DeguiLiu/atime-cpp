// main.cpp
#include <ctime>
#include <iostream>
#include <thread>

int main() {
  // 测试 std::time
  std::time_t current_time = std::time(nullptr);
  std::cout << "Current time: " << std::ctime(&current_time) << std::endl;

  // 测试 std::thread
  std::cout << "Sleeping for 100 milliseconds..." << std::endl;
  std::this_thread::sleep_for(std::chrono::milliseconds(100));
  std::cout << "Awake!" << std::endl;

  return 0;
}
