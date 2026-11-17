/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "spine_page.h"

namespace hevake {
namespace washing_machine {

const char kSpineWebPage[] = R"HTML(<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>洗衣机外设面板</title>
<style>
  :root {
    --bg: #0f1720;
    --panel: #17232f;
    --panel-2: #1e2d3d;
    --text: #e8f0f8;
    --muted: #8aa0b4;
    --accent: #35c4ff;
    --ok: #3ddc84;
    --warn: #ffb020;
    --err: #ff5c5c;
    --off: #33475b;
  }
  * { box-sizing: border-box; }
  body {
    margin: 0; min-height: 100vh; padding: 28px 0;
    background: radial-gradient(1200px 600px at 50% -10%, #1a3048 0%, var(--bg) 60%);
    color: var(--text); font-family: "PingFang SC", "Microsoft YaHei", system-ui, sans-serif;
    display: flex; justify-content: center;
  }
  .wrap { width: min(820px, 94vw); }
  .top { display: flex; align-items: center; justify-content: space-between; margin-bottom: 18px; }
  h1 { font-size: 21px; margin: 0; letter-spacing: 2px; }
  .top-right { display: flex; align-items: center; gap: 14px; color: var(--muted); font-size: 13px; }
  .top-right a { color: var(--muted); text-decoration: none; }
  .top-right a:hover { color: var(--accent); }
  .dot { width: 9px; height: 9px; border-radius: 50%; background: var(--off); display: inline-block; margin-right: 6px; }
  .dot.on { background: var(--ok); box-shadow: 0 0 10px var(--ok); }
  .grid { display: grid; grid-template-columns: repeat(3, 1fr); gap: 14px; margin-bottom: 16px; }
  .card { background: var(--panel); border: 1px solid #2a425c; border-radius: 16px; padding: 16px; }
  .card h2 { margin: 0 0 10px; font-size: 13px; color: var(--muted); font-weight: 500; letter-spacing: 1px; }
  .value { font-size: 20px; font-weight: 700; letter-spacing: 1px; }
  .value.on { color: var(--ok); }
  .value.off { color: var(--muted); }
  .value.warn { color: var(--warn); }
  .sub { margin-top: 6px; font-size: 12px; color: var(--muted); }
  .wide { grid-column: span 3; }
  .bar { display: flex; gap: 8px; margin-top: 12px; }
  .seg { flex: 1; height: 18px; border-radius: 6px; background: var(--panel-2); border: 1px solid #2f4b67; transition: .15s; }
  .seg.on { background: linear-gradient(180deg, #2ec9ff, #149cd1); border-color: #63dcff; box-shadow: 0 0 12px rgba(53,196,255,.35); }
  .level-btns { display: flex; gap: 8px; margin-top: 12px; }
  .level-btns button { flex: 1; }
  button {
    border: 0; border-radius: 10px; padding: 10px 12px; font-size: 14px; cursor: pointer;
    color: #06202e; background: linear-gradient(180deg, #5fd5ff, #2ea8dc);
    font-weight: 700; letter-spacing: 1px; transition: .15s;
  }
  button:hover { filter: brightness(1.07); }
  button:active { transform: translateY(1px); }
  button.secondary { background: linear-gradient(180deg, #36506a, #263b51); color: #cfe6f7; }
  button.current { background: linear-gradient(180deg, #3ddc84, #1fa85d); color: #052814; }
  button:disabled { opacity: .38; cursor: not-allowed; }
  .switches { display: flex; flex-direction: column; gap: 12px; }
  .switch-row { display: flex; align-items: center; justify-content: space-between; font-size: 14px; color: #cfe6f7; }
  .pill { padding: 4px 12px; border-radius: 999px; background: var(--panel-2); border: 1px solid #2f4b67; color: var(--muted); font-size: 12px; }
  .pill.on { color: var(--err); border-color: #6b2a2a; background: #2a1111; }
  .toast {
    position: fixed; left: 50%; bottom: 30px; transform: translateX(-50%) translateY(20px);
    background: #0c1b27; border: 1px solid #2f6d8f; color: #d9f4ff; padding: 11px 18px;
    border-radius: 12px; font-size: 13px; opacity: 0; pointer-events: none; transition: .25s;
    z-index: 10; max-width: 86vw;
  }
  .toast.show { opacity: 1; transform: translateX(-50%) translateY(0); }
  .sleep-tip { display: none; margin-top: 10px; color: var(--warn); font-size: 13px; }
  .sleep-tip.show { display: block; }
  @media (max-width: 640px) { .grid { grid-template-columns: 1fr 1fr; } .wide { grid-column: span 2; } }
</style>
</head>
<body>
<div class="wrap">
  <div class="top">
    <h1>洗衣机外设面板</h1>
    <div class="top-right">
      <a href="/">← 主页</a>
      <a href="/hmi">人机面板</a>
      <span><span id="connDot" class="dot"></span><span id="connText">连接中…</span></span>
    </div>
  </div>

  <div class="grid">
    <div class="card">
      <h2>进水阀</h2>
      <div id="inletText" class="value off">关闭</div>
      <div class="sub">INLET VALVE</div>
    </div>
    <div class="card">
      <h2>排水阀</h2>
      <div id="drainText" class="value off">关闭</div>
      <div class="sub">DRAIN VALVE</div>
    </div>
    <div class="card">
      <h2>滚筒</h2>
      <div id="drumText" class="value off">静止</div>
      <div class="sub" id="drumSub">ROTATION SENSOR</div>
    </div>

    <div class="card">
      <h2>电机</h2>
      <div id="motorText" class="value off">停止</div>
      <div class="sub" id="motorDirText">方向：正转</div>
    </div>
    <div class="card">
      <h2>电源模式</h2>
      <div id="powerText" class="value">休眠</div>
      <div class="sub">POWER MODE</div>
    </div>
    <div class="card">
      <h2>仿真时间</h2>
      <div id="simTimeText" class="value">0 ms</div>
      <div class="sub">SIM TIME</div>
    </div>

    <div class="card wide">
      <h2>水位传感器</h2>
      <div><span id="waterLevelText" class="value">0 档</span>
        <span class="sub">（0 = 空，5 = 满）</span></div>
      <div class="bar" id="waterBar">
        <div class="seg"></div><div class="seg"></div><div class="seg"></div><div class="seg"></div><div class="seg"></div>
      </div>
      <div class="level-btns" id="levelBtns">
        <button class="secondary" data-level="0">0</button>
        <button class="secondary" data-level="1">1</button>
        <button class="secondary" data-level="2">2</button>
        <button class="secondary" data-level="3">3</button>
        <button class="secondary" data-level="4">4</button>
        <button class="secondary" data-level="5">5</button>
      </div>
      <div id="sleepTip" class="sleep-tip">休眠中：水位传感器不可用，请先在人机面板唤醒。</div>
    </div>

    <div class="card wide">
      <h2>模拟故障</h2>
      <div class="switches">
        <div class="switch-row">
          <span>电机故障（滚筒不转）</span>
          <button id="motorErrBtn" class="secondary" data-cmd="set_motor_error">关闭</button>
        </div>
        <div class="switch-row">
          <span>进水堵塞（水位不上升）</span>
          <button id="inletErrBtn" class="secondary" data-cmd="set_inlet_error">关闭</button>
        </div>
        <div class="switch-row">
          <span>排水堵塞（水位不下降）</span>
          <button id="drainErrBtn" class="secondary" data-cmd="set_drain_error">关闭</button>
        </div>
      </div>
    </div>
  </div>
</div>
<div id="toast" class="toast"></div>

<script>
(function () {
  const wsProto = location.protocol === 'https:' ? 'wss:' : 'ws:';
  const wsUrl = wsProto + '//' + location.host + '/spine/ws';
  let ws = null;
  let reconnectTimer = null;
  let toastTimer = null;
  let state = null;

  const $ = (id) => document.getElementById(id);
  const levelBtns = Array.from(document.querySelectorAll('#levelBtns button'));
  const waterSegs = Array.from($('waterBar').children);

  const MOTOR_SPEED_LABEL = { Stop: '停止', Slow: '慢速', Fast: '快速' };
  const MOTOR_DIR_LABEL = { Forward: '正转', Reverse: '反转' };
  const POWER_LABEL = { Work: '工作', Sleep: '休眠' };

  function showToast(text) {
    const toast = $('toast');
    toast.textContent = text;
    toast.classList.add('show');
    clearTimeout(toastTimer);
    toastTimer = setTimeout(() => toast.classList.remove('show'), 2600);
  }

  function setConnected(on) {
    $('connDot').classList.toggle('on', on);
    $('connText').textContent = on ? '已连接' : '连接中…';
  }

  function connect() {
    clearTimeout(reconnectTimer);
    ws = new WebSocket(wsUrl);
    ws.onopen = () => { setConnected(true); send({ cmd: 'get_state' }); };
    ws.onclose = () => { setConnected(false); reconnectTimer = setTimeout(connect, 1200); };
    ws.onerror = () => { try { ws.close(); } catch (e) {} };
    ws.onmessage = (ev) => {
      let msg;
      try { msg = JSON.parse(ev.data); } catch (e) { return; }
      if (msg.type === 'sim_state') {
        renderState(msg);
      } else if (msg.type === 'error') {
        showToast(msg.text || '命令失败');
      }
    };
  }

  function renderState(s) {
    state = s;
    const sleeping = s.power_mode === 'Sleep';

    $('inletText').textContent = s.inlet_valve_open ? '打开' : '关闭';
    $('inletText').className = 'value ' + (s.inlet_valve_open ? 'on' : 'off');
    $('drainText').textContent = s.drain_valve_open ? '打开' : '关闭';
    $('drainText').className = 'value ' + (s.drain_valve_open ? 'on' : 'off');

    $('motorText').textContent = MOTOR_SPEED_LABEL[s.motor_speed] || s.motor_speed;
    $('motorText').className = 'value ' + (s.motor_speed === 'Stop' ? 'off' : 'on');
    $('motorDirText').textContent = '方向：' + (MOTOR_DIR_LABEL[s.motor_direction] || s.motor_direction);

    $('drumText').textContent = s.drum_rotating ? '转动' : '静止';
    $('drumText').className = 'value ' + (s.drum_rotating ? 'on' : 'off');

    $('powerText').textContent = POWER_LABEL[s.power_mode] || s.power_mode;
    $('powerText').className = 'value ' + (sleeping ? 'off' : 'on');

    $('simTimeText').textContent = (s.sim_time_ms || 0) + ' ms';
    $('waterLevelText').textContent = s.water_level + ' 档';
    waterSegs.forEach((el, i) => el.classList.toggle('on', i < s.water_level));

    $('sleepTip').classList.toggle('show', sleeping);
    levelBtns.forEach((btn) => {
      btn.disabled = sleeping;
      btn.classList.toggle('current', Number(btn.dataset.level) === s.water_level);
    });

    setToggle($('motorErrBtn'), s.sim_motor_error);
    setToggle($('inletErrBtn'), s.sim_inlet_error);
    setToggle($('drainErrBtn'), s.sim_drain_error);
  }

  function setToggle(btn, on) {
    btn.textContent = on ? '开启' : '关闭';
    btn.classList.toggle('current', !!on);
  }

  function send(obj) {
    if (ws && ws.readyState === WebSocket.OPEN)
      ws.send(JSON.stringify(obj));
  }

  levelBtns.forEach((btn) => {
    btn.addEventListener('click', () => {
      send({ cmd: 'set_water_level', value: Number(btn.dataset.level) });
    });
  });

  ['motorErrBtn', 'inletErrBtn', 'drainErrBtn'].forEach((id) => {
    const btn = $(id);
    btn.addEventListener('click', () => {
      if (!state) return;
      const key = { motorErrBtn: 'sim_motor_error', inletErrBtn: 'sim_inlet_error', drainErrBtn: 'sim_drain_error' }[id];
      send({ cmd: btn.dataset.cmd, value: !state[key] });
    });
  });

  connect();
})();
</script>
</body>
</html>
)HTML";

}
}