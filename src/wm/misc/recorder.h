#ifndef WASHING_MACHINE_RECORDER_H
#define WASHING_MACHINE_RECORDER_H

#include <string>

namespace hevake {
namespace washing_machine {

//! 操作记录器接口
//! 将洗衣机的关键操作按级别记录到文件中，便于事后回溯
class Recorder {
 public:
  virtual void error(const std::string &text) = 0;
  virtual void warn(const std::string &text) = 0;
  virtual void important(const std::string &text) = 0;
  virtual void info(const std::string &text) = 0;
  virtual void debug(const std::string &text) = 0;
};

}
}

#endif //WASHING_MACHINE_RECORDER_H