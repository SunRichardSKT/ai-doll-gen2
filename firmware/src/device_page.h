#pragma once
static const char PAGE[] PROGMEM=R"HTML(<!doctype html><html lang="zh-CN"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover"><title>共感娃娃设置</title>
<style>
:root{color-scheme:light;--canvas:#f3f4ee;--paper:#fffffc;--ink:#162f30;--muted:#526563;--rule:#d8e0d9;--brand:#12665c;--field:#fcfdf8;--axis:#667873;--line:#117f72;--sim:#ab6427}
*{box-sizing:border-box}[hidden]{display:none!important}
body{margin:0 auto;max-width:960px;padding:26px max(20px,env(safe-area-inset-right)) 60px max(20px,env(safe-area-inset-left));background:var(--canvas);color:var(--ink);font:16px/1.55 "Microsoft YaHei",system-ui,sans-serif}
h1,h2,p{margin:0}h1{font-size:clamp(23px,3vw,31px);letter-spacing:-.05em}h2{font-size:21px;letter-spacing:-.035em;margin-bottom:15px}
.mast,.brand,.toolbar,.meter-row,.telemetry,.mast-meta{display:flex;align-items:center}.mast{justify-content:space-between;gap:12px;padding:6px 0 22px}.brand{gap:12px}.brand-mark{background:#153b38;width:40px;height:40px;border-radius:12px;display:grid;place-content:center;grid-template-columns:8px 8px;gap:3px;transform:rotate(-4deg)}.brand-mark i{background:#d8edb5;height:8px;border-radius:2px}.brand-mark i:last-child{background:#eebe65}.mast-meta{gap:10px;color:var(--muted);font-size:13px}.mono,.angle strong,.telemetry b{font-family:"Bahnschrift","Segoe UI",system-ui,sans-serif;font-variant-numeric:tabular-nums}
nav{display:flex;gap:4px;padding:4px;border:1px solid var(--rule);border-radius:15px;background:var(--paper);margin:0 0 18px}
button,input,textarea,select{font:inherit;color:inherit}button,input:not([type=checkbox]),select,textarea{width:100%;min-height:44px;margin:5px 0;padding:9px 13px;border:1px solid var(--rule);border-radius:10px;box-sizing:border-box;background:var(--field)}
button{background:var(--brand);color:#fff;cursor:pointer;border-color:transparent;font-weight:600}button:disabled{opacity:.5;cursor:default}button.secondary,nav button{background:transparent;color:var(--brand)}
nav button{height:44px;margin:0;min-width:0;flex:1;padding:6px;font-size:15px;border:0}nav button[aria-pressed=true]{color:#fff;background:#174940}
button:focus-visible,input:focus-visible,select:focus-visible,a:focus-visible,summary:focus-visible,textarea:focus-visible{outline:3px solid #cd973f;outline-offset:2px}
section{background:var(--paper);border:1px solid var(--rule);border-radius:19px;padding:23px 26px;margin:14px 0;min-width:0}
section p{margin:10px 0}small,.subtle{color:var(--muted)}a{color:var(--brand);overflow-wrap:anywhere}input[type=checkbox]{accent-color:var(--brand)}pre,code{white-space:pre-wrap;overflow-wrap:anywhere}pre{font-size:13px}summary{cursor:pointer;font-weight:650;padding:8px 0}details{margin:9px 0}label{display:block}fieldset{min-width:0;border:1px solid var(--rule);border-radius:12px;padding:15px}.grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px}.channel-card{background:var(--field);border:1px solid var(--rule);border-radius:14px;padding:15px}
#error,#joinResult[data-tone=error],#scanHint[data-tone=error]{color:#b34238}#error:empty{display:none}#error:not(:empty),#joinResult:not(:empty){background:var(--paper);padding:10px;border-radius:10px}#scanHint[data-tone=warning],#joinResult[data-tone=warning]{color:#8c6820}#wifiForm:focus-within{padding-bottom:min(22vh,190px)}
.instrument{position:relative;overflow:hidden;border:0;color:#edf5e9;background:radial-gradient(ellipse at 86% 10%,#315b54 0,transparent 55%),#142f31;padding:25px 32px 19px}
.instrument:before{content:"";position:absolute;inset:0;pointer-events:none;opacity:.22;background-image:radial-gradient(#acbca7 1px,transparent 1px);background-size:18px 18px;mask-image:linear-gradient(100deg,transparent,#000)}
.instrument>*{position:relative}.herohead,.busfoot{display:flex;align-items:center;justify-content:space-between;gap:12px}.herohead h2{color:#deede0;margin:0;font-size:19px}.chip{color:#c7dfcb;font-size:12px;border:1px solid #56766b;padding:3px 9px;border-radius:20px}
.meter-row{gap:20px;justify-content:space-between;min-height:169px}.angle{min-width:140px}.angle strong{font-size:clamp(56px,8vw,84px);font-weight:550;letter-spacing:-.055em;line-height:1;color:#d6efb0}.angle .unit{font-size:31px;color:#d6efb0}.angle small{display:block;color:#c1d1c9;margin-top:6px}
.gauge{width:clamp(132px,32vw,250px);aspect-ratio:2;position:relative;background:repeating-conic-gradient(from -90deg at 50% 100%,#9bb3a8 0 .65deg,transparent .65deg 10deg);border-radius:999px 999px 0 0;isolation:isolate}.gauge:before{content:"";position:absolute;inset:9px 8px 0;border-radius:inherit;background:#264846;border:1px solid #6a8c7e}.gauge:after{content:"";position:absolute;left:50%;bottom:0;width:9px;height:9px;transform:translate(-50%,50%);background:#ffcf76;border-radius:50%}.needle{position:absolute;right:50%;bottom:0;width:46%;height:3px;background:#ffcf76;transform-origin:right center;transform:rotate(var(--tilt,0deg))}.gauge[data-valid=false]{opacity:.4}.gauge[data-valid=false] .needle{visibility:hidden}.gauge-wrap{margin:0 10px}.scale{display:flex;justify-content:space-between;color:#c1d1c9;font-size:11px;margin-top:8px}
.telemetry{border-top:1px solid #527069;padding-top:13px;gap:16px}.telemetry>div{flex:1}.telemetry span{display:block;color:#c0d3c9;font-size:12px}.telemetry b{font-size:17px;letter-spacing:.02em;color:white}.busfoot{margin:10px 3px 0;font-size:14px;color:var(--muted);flex-wrap:wrap}.busfoot button{width:auto;min-height:40px;background:transparent;color:var(--brand);padding:4px}
.toolbar{justify-content:space-between;gap:14px}.toolbar h2{margin-bottom:0}.toolbar select{width:auto;max-width:58%}#diagnosticSummary{color:var(--muted);font-size:14px}.chart{display:block;width:100%;height:165px}.caption{font-size:12px;color:var(--muted)}
.storage{display:grid;grid-template-columns:repeat(3,1fr);gap:10px}.storage div{border-left:3px solid #8dae98;padding-left:12px}.storage b,.storage small{display:block}.storage b{font-size:22px}
@media(max-width:600px){body{padding:12px 12px 40px}.mast{padding:5px 2px 15px}.mast-meta{display:grid;justify-items:end;gap:0;font-size:11px}section{padding:17px 16px;border-radius:15px}.instrument{padding:18px}.meter-row{min-height:127px;gap:3px}.angle{min-width:95px}.gauge-wrap{margin-right:0}.telemetry{gap:8px}.telemetry b{font-size:14px}.grid{grid-template-columns:1fr}.storage{gap:4px}.storage b{font-size:16px}.storage small{font-size:11px}}
@media(prefers-color-scheme:dark){:root{color-scheme:dark;--canvas:#131f20;--paper:#1c2c2c;--ink:#eaf4eb;--muted:#b5c8bd;--rule:#3f5653;--brand:#77b8a9;--field:#203231;--axis:#a4b6ab;--line:#8ad9bf;--sim:#edb778}button{background:#286d61}nav button[aria-pressed=true]{background:#367062}#error,#joinResult[data-tone=error]{color:#ffb7ae}}
.benchGrid,.benchActions{display:grid;gap:10px;grid-template-columns:repeat(2,minmax(0,1fr))}
.benchActions{align-items:center}.benchActions button{padding:8px 6px;font-size:14px}
.benchBar{display:flex;align-items:baseline;justify-content:space-between;gap:8px;flex-wrap:wrap}
.benchBar h2{margin:0}.benchBar small{font-variant-numeric:tabular-nums}
.ports{display:grid;gap:9px;grid-template-columns:repeat(4,minmax(0,1fr));margin:14px 0}
.port{border:1px solid var(--rule);border-radius:12px;padding:13px;background:var(--field)}
.port>*{display:block}.port b{font-size:20px;font-variant-numeric:tabular-nums}
.port progress{width:100%;height:9px;margin:8px 0;accent-color:var(--line)}
.port small{font-size:12px;line-height:1.6}.port[data-state=bad] b,#benchAlert{color:var(--sim)}
.port[data-state=ok] b{color:var(--brand)}#benchAlert:empty,#benchFeedback:empty,#poseFeedback:empty{display:none}
.benchGrid div{border-top:1px solid var(--rule);padding:10px 0 2px}.benchGrid b{display:block;font-size:16px}
#auxPins{letter-spacing:.16em;font-variant-numeric:tabular-nums}
@media(max-width:640px){.ports{grid-template-columns:repeat(2,minmax(0,1fr))}.port{padding:10px}.benchGrid b{font-size:14px}}
</style>
<header class="mast"><div class="brand"><span class="brand-mark" aria-hidden="true"><i></i><i></i><i></i><i></i></span><h1>共感娃娃</h1></div><div class="mast-meta"><b class="mono" id="fwVersion">ESP32-S3</b><span id="state">读取设备状态…</span><a id="osLink" href="/os" hidden>进入共感 OS →</a></div></header>
<nav aria-label="设备设置"><button data-panel="overview" aria-pressed="true">总览</button><button data-panel="bench" aria-pressed="false">试板</button><button data-panel="inputs" aria-pressed="false">体感</button><button data-panel="network" aria-pressed="false">连接</button><button data-panel="system" aria-pressed="false">系统</button></nav><p id="error" role="alert"></p>
<main id="overviewPanel"><section class="instrument" aria-labelledby="imuHeading"><div class="herohead"><h2 id="imuHeading">板载姿态</h2><span class="chip mono">BMI270</span></div>
<div class="meter-row"><div class="angle"><strong id="tiltValue">—</strong><span class="unit">°</span><small id="gen2Imu">等待读取板面倾角</small></div>
<div class="gauge-wrap" aria-hidden="true"><div id="tiltDial" class="gauge" data-valid="false"><i class="needle"></i></div><div class="scale mono"><span>0°</span><span>90°</span><span>180°</span></div></div></div>
<div class="telemetry"><div><span>加速度 XYZ · g</span><b id="accelValue">—</b></div><div><span>角速度 XYZ · °/s</span><b id="gyroValue">—</b></div></div></section>
<div class="busfoot"><span id="gen2Bus">等待读取扩展总线</span><button type="button" id="openBindings">体感板接线 ›</button></div>
<section id="waveCard"><div class="toolbar"><h2>通道波形</h2><select id="diagnosticChannel" aria-label="诊断通道"></select></div><p id="diagnosticSummary">等待读取通道数据。</p><canvas class="chart" id="diagnosticCanvas" aria-label="最近 120 次采样曲线"></canvas><small id="diagnosticConnection" class="caption">最近 120 次有效采样</small></section></main>
<main id="benchPanel" hidden>
<section><div class="benchBar"><h2>核心自检</h2><small id="boardId">等待读取</small></div>
<p id="benchAlert" role="alert"></p>
<div class="benchGrid">
<div><small>模块供电故障脚</small><b id="railStatus">—</b></div><div><small>外部 I²C</small><b id="lineStatus">—</b></div>
<div><small>Flash · PSRAM 内存池</small><b id="ramCheck">—</b></div><div><small>J11 · IO0 至 IO5</small><b id="auxPins">—</b></div>
</div><p><small>J11 只读六个数字输入，悬空时电平不确定。供电故障脚由多个端口共享。</small></p></section>
<section><div class="benchBar"><h2>压力片试接</h2><small id="inspectClock">等待读取</small></div>
<p id="benchRoutes"></p>
<div class="benchActions"><select id="inspectScope" aria-label="试接范围"><option value="both">两板 · 八路</option><option value="a">仅 A 板</option><option value="b">仅 B 板</option></select><button id="inspectStart">试读 60 秒</button></div>
<div class="ports" id="benchPorts"></div>
<div class="benchActions"><button class="secondary" id="inspectStop" disabled>结束试读</button><button class="secondary" id="inspectExport" disabled>导出本轮 CSV</button></div>
<p id="benchFeedback" role="status"></p>
<small>按物理口排列。试读不改配置，已启用的通道照常记录。新核心默认关闭八路，试好后到「体感」逐路选「已接入」并保存。开路也会接近 0，可用 10 kΩ 电阻核对约 1650 mV、读数约 2048。</small>
</section>
<section><h2>装机姿态</h2>
<div class="benchGrid"><div><small>BMI270 · 板面朝向</small><b id="poseFace">—</b></div><div><small>偏离参考姿态</small><b id="poseDelta">—</b></div></div>
<p>将娃娃放在日常姿势，静置一秒后记录。保存的是重力方向，绕竖直轴转身不会改变夹角。</p>
<div class="benchActions"><button id="poseSave" disabled>记录参考姿态</button><button class="secondary" id="poseClear" disabled>清除参考</button></div>
<p id="poseFeedback" role="status"></p></section>
<section id="heartSection" hidden><div class="benchBar"><h2>心跳双拍</h2><small>本机 BOOT 键</small></div><p id="heartResult"></p>
<small>仅供 DRV2605L 与 3 V 两线 ERM。J3 已接压力板时先断电调整接线。先关闭共感 OS 自动心跳并结束试读。松开 BOOT 后短按约 0.2 秒试一组，按约 1.5 秒试十组，再按停止。组数仅表示驱动完成，实际振感需触摸确认。</small></section>
</main>
<main id="inputsPanel" hidden><section id="gen2Bindings"><h2>体感板接线</h2><details><summary>两块体感板的接线配置</summary>
<p>直连时 A 接 J2，JP1 短接 1–2。B 接 J3，JP1 短接 2–3。改用一扩八时，两板都短接 1–2。断电后再移动跳帽。</p>
<form id="gen2BankForm">
<fieldset id="gen2BankFields" disabled>
<legend>体感板 A 与 B</legend>
<div class="benchActions"><button class="secondary" type="button" id="directPreset">填入双板直连</button><button class="secondary" type="button" id="hubPreset">填入一扩八</button></div>
<p>体感板 A · 逻辑通道 0–3</p>
<label>设备地址 <select id="gen2Address0"><option value="72">0x48</option><option value="73">0x49</option></select></label>
<label>接线方式 <select id="gen2Hub0"><option value="0">直连核心</option><option value="112">扩展板 0x70</option><option value="113">扩展板 0x71</option></select></label>
<label>扩展板端口 <select id="gen2HubPort0"></select></label>
<p>体感板 B · 逻辑通道 4–7</p>
<label>设备地址 <select id="gen2Address1"><option value="72">0x48</option><option value="73">0x49</option></select></label>
<label>接线方式 <select id="gen2Hub1"><option value="0">直连核心</option><option value="112">扩展板 0x70</option><option value="113">扩展板 0x71</option></select></label>
<label>扩展板端口 <select id="gen2HubPort1"></select></label>
<button type="submit">保存体感板接线</button>
</fieldset>
</form>
<p id="gen2BankResult" role="status"></p>
</details>
</section><section><h2>端口状态与部位</h2><p>每块 ADS1115 体感板有四路压力输入。按实际接线选择部位和端口状态。</p><div id="parts" class="grid"></div><button id="addChannel">添加通道</button><button id="saveParts">保存硬件高级配置</button><p id="partResult"></p></section></main>
<main id="networkPanel" hidden><section><h2>设备地址</h2><p>设备局域网 IP：<a id="deviceIP">未连接</a>（手机与设备需在同一家庭网络）</p><p>固定连接名：<a id="deviceName">等待读取</a>（同一家庭网络支持 .local 解析时可用，IP 改变后名称不变）</p></section><section><h2>Wi-Fi 配网</h2><p id="setupNote"></p><button id="scan">扫描附近 Wi-Fi</button><select id="networks"><option value="">请选择网络</option></select><small id="scanHint">只支持 2.4 GHz；隐藏网络可手动填写。</small><form id="wifiForm"><input id="ssid" maxlength="32" placeholder="Wi-Fi 名称" aria-label="Wi-Fi 名称"><input id="password" type="password" maxlength="63" placeholder="Wi-Fi 密码（开放网络留空）" aria-label="Wi-Fi 密码"><button id="join" type="submit">保存并连接</button></form><p id="joinResult" role="status" aria-live="polite"></p><button id="checkWifi" type="button" class="secondary" hidden>检查连接状态</button><small>联网尝试和配网阶段都可能闪烁，请以页面状态和家庭 IP 确认联网；联网且热点关闭时常亮，热点开启时快闪，临时热点会自动关闭。运行中长按 BOOT 约 3 秒重新配网。</small></section>
<section><h2>配网热点</h2><p id="hotspotStatus" role="status"></p><label><input id="keepHotspot" type="checkbox" role="switch" disabled>热点常开（重启后保持）</label><button id="openHotspot">临时开启热点（10分钟）</button><button id="closeHotspot">立即关闭热点</button><input id="hotspotPassword" type="password" maxlength="63" placeholder="可选热点密码，8～63字节"><button id="saveHotspotPassword">保存下次热点密码</button><button id="clearHotspotPassword">下次热点不设密码</button><small>临时热点最长10分钟，新配网成功后约90秒关闭。长按 BOOT 约3秒可开启配网或重新授权。热点密码与网页登录密码分别保存；忘记热点密码可通过USB重设。</small></section><section><h2>连接 Operit 手机</h2><p>在 Operit 的 AI Doll 面板点「连接娃娃」，按向导连接设备。也可用二维码、连接码或文件导入。</p><button id="showOperitPairing" disabled>获取 Operit 连接</button><p id="operitHelp" role="status"></p><div id="operitPairing"></div></section>
<section><h2>直连服务器</h2><p>使用自己的本地或服务器前端时，设备直接上传事件，不需要电脑采集器。先在服务器管理页添加设备，再把生成的连接配置粘贴到下面。</p><textarea id="serverPairing" rows="3" placeholder="粘贴服务器生成的连接配置" style="width:100%;box-sizing:border-box"></textarea><button id="fillServerPairing">填入连接配置</button><input id="serverURL" placeholder="https://doll.example.com" aria-label="服务器地址"><input id="serverToken" type="password" placeholder="服务器生成的设备连接令牌（已保存可留空）" aria-label="服务器设备令牌"><label><input id="serverEnabled" type="checkbox">启用设备直连服务器</label><label><input id="serverLocalHTTP" type="checkbox">本地测试：允许局域网 IP 的 HTTP</label><details><summary>自签证书 / 自有根证书（可选）</summary><label><input id="serverUseCA" type="checkbox">使用自有根证书（关闭后恢复固件证书包）</label><textarea id="serverCA" rows="5" placeholder="PEM 根证书；普通可信 HTTPS 留空" style="width:100%;box-sizing:border-box"></textarea><small>不关闭证书和主机名校验。新证书在保存后生效。</small></details><button id="saveServer">保存服务器连接</button><button id="checkServer">检查上传状态</button><p id="serverStatus" role="status"></p><small>普通模式只归档；前端绑定互动目标后才触发回复。断线记录补传，不触发过时回复。电脑采集和 Operit 手机直连都保持关闭；仅部署了事件接收服务器时开启。此开关不控制手机主动回复。</small></section></main>
<main id="systemPanel" hidden><section><h2>设备存储</h2><div class="storage"><div><small>板载 Flash</small><b id="flashTotal">—</b></div><div><small>PSRAM 内存池</small><b id="psramTotal">—</b></div><div><small>OTA 应用槽</small><b id="otaCapacity">—</b></div></div></section><section><h2>离线记录状态</h2><p id="storageStatus"></p><small>Flash 最多缓存 256 条事件。电脑成功保存后才确认清除；满后覆盖最早记录并累计提示。设备重启后尚未校时的记录不能断言属于今天。补传仅记录事件，不执行旧震动命令。</small></section><section><h2>无线固件升级</h2><p>在家庭局域网中使用；开启登录保护时需先登录。选择交付包中的应用固件与校验清单；设备会验证芯片型号、文件大小和 SHA-256。升级时暂停触摸采样并关闭震动输出。</p><label>应用固件 firmware.bin<input id="otaFile" type="file" accept=".bin"></label><label>清单 FLASH_MANIFEST.json<input id="otaManifest" type="file" accept=".json"></label><button id="upgradeFirmware">检查并安装固件</button><progress id="otaProgress" max="100" value="0" hidden style="width:100%"></progress><p id="otaResult" role="status"></p><small>保持供电。上传取消或超时不会切换启动分区。新固件稳定运行 30 秒后确认启动；确认前重启可由启动程序回滚。无法开机或无法配网时仍可用 USB 修复。校验清单不是数字签名，仅安装信任来源的固件。</small></section><section><h2>MCP 设置</h2><label><input id="enabled" type="checkbox">允许设备局域网 MCP</label><button id="saveMcp">保存 MCP 开关</button><p id="mcpResult" role="status"></p><p>设备端点：<code id="endpoint"></code></p><details><summary>查看 MCP 令牌</summary><p>Bearer Token：<code id="token"></code></p></details><small>电脑模式由 Companion 保存长期历史；直连模式由你部署的服务器保存。设备令牌与服务器连接令牌不同。</small></section><section><h2>设置页登录保护</h2><p>默认免登录。可按需开启账号密码保护；此开关不改变 Wi-Fi 密码和 MCP 配对令牌。</p><label><input id="adminAuth" type="checkbox">要求账号密码登录</label><input id="adminUser" maxlength="32" autocomplete="username" placeholder="账号（字母、数字、下划线或短横线）"><input id="adminPass" type="password" maxlength="64" autocomplete="new-password" placeholder="设置密码（8～64 字节，已设置可留空）"><button id="saveAdminAuth">保存登录设置</button><p id="adminAuthStatus" role="status"></p><small>开启后重新登录。忘记密码时，长按 BOOT 进入配网热点，在热点设置页关闭保护或重设密码。</small></section><section><h2>模拟输入</h2><p id="sensorMode"></p><select id="channel"></select><label id="inputUnit">压力原始值</label><input id="pressure" type="number" value="3200" aria-label="模拟输入值"><button id="press">发送模拟输入（压力 5 秒释放）</button><button id="release">释放当前压力通道</button><details><summary>原始采样数据</summary><label><input id="physical" type="checkbox">已接好传感器，启用真实输入</label><button id="sensors">应用输入开关</button><pre id="raw"></pre></details><pre id="values"></pre><pre id="result"></pre></section><section><h2>震动输出测试</h2><select id="vibrationChannel" aria-label="震动通道"></select><label>强度（%）<input id="intensity" type="number" min="0" max="100" value="40"></label><label>持续时间（ms，最长 5000）<input id="duration" type="number" min="1" max="5000" value="500"></label><button id="vibrate">发送震动命令</button><button id="stopVibration">立即停止</button><label><input id="outputEnabled" type="checkbox">已确认电机驱动／LED限流电阻，允许真实 PWM 输出</label><button id="saveOutput">应用输出开关</button><small>仅模拟接口会记录命令，不驱动硬件。真实输出上电、重启和保存通道配置后均关闭；超时自动停止。日志表示命令，不表示实际电机反馈。</small></section></main>
<script src="/wifi-feedback.js"></script><script src="/channel-editor.js"></script><script src="/pairing.js"></script><script>
let cfg={token:sessionStorage.getItem("aidoll_setup_token")||""},polling=false,lastDeviceStatus=null;const $=id=>document.getElementById(id);
const supplied=new URLSearchParams(location.hash.slice(1)).get('setup_token');if(supplied){cfg.token=supplied;sessionStorage.setItem('aidoll_setup_token',supplied);history.replaceState(null,'',location.pathname+location.search);}
async function api(path,data,allowDiagnostic=false){const controller=new AbortController(),timer=setTimeout(()=>controller.abort(),6000);try{const r=await fetch(path,{method:data?'POST':'GET',signal:controller.signal,headers:{'Content-Type':'application/json','X-Setup-Token':cfg.token||''},body:data?JSON.stringify(data):undefined});const raw=await r.text();let d;try{d=JSON.parse(raw)}catch(e){throw Error('设备暂时不可用，请检查供电和网络后刷新当前页面；192.168.4.1 仅在连接娃娃热点时可用。')}if(!r.ok||(d.error&&!allowDiagnostic))throw Error(typeof d.error==='string'?d.error:JSON.stringify(d.error||d));return d}finally{clearTimeout(timer)}}
async function tool(name,args={}){const r=await api('/api/tool',{jsonrpc:'2.0',id:1,method:'tools/call',params:{name,arguments:args}});return JSON.parse(r.result.content[0].text)}
function bind(id,fn){$(id).onclick=async()=>{$(id).disabled=true;try{$('error').textContent='';await fn()}catch(e){$('error').textContent=e.message}finally{$(id).disabled=false}}}
const wifiFeedback=createWifiFeedback(api,s=>{wifiFeedback.observe(s);});
function openPanel(name){
 for(const button of document.querySelectorAll('nav [data-panel]')){
  const selected=button.dataset.panel===name;
  $(button.dataset.panel+'Panel').hidden=!selected;
  button.setAttribute('aria-pressed',String(selected));
 }
 if(name==='overview')drawDiagnostic();
 if(name==='bench')refreshBench();
}
for(const button of document.querySelectorAll('nav [data-panel]'))button.onclick=()=>openPanel(button.dataset.panel);
if(location.hostname==='192.168.4.1')openPanel('network');
$('openBindings').onclick=()=>{openPanel('inputs');const box=$('gen2Bindings').querySelector('details');box.open=true;box.querySelector('summary').focus()};
installGen2Hardware();
function renderHotspot(s){
 const always=s.setup_hotspot_always_on===true,apOpen=s.config_ap_open;
 if(!hotspotSaving)$('keepHotspot').checked=always;
 $('keepHotspot').disabled=typeof s.setup_hotspot_always_on!=='boolean'||hotspotSaving;
 $('hotspotStatus').textContent=always?(apOpen?'热点常开已开启':'热点常开已开启，正在启动热点。'):
  apOpen?'热点剩余 '+s.setup_remaining_sec+' 秒':'热点已关闭';
 $('closeHotspot').disabled=!apOpen&&!always;
 $('closeHotspot').textContent=always?'关闭常开与热点':'立即关闭热点';
 $('openHotspot').disabled=always||location.hostname==='192.168.4.1';
 $('setupNote').textContent=apOpen?(always?'常开热点 ':'临时热点 ')+s.ap_ssid+'，配网地址 http://192.168.4.1/setup。':'配置热点已关闭；可在这里修改网络。';
}
let hotspotSaving=false;
function renderOperitAccess(s){
 const reason=s.remote_server?.enabled?'设备正在直传，请到服务器管理页获取 Operit 连接。':
  !s.wifi_connected?'娃娃连上家庭 Wi-Fi 后可生成连接。':!cfg.enabled?'开启设备 MCP 后可生成连接。':'';
 $('showOperitPairing').disabled=!!reason;
 if($('operitHelp').textContent!==reason)$('operitHelp').textContent=reason;
 if(reason)$('operitPairing').replaceChildren();
}
async function status(){const s=await api('/api/status');lastDeviceStatus=s;renderGen2Hardware(s.hardware);
 $('fwVersion').textContent='ESP32-S3 · '+(s.firmware||'').replace('doll-lab-','v');
 $('osLink').hidden=!s.empathy_os;
 const mib=n=>Number.isFinite(n)?(n/1048576).toLocaleString(undefined,{maximumFractionDigits:2})+' MiB':'—';
 $('flashTotal').textContent=mib(s.hardware?.flash_bytes);$('psramTotal').textContent=mib(s.hardware?.psram_heap_bytes);$('otaCapacity').textContent=mib(s.ota?.capacity_bytes);
 wifiFeedback.observe(s);renderOperitAccess(s);$('deviceName').textContent=s.hostname||'当前固件未提供';if(s.hostname)$('deviceName').href='http://'+s.hostname+'/#setup_token='+encodeURIComponent(cfg.token);const validIP=s.wifi_connected&&s.ip&&s.ip!=='0.0.0.0';$('deviceIP').textContent=validIP?s.ip:'未连接';if(validIP)$('deviceIP').href='http://'+s.ip+'/#setup_token='+encodeURIComponent(cfg.token);else $('deviceIP').removeAttribute('href');$('state').textContent=s.wifi_connected?'已联网：'+s.ssid+' · '+s.ip:'网络状态：'+s.network_mode;renderHotspot(s);$('endpoint').textContent='http://'+(s.wifi_connected?s.ip:s.ap_ip)+'/mcp';const es=s.event_storage;$('storageStatus').textContent=(es.available?'缓存可用':'缓存不可用：'+es.error)+' · 待补传 '+es.pending_records+'/'+es.max_records+' · 覆盖 '+es.lost_records+' · 损坏 '+es.corrupt_records+' · 写入失败 '+es.write_failures_since_boot+' · '+(es.clock_synced?'已校时':'尚未校时');$('sensorMode').textContent=s.sensor_mode==='sensor'?'真实输入采样已启用':'真实输入当前未采样，请核对各端口的关闭／模拟／已接入状态'}
async function parts(){await loadChannels()}
$('networks').onchange=()=>{$('ssid').value=$('networks').value};
bind('openHotspot',async()=>{await api('/api/hotspot',{action:'open'});await status()});
$('closeHotspot').onclick=async()=>{
 $('closeHotspot').disabled=true;$('error').textContent='';
 try{
  await api('/api/hotspot',{action:'close'});
  lastDeviceStatus={...lastDeviceStatus,config_ap_open:false,setup_hotspot_always_on:false};
  renderHotspot(lastDeviceStatus);$('hotspotStatus').textContent='已安排关闭热点。';
 }catch(e){$('error').textContent=e.message;renderHotspot(lastDeviceStatus);}
};
$('keepHotspot').onchange=async()=>{
 const enabled=$('keepHotspot').checked;
 hotspotSaving=true;$('keepHotspot').disabled=true;$('error').textContent='';
 try{const result=await api('/api/hotspot',{action:'always_on',enabled});lastDeviceStatus={...lastDeviceStatus,...result};}
 catch(e){$('error').textContent=e.message;}
 finally{hotspotSaving=false;renderHotspot(lastDeviceStatus);}
};
bind('saveHotspotPassword',async()=>{const p=$('hotspotPassword').value;if(new TextEncoder().encode(p).length<8)throw Error('请输入8～63字节热点密码');await api('/api/hotspot',{action:'password',password:p});$('hotspotPassword').value='';$('hotspotStatus').textContent='密码已保存，下次开启生效。'});
bind('clearHotspotPassword',async()=>{await api('/api/hotspot',{action:'password',password:''});$('hotspotStatus').textContent='下次热点不设密码。如需限制开放时间，请关闭热点常开。'});
bind('saveAdminAuth',async()=>{const enabled=$('adminAuth').checked;await api('/api/security',{enabled,username:$('adminUser').value,password:$('adminPass').value});$('adminPass').value='';$('adminAuthStatus').textContent=enabled?'已开启，请使用设置的账号密码重新登录':'已关闭，无需登录';if(enabled)location.reload()});
bind('saveParts',async()=>{await saveChannelEditor();$('physical').checked=false;$('outputEnabled').checked=false;await status()});
bind('press',async()=>{$('result').textContent=JSON.stringify(await simulateSelected(),null,2)});
bind('release',async()=>{await tool('simulate_channel_input',{channel:Number($('channel').value),value:0,unit:'adc_raw'})});
bind('sensors',async()=>{await tool('set_input_enabled',{enabled:$('physical').checked});await status()});
bind('saveOutput',async()=>{await tool('set_output_enabled',{enabled:$('outputEnabled').checked,external_driver_confirmed:$('outputEnabled').checked});await status()});
bind('vibrate',async()=>{$('result').textContent=JSON.stringify(await runVibration(),null,2)});bind('stopVibration',async()=>{await runVibration(0)});$('channel').onchange=inputTypeChanged;
bind('showOperitPairing',async()=>{await status();if($('operitHelp').textContent)return;AIDollPairing.render($('operitPairing'),AIDollPairing.deviceConnection(lastDeviceStatus,cfg))});
bind('saveMcp',async()=>{await api('/api/mcp',{enabled:$('enabled').checked});cfg.enabled=$('enabled').checked;await status();$('mcpResult').textContent='设备 MCP 开关已保存'});
async function serverState(fill=false){const d=await api('/api/uplink',undefined,true);if(fill){$('serverURL').value=d.server_url||'';$('serverEnabled').checked=d.enabled;$('serverLocalHTTP').checked=d.local_http;$('serverUseCA').checked=d.custom_ca_saved;$('serverToken').placeholder=d.token_saved?'已保存；留空保留':'设备连接令牌'}$('serverStatus').textContent=!d.enabled?'未启用服务器上传；可由电脑采集器或 Operit 手机直接读取':d.connected?'设备已直连服务器；HTTP '+d.last_http_status:d.error?'等待连接：'+d.error:'正在连接服务器…'}
bind('fillServerPairing',async()=>{const d=JSON.parse($('serverPairing').value);if(!d.server_url||!d.device_token)throw Error('请粘贴服务器生成的完整配置');$('serverURL').value=d.server_url;$('serverToken').value=d.device_token;$('serverEnabled').checked=true;$('serverLocalHTTP').checked=d.server_url.startsWith('http://');$('serverPairing').value=''});
bind('saveServer',async()=>{const d={enabled:$('serverEnabled').checked,server_url:$('serverURL').value.trim(),device_token:$('serverToken').value.trim(),local_http:$('serverLocalHTTP').checked};if(!$('serverUseCA').checked)d.root_ca='';else if($('serverCA').value.trim())d.root_ca=$('serverCA').value.trim();await api('/api/uplink',d);$('serverToken').value='';$('serverCA').value='';await serverState(true)});
bind('checkServer',()=>serverState());serverState(true).catch(e=>{$('serverStatus').textContent=e.message});
(async()=>{try{cfg=await api('/api/setup');sessionStorage.setItem('aidoll_setup_token',cfg.token);$('token').textContent=cfg.token;$('adminAuth').checked=cfg.auth_enabled;$('adminUser').value=cfg.admin_user||'admin';$('adminAuthStatus').textContent=cfg.auth_enabled?'已开启登录保护':'免登录，保护已关闭';$('enabled').checked=cfg.enabled;await parts();const v=await updateChannelReadings();$('physical').checked=v.physical_inputs_enabled;$('outputEnabled').checked=v.physical_outputs_enabled;await status()}catch(e){$('error').textContent=e.message}setInterval(async()=>{if(polling)return;polling=true;try{await status()}catch(e){wifiFeedback.disconnected();renderGen2Hardware();$('state').textContent='连接已中断。如刚配网成功，请切回家庭网络访问设备。';$('deviceIP').textContent='尚未确认（连接中断）';$('deviceIP').removeAttribute('href');$('endpoint').textContent='连接中断，请重新确认设备地址'}finally{polling=false}},2500)})();
</script><script src="/ota-manager.js"></script></html>)HTML";
