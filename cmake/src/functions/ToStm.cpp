#include "ToStm.hpp"
#include "logger.hpp"
#include <cstdio>

ToStm::ToStm(UART& uart)
    : uart_(uart)
{}

// 核心发送函数
bool ToStm::sendP(char func, float value) {
    char buf[32]; // 足够存储 "#Px=123.45!"
    snprintf(buf, sizeof(buf), "#P%c=%.2f!", func, value);

    bool ok = uart_.send_string(buf); // 使用 UART 改动后的 send_string 返回值
    if(!ok) {
        log_warn("TO_STM", std::string("send fail: ") + buf);
    }
    return ok;
}

// 封装各功能
bool ToStm::sendSpeed(float v)     { return sendP('0', v); }
bool ToStm::sendAngle(float v)     { return sendP('1', v); }
bool ToStm::sendStop(float v)      { return sendP('2', v); }
bool ToStm::sendStart(float v)     { return sendP('2', v); }
bool ToStm::sendTurnback(float v)  { return sendP('2', v); }