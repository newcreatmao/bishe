// #include "uart.hpp"
// #include "ToStm.hpp"
// #include "logger.hpp"
// #include <chrono>
// #include <thread>
// #include <unistd.h>
// #include <iostream>
// using namespace std;

// int main() {
//     UART uart("/dev/ttyAMA2", 9600);

//     // 初始化串口
//     if (!uart.init()) {
//         log_error("MAIN", "UART 初始化失败，程序退出");
//         return -1;
//     }

//     // 启动接收线程（可选）
//      uart.start_receive_thread();

//     // STM32 协议封装
//     ToStm stm(uart);

//     // 测试发送几条指令
//     if (stm.sendSpeed(1.23))      log_info("MAIN", "发送 Speed 成功");
//     usleep(50000);
//     if (stm.sendAngle(45.0))      log_info("MAIN", "发送 Angle 成功");
//     usleep(50000);
//     if (stm.sendStart(1))       log_info("MAIN", "发送 Start 成功");
//     usleep(50000);
//     if (stm.sendStop(2))        log_info("MAIN", "发送 Stop 成功");
//     usleep(50000);
//     if (stm.sendTurnback(3))    log_info("MAIN", "发送 Turnback 成功");

//     // 循环接收 5 秒钟演示
//     log_info("MAIN", "开始接收演示 5 秒");
//     std::this_thread::sleep_for(std::chrono::seconds(5));

//     // 停止接收线程
//     // uart.stop_receive_thread();

//     // 关闭串口
//     uart.close_uart();

//     log_info("MAIN", "测试完成，程序退出");
//     return 0;
// }

#include "leida.hpp"
#include <iostream>
#include <signal.h>
#include <unistd.h>

// 全局变量：用于控制程序退出
static volatile bool g_running = true;

// 直接定义串口设备路径（你使用的 /dev/ttyACM1）
#define SERIAL_DEV "/dev/ttyACM0"

/**
 * @brief 信号处理函数：捕获Ctrl+C信号，优雅退出程序
 * @param sig 信号值
 */
void signalHandler(int sig) {
    if (sig == SIGINT) {
        std::cout << std::endl << "接收到退出信号，正在停止雷达数据读取..." << std::endl;
        g_running = false;
    }
}

// 自定义的循环读取函数（增加退出控制）
void readN10DataWithQuit(int fd) {
    std::vector<uint8_t> frame_buf; // 帧缓冲区（保留跨次状态）
    N10Data radar_data;

    std::cout << "开始读取N10雷达数据... (按 Ctrl+C 退出)" << std::endl;
    
    while (g_running) {
        // 1. 单次处理：尝试解析一帧数据
        bool has_valid_frame = processSingleFrame(fd, frame_buf, radar_data);
        // 2. 单次输出：只有解析到有效帧才输出
        if (has_valid_frame) {
            outputSingleFrame(radar_data);
        }
        // 3. 延时降低CPU占用
        usleep(1000);
    }
}

int main() {
    // 1. 注册信号处理函数（捕获Ctrl+C）
    signal(SIGINT, signalHandler);

    // 2. 打开并配置串口（直接使用预定义的串口路径）
    int fd = openSerial(SERIAL_DEV);
    if (fd < 0) {
        std::cerr << "无法打开串口设备: " << SERIAL_DEV << std::endl;
        std::cerr << "请检查：1. 设备是否存在 2. 串口权限 3. 雷达是否连接" << std::endl;
        return 1;
    }
    std::cout << "串口 " << SERIAL_DEV << " 打开成功！" << std::endl;

    // 3. 循环读取雷达数据
    readN10DataWithQuit(fd);

    // 4. 清理资源
    close(fd);
    std::cout << "串口已关闭，程序正常退出。" << std::endl;

    return 0;
}