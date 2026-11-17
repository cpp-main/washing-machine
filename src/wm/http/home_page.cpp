/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "home_page.h"

namespace hevake {
namespace washing_machine {

const char kHomeWebPage[] = R"HTML(<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>洗衣机模拟器</title>
<style>
  :root {
    --bg: #0f1720;
    --panel: #17232f;
    --text: #e8f0f8;
    --muted: #8aa0b4;
    --accent: #35c4ff;
    --ok: #3ddc84;
  }
  * { box-sizing: border-box; }
  body {
    margin: 0; min-height: 100vh; display: flex; align-items: center; justify-content: center;
    background: radial-gradient(1200px 600px at 50% -10%, #1a3048 0%, var(--bg) 60%);
    color: var(--text); font-family: "PingFang SC", "Microsoft YaHei", system-ui, sans-serif;
  }
  .wrap { width: min(860px, 94vw); }
  h1 { font-size: 26px; margin: 0 0 8px; letter-spacing: 3px; }
  .sub { color: var(--muted); font-size: 14px; margin-bottom: 28px; }
  .cards { display: grid; grid-template-columns: 1fr 1fr; gap: 20px; }
  a.card {
    display: block; text-decoration: none; color: inherit;
    background: linear-gradient(180deg, #1b2a3a, #121d28);
    border: 1px solid #29405a; border-radius: 20px; padding: 24px;
    transition: .18s; box-shadow: 0 18px 44px rgba(0,0,0,.35);
  }
  a.card:hover { transform: translateY(-3px); border-color: #3f7aa8; box-shadow: 0 24px 56px rgba(0,0,0,.45); }
  .icon { font-size: 34px; margin-bottom: 12px; }
  .title { font-size: 19px; font-weight: 700; margin-bottom: 8px; }
  .desc { font-size: 13px; color: var(--muted); line-height: 1.7; }
  .tag { display: inline-block; margin-top: 16px; padding: 4px 12px; border-radius: 999px;
         background: #0b1b28; border: 1px solid #2f6d8f; color: var(--accent); font-size: 12px; }
  .tag.device { color: var(--ok); border-color: #2e6a49; }
  @media (max-width: 620px) { .cards { grid-template-columns: 1fr; } }
</style>
</head>
<body>
<div class="wrap">
  <h1>洗衣机模拟器</h1>
  <div class="sub">请选择要打开的页面</div>
  <div class="cards">
    <a class="card" href="/hmi">
      <div class="icon">🧺</div>
      <div class="title">人机交互面板</div>
      <div class="desc">水位与模式选择、开始/暂停/停止、电源与机盖模拟、个性化设置、蜂鸣器提示。</div>
      <span class="tag">/hmi</span>
    </a>
    <a class="card" href="/spine">
      <div class="icon">⚙️</div>
      <div class="title">外设页面</div>
      <div class="desc">查看进水阀、排水阀、电机、滚筒与水位状态；直接设置水位、模拟电机与进排水故障。</div>
      <span class="tag device">/spine</span>
    </a>
  </div>
</div>
</body>
</html>
)HTML";

}
}