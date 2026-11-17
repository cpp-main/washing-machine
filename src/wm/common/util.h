#ifndef WASHING_MACHINE_COMMON_UTIL_H
#define WASHING_MACHINE_COMMON_UTIL_H

#include <string>

namespace hevake {
namespace washing_machine {

//! 安全写字符串到文件
//! 先写 .tmp 临时文件，按需同步落盘，再原子 rename 到目标文件；
//! 失败时会重试 3 次。参考 app_common 的同名接口。
bool WriteStringToFileSafety(const std::string &filepath,
                             const std::string &content,
                             bool sync_now = false);

}
}

#endif //WASHING_MACHINE_COMMON_UTIL_H