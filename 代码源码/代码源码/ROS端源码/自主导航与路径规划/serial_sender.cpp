#include <ros/ros.h>
#include <geometry_msgs/PoseStamped.h>
#include <geometry_msgs/Twist.h>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#include <math.h>

class SerialSender {
public:
    SerialSender() : serial_fd_(-1), is_moving_(false) {
        ros::NodeHandle nh;
        
        // 打开串口并验证
        if(!open_serial("/dev/ttyUSB0")) {  // 修改为实际设备
            ROS_ERROR("Serial port initialization failed!");
            ros::shutdown();  // 串口初始化失败则关闭节点
        }
        
        // 订阅目标点话题
        goal_sub_ = nh.subscribe("/move_base_simple/goal", 1, &SerialSender::goalCallback, this);
        
        // 订阅速度话题（以/cmd_vel为例）
        vel_sub_ = nh.subscribe("/cmd_vel", 1, &SerialSender::velCallback, this);
        
        // 创建定时器（100ms周期）
        timer_ = nh.createTimer(ros::Duration(0.1), &SerialSender::timerCallback, this);
        
        ROS_INFO("Node initialized successfully");
    }

    ~SerialSender() {
        if (serial_fd_ >= 0) {
            close(serial_fd_);
            ROS_INFO("Serial port closed");
        }
    }

private:
    ros::Subscriber goal_sub_, vel_sub_;
    ros::Timer timer_;
    int serial_fd_;
    bool is_moving_;

    // 目标点回调：标记开始移动
    void goalCallback(const geometry_msgs::PoseStamped::ConstPtr& msg) {
        is_moving_ = true;
        ROS_INFO("New goal received, start monitoring movement");
    }

    // 速度回调：判断是否停止
    void velCallback(const geometry_msgs::Twist::ConstPtr& msg) {
        const double speed_threshold = 0.01;  // 速度阈值（单位：m/s和rad/s）
        double linear_speed = fabs(msg->linear.x);
        double angular_speed = fabs(msg->angular.z);
        
        // 速度和角速度均低于阈值时认为停止
        is_moving_ = (linear_speed > speed_threshold) || (angular_speed > speed_threshold);
    }

    // 定时器回调：持续发送数据
    void timerCallback(const ros::TimerEvent& event) {
        if (!is_moving_ || serial_fd_ < 0) return;
        
        // 向串口发送字符'1'
        const char data = '1';
        if (write(serial_fd_, &data, 1) == 1) {
            ROS_DEBUG_THROTTLE(1, "Sent '1' to serial port");  // 限频日志
        } else {
            ROS_WARN("Failed to write to serial port");
        }
    }

    // 串口配置（关键修改：增加配置验证）
    bool open_serial(const char* port) {
        serial_fd_ = open(port, O_WRONLY | O_NOCTTY | O_SYNC);
        if (serial_fd_ < 0) {
            ROS_ERROR_STREAM("Open serial failed: " << strerror(errno));
            return false;
        }

        struct termios tty;
        if (tcgetattr(serial_fd_, &tty) != 0) {
            ROS_ERROR("Get terminal attributes failed");
            return false;
        }

        // 波特率设置
        cfsetospeed(&tty, B9600);
        cfsetispeed(&tty, B9600);

        // 数据位配置
        tty.c_cflag &= ~PARENB;   // 无奇偶校验
        tty.c_cflag &= ~CSTOPB;   // 1位停止位
        tty.c_cflag &= ~CSIZE;
        tty.c_cflag |= CS8;       // 8位数据位

        // 硬件流控制
        tty.c_cflag &= ~CRTSCTS;  // 禁用
        tty.c_cflag |= CREAD | CLOCAL;

        // 规范模式
        tty.c_lflag &= ~ICANON;  // 非规范模式
        tty.c_lflag &= ~(ECHO | ECHOE | ECHONL | ISIG);

        // 输入处理
        tty.c_iflag &= ~(IXON | IXOFF | IXANY);  // 禁用软件流控
        tty.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL);

        // 输出处理
        tty.c_oflag &= ~OPOST;   // 原始输出

        // 超时设置（单位：0.1秒）
        tty.c_cc[VMIN] = 0;      // 非阻塞模式
        tty.c_cc[VTIME] = 1;     // 读超时0.1秒

        if (tcsetattr(serial_fd_, TCSANOW, &tty) != 0) {
            ROS_ERROR("Set terminal attributes failed");
            return false;
        }

        ROS_INFO_STREAM("Serial port " << port << " opened successfully");
        return true;
    }
};

int main(int argc, char** argv) {
    ros::init(argc, argv, "serial_sender");
    SerialSender sender;
    ros::spin();
    return 0;
}