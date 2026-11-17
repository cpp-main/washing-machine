#ifndef WASHING_MACHINE_COMMON_TYPES_H
#define WASHING_MACHINE_COMMON_TYPES_H

#include <string>

namespace hevake {
namespace washing_machine {

//! 洗衣模式
enum class WashMode {
  kNormal,  //!< 正常洗
  kQuick,   //!< 快洗
  kSpin,    //!< 脱水
};

//! 机器工作状态（与 brain 主状态机对应）
enum class WorkState {
  kIdle,     //!< 空闲中
  kRunning,  //!< 工作中
  kPaused,   //!< 暂停中
};

//! 电源模式
enum class PowerMode {
  kWork,   //!< 工作模式
  kSleep,  //!< 休眠模式
};

const char* ToString(WashMode mode);
const char* ToString(WorkState state);
const char* ToString(PowerMode mode);

//! 由字符串解析洗衣模式，成功返回 true
bool StringToWashMode(const std::string &text, WashMode &mode);

}
}

#endif //WASHING_MACHINE_COMMON_TYPES_H