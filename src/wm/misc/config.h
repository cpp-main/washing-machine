/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_CONFIG_H
#define WASHING_MACHINE_CONFIG_H

#include <string>

namespace hevake {
namespace washing_machine {

//! 洗衣机应用配置
//! 由 config 模块从配置文件中加载，供 spine / brain 等模块读取
struct Config {
  //! 仿真时钟
  int sim_time_scale = 60;     //!< 仿真倍速：1 真实秒 = sim_time_scale 仿真秒
  int sim_tick_ms = 100;       //!< 仿真步进（真实毫秒）

  //! 进排水
  int fill_level_secs = 60;    //!< 每进一档水所需仿真秒（约 1 分钟/档）
  int drain_full_secs = 60;    //!< 满水位(5档)排空所需仿真秒（约 1 分钟排完）

  //! 洗衣规则
  int wash_reverse_secs = 60;  //!< 揉洗时电机换向周期（仿真秒）
  int inlet_timeout_secs = 300;//!< 进水超时：5 分钟水位未上升
  int drain_timeout_secs = 60; //!< 排水超时：1 分钟水位未下降
  int motor_check_secs = 2;    //!< 电机启动后检测转动的延时（仿真秒）
  int soak_stir_interval_secs = 60; //!< 浸泡时搅动间隔（仿真秒）
  int soak_stir_duration_secs = 3;  //!< 浸泡时单方向搅动时长（仿真秒）
  int idle_sleep_secs = 600;   //!< 空闲进入休眠的超时时间（仿真秒，实际等待 = 该值 / sim_time_scale）

  //! HTTP 服务
  std::string http_bind = "0.0.0.0:18080";  //!< HTTP/WebSocket 监听地址（App http 模块），留空则关闭网页界面

  //! 蜂鸣器音频文件（由网页界面播放）
  std::string audio_done_file = "./res/audio/done.wav";
  std::string audio_fault_file = "./res/audio/fault.wav";
};

}
}

#endif //WASHING_MACHINE_CONFIG_H