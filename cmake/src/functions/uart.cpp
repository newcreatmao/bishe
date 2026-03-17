#include "uart.hpp"
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include <cstring>
#include <cerrno>
#include <sys/ioctl.h>
#include <chrono>
#include <thread>

UART::UART(const std::string& device, int baud)
    : uart_fd(-1), uart_dev(device), baudrate(baud), running(false), recv_counter(0) {}

UART::~UART() {
    stop_receive_thread();
    close_uart();
}

// 波特率映射
static speed_t getBaudRate(int baud) {
    switch(baud) {
        case 9600: return B9600;
        case 19200: return B19200;
        case 38400: return B38400;
        case 57600: return B57600;
        case 115200: return B115200;
        case 230400: return B230400;
        default: return B9600;
    }
}

bool UART::init() {
    uart_fd = open(uart_dev.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (uart_fd < 0) {
        log_error("UART", "open fail: " + uart_dev);
        return false;
    }

    struct termios options;
    if (tcgetattr(uart_fd, &options) != 0) {
        log_error("UART", "tcgetattr fail");
        close(uart_fd);
        uart_fd = -1;
        return false;
    }

    speed_t speed = getBaudRate(baudrate);
    cfsetispeed(&options, speed);
    cfsetospeed(&options, speed);

    options.c_cflag |= (CLOCAL | CREAD);
    options.c_cflag &= ~(PARENB | CSTOPB | CSIZE);
    options.c_cflag |= CS8;
//    options.c_cflag &= ~CRTSCTS; // 禁用硬件流控

    options.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
    options.c_oflag &= ~OPOST;

    options.c_cc[VTIME] = 1;
    options.c_cc[VMIN] = 1;

    tcflush(uart_fd, TCIFLUSH);
    if (tcsetattr(uart_fd, TCSANOW, &options) != 0) {
        log_error("UART", "init fail errno=" + std::to_string(errno));
        close(uart_fd);
        uart_fd = -1;
        return false;
    }

    log_info("UART", "init success " + uart_dev + " " + std::to_string(baudrate));
    return true;
}

bool UART::close_uart() {
    if (uart_fd >= 0) {
        if (close(uart_fd) == 0) {
            uart_fd = -1;
            log_info("UART", "close " + uart_dev);
            return true;
        } else {
            log_error("UART", "close fail " + uart_dev);
            return false;
        }
    }
    return true;
}

bool UART::send_string(const std::string& str) {
    if (uart_fd < 0 || str.empty())
        return false;

    ssize_t sent = write(uart_fd, str.c_str(), str.length());
    if (sent < 0) {
        log_error("UART", "send fail errno=" + std::to_string(errno));
        return false;
    }


    // 日志精简：只记录前50字符
    std::string log_str = str.substr(0, std::min<size_t>(50, str.size()));
    log_info("UART", "send success: " + log_str);
    return true;
}

std::string UART::receive_string() {
    if (uart_fd < 0) return "";

    char buffer[256];
    int len = read(uart_fd, buffer, sizeof(buffer) - 1);
    if (len > 0) {
        buffer[len] = '\0';
        return std::string(buffer);
    }
    return "";
}

void UART::receive_loop() {
    while (running.load()) {
        std::string data = receive_string();
        if (!data.empty()) {
            recv_counter++;
            // ✅ 取消100条过滤，每条都打印
            std::string log_str = data.substr(0, std::min<size_t>(50, data.size()));
            log_info("UART", "receive [" + std::to_string(recv_counter) + "]: " + log_str);
        }
        // ✅ 延长sleep，降低CPU占用，避免漏读
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}

void UART::start_receive_thread() {
    if (!running.load()) {
        running.store(true);
        recv_thread = std::thread(&UART::receive_loop, this);
        log_info("UART", "receive start");
    }
}

void UART::stop_receive_thread() {
    if (running.load()) {
        running.store(false);
        if (recv_thread.joinable())
            recv_thread.join();
        log_info("UART", "receive thread stopped");
    }
}