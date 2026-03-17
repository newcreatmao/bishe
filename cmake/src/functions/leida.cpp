#include "leida.hpp"
#include <iostream>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#include <cstring>
#include <cmath>
#include <errno.h>
#include <cerrno>

int openSerial(const char* dev) {
    // 1. 打开串口设备
    int fd = open(dev, O_RDWR | O_NOCTTY | O_NDELAY);
    if (fd < 0) {
        log_error("LEIDA", "open fail: " + std::string(dev));
        return -1;
    }

    // 2. 检查是否为有效TTY设备
    if (!isatty(fd)) {
        log_error("LEIDA", "not tty: " + std::string(dev));
        close(fd);
        return -1;
    }

    // 3. 读取串口配置
    struct termios opt;
    if (tcgetattr(fd, &opt) != 0) {
        log_error("LEIDA", "tcgetattr fail errno=" + std::to_string(errno));
        close(fd);
        return -1;
    }

    // 4. 设置波特率
    cfsetispeed(&opt, BAUDRATE);
    cfsetospeed(&opt, BAUDRATE);

    // 5. 配置串口参数
    opt.c_cflag &= ~PARENB;
    opt.c_cflag &= ~CSTOPB;
    opt.c_cflag &= ~CSIZE;
    opt.c_cflag |= CS8;
    opt.c_cflag &= ~CRTSCTS;
    opt.c_cflag |= CREAD | CLOCAL;

    opt.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
    opt.c_oflag &= ~OPOST;

    opt.c_cc[VTIME] = 1;
    opt.c_cc[VMIN] = 0;

    // 6. 应用配置
    tcflush(fd, TCIFLUSH);
    if (tcsetattr(fd, TCSANOW, &opt) != 0) {
        log_error("LEIDA", "init fail errno=" + std::to_string(errno));
        close(fd);
        return -1;
    }

    // 简洁日志：只记录设备和波特率
    log_info("LEIDA", "init success " + std::string(dev + BAUDRATE));
    return fd;
}

// CRC校验（原代码不变）
bool crcCheck(const uint8_t* frame) {
    uint8_t sum = 0;
    for (int i = 0; i < FRAME_LEN - 1; i++) {
        sum += frame[i];
    }
    return sum == frame[FRAME_LEN - 1];
}

// 解析帧数据（原代码不变）
bool parseFrame(const uint8_t* frame, N10Data& data) {
    if (frame[0] != FRAME_HEAD1 || frame[1] != FRAME_HEAD2 || frame[2] != FRAME_LEN) {
        return false;
    }
    if (!crcCheck(frame)) {
//        std::cerr << "CRC校验失败" << std::endl;
        return false;
    }

    data.speed_us = (frame[3] << 8) | frame[4];
    data.rotate_hz = 1000000.0 / (data.speed_us * 24);

    uint16_t start_angle_raw = (frame[5] << 8) | frame[6];
    data.start_angle = start_angle_raw / 100.0f;

    uint16_t stop_angle_raw = (frame[55] << 8) | frame[56];
    data.stop_angle = stop_angle_raw / 100.0f;

    for (int i = 0; i < 16; i++) {
        int base_idx = 7 + i * 3;
        data.distance[i] = (frame[base_idx] << 8) | frame[base_idx + 1];
        data.intensity[i] = frame[base_idx + 2];
    }
    return true;
}

// 新增：单次处理函数——仅处理一帧有效数据
bool processSingleFrame(int fd, std::vector<uint8_t>& frame_buf, N10Data& radar_data) {
    uint8_t buf[1024] = {0};
    // 读取串口数据到缓冲区
    int n = read(fd, buf, sizeof(buf));
    if (n > 0) {
        frame_buf.insert(frame_buf.end(), buf, buf + n);
    } else if (n < 0 && errno != EAGAIN) {
//        perror("串口读取错误");
        return false;
    }

    // 检查是否有完整帧可解析
    if (frame_buf.size() < FRAME_LEN) {
        return false; // 无足够数据，直接返回
    }

    // 查找帧头位置
    size_t head_pos = frame_buf.size();
    for (size_t i = 0; i < frame_buf.size() - 1; i++) {
        if (frame_buf[i] == FRAME_HEAD1 && frame_buf[i+1] == FRAME_HEAD2) {
            head_pos = i;
            break;
        }
    }

    if (head_pos == frame_buf.size()) {
        frame_buf.clear(); // 无帧头，清空缓冲区
        return false;
    } else if (head_pos > 0) {
        frame_buf.erase(frame_buf.begin(), frame_buf.begin() + head_pos); // 清除无效数据
    }

    // 确认有完整帧后解析
    if (frame_buf.size() >= FRAME_LEN) {
        uint8_t frame[FRAME_LEN];
        memcpy(frame, frame_buf.data(), FRAME_LEN);
        if (parseFrame(frame, radar_data)) {
            frame_buf.erase(frame_buf.begin(), frame_buf.begin() + FRAME_LEN); // 移除已解析帧
            return true; // 解析成功
        } else {
            frame_buf.erase(frame_buf.begin(), frame_buf.begin() + FRAME_LEN); // 解析失败也移除，避免卡死
            return false;
        }
    }

    return false;
}

// 新增：单次输出函数——仅格式化打印一帧数据
void outputSingleFrame(const N10Data& radar_data) {
    std::cout << "====================N10雷达数据====================" << std::endl;
    std::cout << "转速：" << radar_data.rotate_hz << "Hz | 码盘时间：" << radar_data.speed_us << "us" << std::endl;
    std::cout << "起始角度：" << radar_data.start_angle << "° | 结束角度：" << radar_data.stop_angle << "°" << std::endl;
    for (int i = 0; i < 16; i++) {
        std::cout << "第" << i+1 << "点 | 距离：" << radar_data.distance[i] << "mm | 强度：" << (int)radar_data.intensity[i] << std::endl;
    }
    std::cout << "====================================================" << std::endl << std::endl;
}

// 重构：循环函数——调用单次处理+单次输出
void readN10Data(int fd) {
    std::vector<uint8_t> frame_buf; // 帧缓冲区（保留跨次状态）
    N10Data radar_data;

    while (true) {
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