#include <chrono>
#include <cmath>
#include <string>
#include <vector>
#include <rclcpp/rclcpp.hpp>
#include <geometry_msgs/msg/twist.hpp>

using namespace std::chrono_literals;

struct Segment {
  double linear;   // metros
  double angular;  // radianes
  double hold;     // pausa (s)
};

class LetterTracer : public rclcpp::Node {
public:
  LetterTracer() : Node("letter_tracer") {
    declare_parameter<std::string>("word", "ROBORESCUE");
    declare_parameter<double>("linear_speed", 1.0);
    declare_parameter<double>("angular_speed", 1.0);
    declare_parameter<double>("scale", 1.0);
    declare_parameter<double>("letter_spacing", 1.0);
    declare_parameter<double>("segment_pause", 0.1);
    declare_parameter<bool>("loop", false);

    get_parameter("word", word_);
    get_parameter("linear_speed", v_lin_);
    get_parameter("angular_speed", v_ang_);
    get_parameter("scale", scale_);
    get_parameter("letter_spacing", letter_spacing_);
    get_parameter("segment_pause", segment_pause_);
    get_parameter("loop", loop_);

    pub_ = create_publisher<geometry_msgs::msg::Twist>("turtle1/cmd_vel", 10);
    timer_ = create_wall_timer(50ms, std::bind(&LetterTracer::onTimer, this));

    buildPattern();
    RCLCPP_INFO(get_logger(), "Letter tracer started for word '%s' with %zu segments.", word_.c_str(), segments_.size());
  }

private:
  void buildPattern() {
    segments_.clear();
    for (size_t i = 0; i < word_.size(); ++i) {
      char c = std::toupper(static_cast<unsigned char>(word_[i]));
      appendLetter(c);
      addSpacing();
    }
    current_index_ = 0;
    segment_start_time_ = now();
    state_ = State::RUN;
  }

  void appendLetter(char c) {
    if (c == 'R') {
      pushForward(2.0); pushTurn(M_PI/2); pushForward(1.0); pushTurn(M_PI/2); pushForward(1.0); pushTurn(M_PI/2); pushForward(1.0); pushTurn(M_PI/2); pushTurn(-M_PI/4); pushForward(1.4); pushPause(); resetOrientation();
    } else if (c == 'O') {
      pushTurn(M_PI/2); for (int i=0; i<4; ++i) { pushForward(1.0); pushTurn(M_PI/2);} pushPause(); resetOrientation();
    } else if (c == 'B') {
      pushForward(2.0); for (int loop=0; loop<2; ++loop) { pushTurn(M_PI/2); pushForward(0.8); pushTurn(M_PI/2); pushForward(0.8); pushTurn(M_PI/2); pushForward(0.8); pushTurn(-3*M_PI/2);} pushPause(); resetOrientation();
    } else if (c == 'E') {
      pushForward(2.0); for (int i=0;i<3;++i) { pushTurn(M_PI/2); pushForward(1.0); pushTurn(M_PI/2); pushForward(-1.0);} pushPause(); resetOrientation();
    } else if (c == 'S') {
      pushTurn(M_PI/2); pushForward(1.0); pushTurn(-M_PI/2); pushForward(1.0); pushTurn(-M_PI/2); pushForward(1.0); pushTurn(M_PI/2); pushForward(1.0); pushTurn(M_PI/2); pushForward(1.0); pushPause(); resetOrientation();
    } else if (c == 'C') {
      pushTurn(M_PI/2); pushForward(1.0); pushTurn(M_PI/2); pushForward(1.0); pushForward(-1.0); pushTurn(-M_PI/2); pushForward(-1.0); pushPause(); resetOrientation();
    } else if (c == 'U') {
      pushForward(2.0); pushTurn(-M_PI/2); pushForward(1.0); pushTurn(-M_PI/2); pushForward(2.0); pushTurn(-M_PI/2); pushForward(1.0); pushPause(); resetOrientation();
    } else {
      pushForward(0.5); pushPause(); resetOrientation();
    }
  }

  void addSpacing() { pushTurn(-M_PI/2); pushForward(letter_spacing_); pushTurn(M_PI/2); }

  void pushForward(double dist) { segments_.push_back(Segment{dist * scale_, 0.0, segment_pause_}); }
  void pushTurn(double angle) { segments_.push_back(Segment{0.0, angle, segment_pause_}); }
  void pushPause(double secs = 0.2) { segments_.push_back(Segment{0.0, 0.0, secs}); }
  void resetOrientation() {}

  enum class State { RUN, HOLD, DONE };
  State state_{State::RUN};

  void onTimer() {
    if (segments_.empty()) return;
    if (current_index_ >= segments_.size()) {
      if (loop_) { buildPattern(); return; } else { stopRobot(); state_ = State::DONE; return; }
    }
    auto now_time = now();
    auto & seg = segments_[current_index_];
    if (state_ == State::RUN) {
      if (!active_) {
        active_ = true; seg_start_time_ = now_time;
        if (std::fabs(seg.linear) > 0.0) current_duration_ = std::fabs(seg.linear) / v_lin_;
        else if (std::fabs(seg.angular) > 0.0) current_duration_ = std::fabs(seg.angular) / v_ang_;
        else { current_duration_ = seg.hold; state_ = State::HOLD; }
      }
      double elapsed = (now_time - seg_start_time_).seconds();
      geometry_msgs::msg::Twist cmd;
      if (std::fabs(seg.linear) > 0.0) cmd.linear.x = (seg.linear > 0 ? v_lin_ : -v_lin_);
      else if (std::fabs(seg.angular) > 0.0) cmd.angular.z = (seg.angular > 0 ? v_ang_ : -v_ang_);
      pub_->publish(cmd);
      if (elapsed >= current_duration_) { stopRobot(); active_ = false; state_ = State::HOLD; hold_start_time_ = now_time; hold_duration_ = seg.hold; }
    } else if (state_ == State::HOLD) {
      double held = (now_time - hold_start_time_).seconds();
      if (held >= hold_duration_) { ++current_index_; state_ = State::RUN; }
    }
  }

  void stopRobot() { geometry_msgs::msg::Twist zero; pub_->publish(zero); }
  rclcpp::Time now() const { return this->get_clock()->now(); }

  std::string word_;
  double v_lin_{1.0};
  double v_ang_{1.0};
  double scale_{1.0};
  double letter_spacing_{1.0};
  double segment_pause_{0.1};
  bool loop_{false};

  std::vector<Segment> segments_;
  size_t current_index_{0};
  bool active_{false};
  double current_duration_{0.0};
  rclcpp::Time seg_start_time_{0,0,RCL_ROS_TIME};
  rclcpp::Time hold_start_time_{0,0,RCL_ROS_TIME};
  double hold_duration_{0.0};

  rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr pub_;
  rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char ** argv) {
  rclcpp::init(argc, argv);
  auto node = std::make_shared<LetterTracer>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
