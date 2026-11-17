/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "web_page.h"

namespace hevake {
namespace washing_machine {

const char kHmiWebPage[] = R"HTML(<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>洗衣机控制面板</title>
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
    margin: 0; min-height: 100vh; display: flex; align-items: center; justify-content: center;
    background: radial-gradient(1200px 600px at 50% -10%, #1a3048 0%, var(--bg) 60%);
    color: var(--text); font-family: "PingFang SC", "Microsoft YaHei", system-ui, sans-serif;
  }
  .machine {
    width: min(680px, 94vw); background: linear-gradient(180deg, #1b2a3a, #121d28);
    border: 1px solid #29405a; border-radius: 24px; padding: 24px;
    box-shadow: 0 24px 60px rgba(0,0,0,.45), inset 0 1px 0 rgba(255,255,255,.05);
  }
  .top { display: flex; align-items: center; justify-content: space-between; margin-bottom: 18px; }
  h1 { font-size: 20px; margin: 0; letter-spacing: 2px; }
  .conn { display: flex; align-items: center; gap: 8px; color: var(--muted); font-size: 13px; }
  .dot { width: 9px; height: 9px; border-radius: 50%; background: var(--off); box-shadow: 0 0 0 3px rgba(255,255,255,.03); }
  .dot.on { background: var(--ok); box-shadow: 0 0 10px var(--ok); }
  .display-panel {
    background: #08111a; border: 1px solid #24425f; border-radius: 16px;
    padding: 20px 22px; display: flex; align-items: center; gap: 22px; margin-bottom: 20px;
  }
  .digits {
    font-family: "SFMono-Regular", Consolas, monospace; font-size: 62px; line-height: 1;
    color: #58e0ff; text-shadow: 0 0 18px rgba(88,224,255,.55); min-width: 120px; text-align: center;
  }
  .digits.fault { color: #ff7676; text-shadow: 0 0 18px rgba(255,90,90,.6); }
  .display-info { flex: 1; }
  .display-text { font-size: 16px; margin-bottom: 8px; }
  .state { font-size: 13px; color: var(--muted); }
  .state b { color: var(--accent); font-weight: 600; }
  .action { font-size: 14px; color: var(--ok); margin-top: 8px; font-weight: 600; }
  .action span { color: var(--muted); font-weight: 400; }
  .grid { display: grid; grid-template-columns: 1fr 1fr; gap: 16px; margin-bottom: 16px; }
  .card { background: var(--panel); border: 1px solid #2a425c; border-radius: 16px; padding: 16px; }
  .card h2 { margin: 0 0 14px; font-size: 14px; color: var(--muted); font-weight: 500; letter-spacing: 1px; }
  .leds { display: flex; gap: 10px; margin-bottom: 16px; }
  .led {
    flex: 1; height: 34px; border-radius: 9px; background: var(--panel-2);
    border: 1px solid #2f4b67; display: flex; align-items: center; justify-content: center;
    color: #5d7791; font-size: 13px; transition: .2s;
  }
  .led.active { background: linear-gradient(180deg, #2ec9ff, #149cd1); border-color: #63dcff; color: #04212e; box-shadow: 0 0 16px rgba(53,196,255,.35); font-weight: 700; }
  .mode-leds { display: flex; gap: 10px; margin-bottom: 16px; }
  .mode-led { flex: 1; padding: 10px 6px; text-align: center; border-radius: 9px; background: var(--panel-2); border: 1px solid #2f4b67; color: #5d7791; font-size: 13px; transition: .2s; }
  .mode-led.active { background: linear-gradient(180deg, #3ddc84, #1fa85d); border-color: #78ffb0; color: #052814; box-shadow: 0 0 16px rgba(61,220,132,.3); font-weight: 700; }
  button {
    width: 100%; border: 0; border-radius: 11px; padding: 12px 14px; font-size: 15px;
    color: #06202e; background: linear-gradient(180deg, #5fd5ff, #2ea8dc);
    cursor: pointer; font-weight: 700; letter-spacing: 1px; transition: .15s;
  }
  button:hover { filter: brightness(1.07); }
  button:active { transform: translateY(1px); }
  button.secondary { background: linear-gradient(180deg, #36506a, #263b51); color: #cfe6f7; }
  button:disabled { opacity: .38; cursor: not-allowed; }
  .power-btn.attention {
    background: linear-gradient(180deg, #ffd75c, #ff9d00);
    color: #2a1600;
    box-shadow: 0 0 0 3px rgba(255,176,32,.25), 0 0 26px rgba(255,176,32,.7);
    animation: power-pulse 1.15s ease-in-out infinite;
  }
  @keyframes power-pulse {
    0%, 100% { transform: scale(1); box-shadow: 0 0 0 3px rgba(255,176,32,.25), 0 0 18px rgba(255,176,32,.55); }
    50% { transform: scale(1.08); box-shadow: 0 0 0 5px rgba(255,176,32,.18), 0 0 34px rgba(255,176,32,.9); }
  }
  .nav-link { color: var(--muted); font-size: 13px; text-decoration: none; }
  .nav-link:hover { color: var(--accent); }
  .start-row { display: flex; gap: 14px; }
  .start-row .start { flex: 2; padding: 16px; font-size: 17px; }
  .buzzer-card { display: flex; align-items: center; gap: 14px; }
  .buzzer-icon { font-size: 28px; filter: grayscale(.7); opacity: .55; transition: .15s; }
  .buzzer-icon.ring { filter: none; opacity: 1; animation: ring .35s ease-in-out 3; }
  @keyframes ring { 0%,100% { transform: rotate(0) scale(1); } 50% { transform: rotate(-12deg) scale(1.18); } }
  .buzzer-text { color: var(--muted); font-size: 13px; }
  .saved-pref { margin-top: 12px; font-size: 13px; color: var(--muted); }
  .saved-pref b { color: var(--ok); font-weight: 600; }
  .toast {
    position: fixed; left: 50%; bottom: 36px; transform: translateX(-50%) translateY(20px);
    background: #0c1b27; border: 1px solid #2f6d8f; color: #d9f4ff; padding: 12px 20px;
    border-radius: 12px; font-size: 14px; opacity: 0; pointer-events: none;
    transition: .25s; box-shadow: 0 12px 32px rgba(0,0,0,.4); z-index: 10; max-width: 86vw;
  }
  .toast.show { opacity: 1; transform: translateX(-50%) translateY(0); }
  .switches { display: flex; align-items: center; gap: 10px; margin-top: 14px; color: var(--muted); font-size: 13px; }
  .pill { padding: 4px 10px; border-radius: 999px; background: var(--panel-2); border: 1px solid #2f4b67; }
  .pill.on { color: var(--warn); border-color: #6b5523; background: #2a2211; }
  .err-text { color: var(--err); }
  @media (max-width: 560px) {
    .grid { grid-template-columns: 1fr; }
    .digits { font-size: 48px; min-width: 84px; }
  }
</style>
</head>
<body>
<div class="machine">
  <div class="top">
    <h1>洗衣机控制面板</h1>
    <div style="display:flex;align-items:center;gap:14px;">
      <a href="/" class="nav-link">← 主页</a>
      <a href="/spine" class="nav-link">外设面板</a>
      <button id="powerBtn" class="secondary power-btn" style="width:auto;padding:8px 16px;font-size:13px;"
              onclick="sendCmd('press_power')">唤醒</button>
      <div class="conn"><span id="connDot" class="dot"></span><span id="connText">连接中…</span></div>
    </div>
  </div>

  <div class="display-panel">
    <div id="digits" class="digits">--</div>
    <div class="display-info">
      <div id="displayText" class="display-text">休眠中（按电源键唤醒）</div>
      <div class="state">状态：<b id="stateText">休眠中</b>　机盖：<span id="lidText">关闭</span>
        　电源：<span id="powerModeText">休眠模式</span></div>
      <div class="action">当前动作：<span id="actionText">--</span></div>
    </div>
  </div>

  <div class="grid">
    <div class="card">
      <h2>水位选择</h2>
      <div class="leds" id="waterLeds">
        <div class="led">1</div><div class="led">2</div><div class="led">3</div><div class="led">4</div><div class="led">5</div>
      </div>
      <button id="waterBtn" class="secondary" onclick="sendCmd('press_water_level')" disabled>切换水位</button>
    </div>

    <div class="card">
      <h2>模式选择</h2>
      <div class="mode-leds" id="modeLeds">
        <div class="mode-led" data-mode="Normal">正常洗</div>
        <div class="mode-led" data-mode="Quick">快洗</div>
        <div class="mode-led" data-mode="Spin">脱水</div>
      </div>
      <button id="modeBtn" class="secondary" onclick="sendCmd('press_mode')" disabled>切换模式</button>
    </div>
  </div>

  <div class="card" style="margin-bottom:16px;">
    <div class="start-row">
      <button id="startBtn" class="start" onclick="sendCmd('press_start_pause')" disabled>开始</button>
      <button id="stopBtn" class="secondary" style="flex:1;" onclick="sendCmd('press_stop')" disabled>停止</button>
    </div>
  </div>

  <div class="card" style="margin-bottom:16px;">
    <h2>个性化设置</h2>
    <div class="start-row">
      <button id="savePrefBtn" class="secondary" onclick="sendCmd('save_personalization')" disabled>保存个性化</button>
      <button id="usePrefBtn" class="secondary" onclick="sendCmd('use_personalization')" disabled>使用个性化</button>
    </div>
    <div class="saved-pref">已保存：<b id="savedPref">未保存</b></div>
  </div>

  <div class="card buzzer-card">
    <div id="buzzerIcon" class="buzzer-icon">🔔</div>
    <div class="buzzer-text" id="buzzerText">蜂鸣器待命</div>
  </div>

  <div class="switches">
    <span>机盖模拟：</span>
    <button id="lidBtn" class="secondary" style="width:auto;padding:7px 14px;font-size:13px;" onclick="sendCmd('toggle_lid')" disabled>开 / 合</button>
    <span id="lidPill" class="pill">关闭</span>
  </div>
</div>
<div id="toast" class="toast"></div>

<script>
(function () {
  const wsProto = location.protocol === 'https:' ? 'wss:' : 'ws:';
  const wsUrl = wsProto + '//' + location.host + '/hmi/ws';
  let ws = null;
  let reconnectTimer = null;
  let lastActiveAudio = null;

  const $ = (id) => document.getElementById(id);
  const digitsEl = $('digits');
  const displayTextEl = $('displayText');
  const stateTextEl = $('stateText');
  const lidTextEl = $('lidText');
  const lidPillEl = $('lidPill');
  const startBtn = $('startBtn');
  const stopBtn = $('stopBtn');
  const savePrefBtn = $('savePrefBtn');
  const usePrefBtn = $('usePrefBtn');
  const savedPrefEl = $('savedPref');
  const actionTextEl = $('actionText');
  const powerBtn = $('powerBtn');
  const powerModeTextEl = $('powerModeText');
  const waterBtn = $('waterBtn');
  const modeBtn = $('modeBtn');
  const lidBtn = $('lidBtn');
  let toastTimer = null;

  //! 业务逻辑使用英文标识，展示层在此映射为中文
  const WORK_STATE_LABEL = { Idle: '空闲中', Working: '工作中', Paused: '暂停中' };
  const MODE_LABEL = { Normal: '正常洗', Quick: '快洗', Spin: '脱水' };
  const ACTION_LABEL = { Fill: '加水', Drain: '排水', Soak: '浸泡', Wash: '揉搓', Spin: '脱水' };
  const POWER_MODE_LABEL = { Work: '工作模式', Sleep: '休眠模式' };

  function showToast(text) {
    const toast = $('toast');
    toast.textContent = text;
    toast.classList.add('show');
    clearTimeout(toastTimer);
    toastTimer = setTimeout(() => toast.classList.remove('show'), 2600);
  }
  const waterLeds = Array.from($('waterLeds').children);
  const modeLeds = Array.from($('modeLeds').children);

  function setConnected(on) {
    $('connDot').classList.toggle('on', on);
    $('connText').textContent = on ? '已连接' : '连接中…';
  }

  function connect() {
    clearTimeout(reconnectTimer);
    ws = new WebSocket(wsUrl);
    ws.onopen = () => { setConnected(true); sendCmd('get_state'); };
    ws.onclose = () => { setConnected(false); reconnectTimer = setTimeout(connect, 1200); };
    ws.onerror = () => { try { ws.close(); } catch (e) {} };
    ws.onmessage = (ev) => {
      let msg;
      try { msg = JSON.parse(ev.data); } catch (e) { return; }
      if (msg.type === 'state') {
        renderState(msg);
      } else if (msg.type === 'buzzer') {
        onBuzzer(msg);
      } else if (msg.type === 'notice') {
        showToast(msg.text || '');
      }
    };
  }

  function renderState(s) {
    const sleeping = s.power_mode === 'Sleep';
    digitsEl.textContent = sleeping ? '--' : (s.display || '--');
    digitsEl.classList.toggle('fault', !sleeping && s.fault_code > 0);
    displayTextEl.textContent = sleeping ? '休眠中（按电源键唤醒）' : (s.display_text || '');
    stateTextEl.textContent = sleeping ? '休眠中'
        : (WORK_STATE_LABEL[s.work_state] || s.work_state || '--');
    const actionLabel = ACTION_LABEL[s.current_action] || s.current_action;
    actionTextEl.textContent = sleeping ? '--' : (actionLabel || '--');
    powerModeTextEl.textContent = POWER_MODE_LABEL[s.power_mode] || s.power_mode;
    lidTextEl.textContent = s.lid_open ? '打开' : '关闭';
    lidPillEl.textContent = s.lid_open ? '打开' : '关闭';
    lidPillEl.classList.toggle('on', !!s.lid_open);
    if (!sleeping && s.fault_code > 0) {
      displayTextEl.classList.add('err-text');
    } else {
      displayTextEl.classList.remove('err-text');
    }

    waterLeds.forEach((el, i) => el.classList.toggle('active', !sleeping && i === (s.water_level - 1)));
    modeLeds.forEach((el) => el.classList.toggle('active', !sleeping && el.dataset.mode === s.mode));

    if (s.work_state === 'Idle') {
      startBtn.textContent = '开始';
    } else if (s.work_state === 'Working') {
      startBtn.textContent = '暂停';
    } else {
      startBtn.textContent = '继续';
    }

    const faultBlock = !sleeping && s.work_state === 'Paused' && s.fault_code > 0 && s.fault_code !== 4;
    startBtn.disabled = sleeping || !!faultBlock;
    startBtn.title = faultBlock ? '故障未解除，无法继续' : '';
    stopBtn.disabled = sleeping || s.work_state === 'Idle';

    waterBtn.disabled = sleeping;
    modeBtn.disabled = sleeping;
    savePrefBtn.disabled = sleeping;
    lidBtn.disabled = sleeping;

    if (s.has_personalization) {
      savedPrefEl.textContent = s.saved_water_level + ' 档 / ' + (MODE_LABEL[s.saved_mode] || s.saved_mode);
      usePrefBtn.disabled = sleeping || s.work_state !== 'Idle';
    } else {
      savedPrefEl.textContent = '未保存';
      usePrefBtn.disabled = true;
    }

    powerBtn.textContent = sleeping ? '唤醒' : '休眠';
    powerBtn.disabled = !sleeping && s.work_state !== 'Idle';
    powerBtn.classList.toggle('attention', sleeping);
    powerBtn.title = sleeping ? '设备处于休眠状态，点击唤醒' : '';
  }

  function onBuzzer(msg) {
    const icon = $('buzzerIcon');
    icon.classList.remove('ring');
    void icon.offsetWidth;
    icon.classList.add('ring');
    $('buzzerText').textContent = msg.kind === 'done' ? '完成提示音' : '故障提示音';
    if (msg.audio) {
      try {
        if (lastActiveAudio) {
          lastActiveAudio.pause();
        }
        lastActiveAudio = new Audio(msg.audio);
        lastActiveAudio.play().catch(() => {});
      } catch (e) {}
    }
    setTimeout(() => { $('buzzerText').textContent = '蜂鸣器待命'; }, 3000);
  }

  window.sendCmd = function (cmd) {
    if (ws && ws.readyState === WebSocket.OPEN) {
      ws.send(JSON.stringify({ cmd: cmd }));
    }
  };

  connect();
})();
</script>
</body>
</html>
)HTML";

}
}