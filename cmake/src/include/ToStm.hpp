#ifndef TO_STM_HPP
#define TO_STM_HPP

#include "uart.hpp"
#include "logger.hpp"

/**
 * @brief 飞腾派 → STM32 协议封装类
 * 协议格式: #Px=%f!
 */
class ToStm {
public:
    explicit ToStm(UART& uart);

    /**
     * @brief 发送 Px=%f 指令
     * @param func 功能选择 x
     * @param value 浮点参数
     * @return 成功返回 true，失败返回 false
     */
    bool sendP(char func, float value);

    bool sendSpeed(float v);//速度
    bool sendAngle(float v);//角度
    bool sendStop(float v);//停止
    bool sendStart(float v);//启动
    bool sendTurnback(float v);//正反转

private:
    UART& uart_;
};

#endif // TO_STM_HPP