#ifndef LEIDA_HPP
#define LEIDA_HPP

#include <cstdint>
#include <vector>
#include "logger.hpp"  // 新增：引入日志模块头文件


// N10雷达协议常量
#define FRAME_LEN 58          // 数据帧总长度
#define FRAME_HEAD1 0xA5      // 帧头1
#define FRAME_HEAD2 0x5A      // 帧头2
#define BAUDRATE B230400      // 波特率230400

// 雷达数据解析后存储结构体
typedef struct {
    uint16_t speed_us;        // 码盘时间(us)，转速=1/(speed_us*24/1000000)
    float start_angle;        // 起始角度(°)
    float stop_angle;         // 结束角度(°)
    uint16_t distance[16];    // 16组距离(mm)
    uint8_t intensity[16];    // 16组反射强度
    float rotate_hz;          // 实际转速(Hz)
} N10Data;

/**
 * @brief 打开并配置串口
 * @param dev 串口设备路径（如/dev/ttyACM0）
 * @return 成功返回串口文件描述符，失败返回-1
 */
int openSerial(const char* dev);

/**
 * @brief CRC校验：计算Byte0~Byte56的和，比对Byte57
 * @param frame 待校验的58字节数据帧
 * @return 校验通过返回true，失败返回false
 */
bool crcCheck(const uint8_t* frame);

/**
 * @brief 解析58字节数据帧到N10Data结构体
 * @param frame 待解析的58字节数据帧
 * @param data 解析后的数据存储结构体
 * @return 解析成功返回true，失败返回false
 */
bool parseFrame(const uint8_t* frame, N10Data& data);

/**
 * @brief 单次处理串口数据：读取并解析出一帧有效雷达数据
 * @param fd 串口文件描述符
 * @param frame_buf 帧拼接缓冲区（需保留状态，故传引用）
 * @param radar_data 输出参数：解析后的雷达数据
 * @return 成功解析出一帧返回true，无有效帧/失败返回false
 */
bool processSingleFrame(int fd, std::vector<uint8_t>& frame_buf, N10Data& radar_data);

/**
 * @brief 单次输出雷达数据：格式化打印解析后的雷达数据
 * @param radar_data 已解析的雷达数据结构体
 */
void outputSingleFrame(const N10Data& radar_data);

/**
 * @brief 循环接收、处理并输出雷达数据
 * @param fd 串口文件描述符
 */
void readN10Data(int fd);

#endif // LEIDA_HPP