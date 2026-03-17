#ifndef UART_HPP
#define UART_HPP

#include <string>
#include <thread>
#include <atomic>
#include "logger.hpp"

class UART {
public:
    UART(const std::string& device = "/dev/ttyAMA2", int baudrate = 9600);
    ~UART();

    bool init();                        // 初始化串口，返回是否成功
    bool close_uart();                   // 关闭串口，返回是否成功

    bool send_string(const std::string& str);  // 发送字符串，返回是否成功
    std::string receive_string();        // 阻塞接收字符串

    void start_receive_thread();         // 启动接收线程
    void stop_receive_thread();          // 停止接收线程

private:
    void receive_loop();                 // 接收线程函数

    int uart_fd;                         // 串口文件描述符
    std::string uart_dev;                // 串口设备路径
    int baudrate;                        // 波特率
    std::atomic<bool> running;           // 控制线程运行
    std::thread recv_thread;             // 接收线程对象

    int recv_counter;                    // 接收计数，用于日志精简
};

#endif // UART_HPP