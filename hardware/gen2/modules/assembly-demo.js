const get = id => document.getElementById(id);
const canvas = get("screen");
const ctx = canvas.getContext("2d");
const nav = get("nav");
const controls = get("actions");
const ink = "#eeeefe", soft = "#c0c2de", mint = "#a1f5dc", purple = "#a79be8", quiet = "#37395f", alertColor = "#f6b5bf";
let current, signal, pending = [], audioContext;

function text(str, x, y, size = 25, color = ink) {
  ctx.font = size + 'px "Microsoft YaHei", sans-serif';
  ctx.fillStyle = color;
  ctx.textAlign = "center";
  ctx.textBaseline = "middle";
  ctx.fillText(str, x, y);
}
function box(x, y, w, h, color = quiet) {
  ctx.beginPath();
  ctx.roundRect(x, y, w, h, 13);
  ctx.fillStyle = color;
  ctx.fill();
}
function circle(x, y, r, color) {
  ctx.beginPath();
  ctx.arc(x, y, r, 0, Math.PI * 2);
  ctx.fillStyle = color;
  ctx.fill();
}
function plot(points, color, width = 5) {
  ctx.beginPath();
  for (const [i, [x, y]] of points.entries()) {
    if (i) ctx.lineTo(x, y);
    else ctx.moveTo(x, y);
  }
  ctx.lineWidth = width;
  ctx.strokeStyle = color;
  ctx.stroke();
}
function report(message) {
  get("status").textContent = message;
  canvas.setAttribute("aria-label", message);
  paint();
}
function later(handler, ms) {
  pending.push(setTimeout(handler, ms));
}
function button(title, handler) {
  const b = document.createElement("button");
  b.type = "button";
  b.textContent = title;
  b.onclick = handler;
  controls.append(b);
  return b;
}
function playTone() {
  if (!window.AudioContext) return;
  audioContext ||= new AudioContext();
  audioContext.resume().then(() => {
    if (current !== "audio") return;
    const at = audioContext.currentTime;
    const osc = audioContext.createOscillator();
    const amp = audioContext.createGain();
    osc.frequency.setValueAtTime(440, at);
    osc.frequency.setValueAtTime(587, at + .17);
    amp.gain.setValueAtTime(.0001, at);
    amp.gain.exponentialRampToValueAtTime(.045, at + .03);
    amp.gain.exponentialRampToValueAtTime(.0001, at + .38);
    osc.connect(amp).connect(audioContext.destination);
    osc.start(at);
    osc.stop(at + .4);
  }).catch(() => {});
}

const demos = {
  body() {
    signal = {pressed:[false,false,false,false], channel:0};
    for (let i=0; i<4; i++) {
      const b = button("按／松 CH"+i, () => {
        signal.pressed[i] = !signal.pressed[i];
        signal.channel = i;
        b.setAttribute("aria-pressed", String(signal.pressed[i]));
        report("CH"+i+(signal.pressed[i]?" 按下，电压下降。":" 松开，电压回升。"));
      });
      b.setAttribute("aria-pressed","false");
    }
  },
  heartbeat() {
    signal = {beat:0, sequence:0};
    button("播放双拍", () => {
      const sequence = ++signal.sequence;
      const step = (beat, title) => {
        if (signal.sequence !== sequence) return;
        signal.beat = beat;
        report(title);
      };
      step(1,"第一拍 · 较强");
      later(() => step(0,"两拍间隔"), 160);
      later(() => step(2,"第二拍 · 较轻"), 330);
      later(() => step(0,"双拍结束，马达停止。"), 565);
    });
    button("停止", () => {signal.sequence++; signal.beat=0; report("马达停止。")});
  },
  audio() {
    signal = {play:false, mic:false};
    button("播放提示音", () => {
      signal.play = true;
      report("播放本地生成的低音量提示音。");
      playTone();
      later(() => {signal.play=false; paint()}, 460);
    });
    button("模拟讲话", () => {
      signal.mic = !signal.mic;
      report(signal.mic?"左声道出现示意电平。":"左声道回到安静状态。");
    });
  },
  heater() {
    signal = {enabled:false,fault:false};
    button("模拟有效使能", () => {
      signal.enabled = !signal.fault;
      report(signal.enabled?"控制逻辑允许输出。":"探头故障，输出保持关闭。");
    });
    button("模拟探头断开", () => {
      signal.fault=true; signal.enabled=false; report("探头断开，输出已撤销。");
    });
    button("恢复探头", () => {
      signal.fault=false; signal.enabled=false; report("探头已恢复。输出继续关闭，等待新的使能。");
    });
  },
  motion() {
    signal = {enabled:true, angle:90};
    const angle = aim => {
      if (signal.enabled) signal.angle = aim;
      report(signal.enabled?"示意目标 "+aim+"°。":"EN 已撤销，角度指令被忽略。");
    };
    button("回中位", () => angle(90));
    button("小幅转动", () => angle(signal.angle===110?75:110));
    button("切换 EN", () => {
      signal.enabled = !signal.enabled;
      report(signal.enabled?"控制使能恢复。":"EN 已撤销，停止发 PWM。");
    });
  },
  hub8() {
    signal = {channel:-1, fault:false, read:0};
    for (let i=0; i<8; i++) button("CH"+i, () => {
      signal.channel = i;
      const call = ++signal.read;
      report(signal.fault&&i===3?"CH3 模拟故障，复位扩展器。":"单独选通 CH"+i+"，读取示意设备 0x48。");
      later(() => {
        if (signal.read!==call) return;
        signal.channel=-1;
        report("CH"+i+" 已关闭，可继续读取其他通道。");
      }, 1050);
    });
    button("切换 CH3 故障", () => {
      signal.fault = !signal.fault;
      report(signal.fault?"已注入 CH3 故障，分别试 CH3 和另一通道。":"CH3 恢复。");
    });
  },
  uart() {
    signal = {fifo:false, a:0, b:0, broken:false};
    button("初始化 FIFO", () => {
      signal.fifo=true; signal.a=0; signal.b=0; signal.broken=false; report("两路 FIFO 已启用并清空。");
    });
    for (const q of ["a","b"]) button("发送 "+q.toUpperCase(), () => {
      if (!signal.fifo) return report("请先初始化两路 FIFO。");
      if (q==="b" && signal.broken) return report("B 路空口 BREAK 已过滤，A 路继续收包。");
      signal[q]++;
      report("串口 "+q.toUpperCase()+" 收到一组示意数据。");
    });
    button("模拟 B 空口", () => {signal.broken=true; report("B 空口产生示意 BREAK，试发 A。")});
  },
  camera() {
    signal = {on:false, captured:false};
    button("开启", () => {signal.on=true; report("CAM_EN 有效，示意摄像头上电。")});
    button("拍一张", () => {
      signal.captured=signal.on;
      report(signal.on?"显示一张示意 640 × 480 JPEG。":"请先开启摄像头。");
    });
    button("关闭", () => {signal.on=false; signal.captured=false; report("示意摄像头断电。")});
  },
  eyes() {
    signal = {awake:true, shift:0, blink:false};
    for (const [label,value] of [["向左",-1],["看正前",0],["向右",1]]) button(label, () => {
      signal.shift=value; signal.awake=true; report("双眼"+label+"。");
    });
    button("眨眼", () => {
      signal.awake=true; signal.blink=true; report("双眼闭合。");
      later(() => {signal.blink=false; if (signal.awake) report("双眼睁开。")}, 245);
    });
    button("睡／醒", () => {
      signal.awake=!signal.awake;
      signal.blink=false;
      report(signal.awake?"双眼亮起。":"进入睡眠，背光熄灭。");
    });
  }
};

function paint() {
  ctx.clearRect(0,0,720,360);
  switch(current){
    case "body":
      signal.pressed.forEach((v,i) => {
        const x=100+i*173;
        box(x-36,65,72,201);
        box(x-36,v?191:103,72,v?75:163,i===signal.channel?mint:purple);
        text("CH"+i,x,298,28);
      });
      text("按下时采样电压下降",360,339,22,soft);
      break;
    case "heartbeat":
      box(78,94,564,165);
      plot([[105,190],[170,190],[207,135],[236,222],[258,190],[320,190],[351,154],[376,208],[398,190],[615,190]],soft,4);
      if(signal.beat===1) circle(207,135,16,mint);
      if(signal.beat===2) circle(351,154,12,mint);
      text("较强",207,294,22,soft);
      text("较轻",351,294,22,soft);
      break;
    case "audio":
      for(const [i,active] of [signal.play,signal.mic].entries()){
        const y=120+i*145;
        box(85,y-57,550,112);
        const wave=Array.from({length:100},(_,x)=>[146+x*4.35,y+16+(active?26*Math.sin(x*.63)*Math.sin(x*.045)**2:0)]);
        plot(wave,active?mint:purple,4);
        text(i?"左声道拾音":"扬声器",360,y-32,23,soft);
      }
      break;
    case "heater":
      box(78,85,258,170);
      box(384,85,258,170,signal.enabled?"#713e57":quiet);
      text("探头",207,128,23,soft);
      text(signal.fault?"断开":"接好",207,187,37,signal.fault?alertColor:ink);
      text("输出",513,128,23,soft);
      text(signal.enabled?"允许":"关闭",513,187,37,signal.enabled?alertColor:mint);
      break;
    case "motion": {
      circle(360,169,102,quiet);
      circle(360,169,68,"#4e4d7a");
      const r=(signal.angle-90)*Math.PI/70;
      const x=77*Math.cos(r), y=77*Math.sin(r);
      plot([[360-x,169-y],[360+x,169+y]],signal.enabled?mint:soft,11);
      circle(360,169,10,purple);
      text(signal.angle+"° · "+(signal.enabled?"EN 有效":"PWM 已关"),360,306,28);
      break;
    }
    case "hub8":
      for(let i=0;i<8;i++){
        const x=78+(i%4)*153, y=90+Math.floor(i/4)*114;
        box(x,y,104,74,signal.channel===i?mint:signal.fault&&i===3?"#713e57":quiet);
        text("CH"+i,x+52,y+37,25,signal.channel===i?"#222342":ink);
      }
      text(signal.channel<0?"所有通道关闭":"只打开 CH"+signal.channel,360,330,24,soft);
      break;
    case "uart":
      for(const [i,q] of ["a","b"].entries()){
        const x=78+i*300;
        box(x,85,265,181);
        text("通道 "+q.toUpperCase(),x+132,125,26);
        text(i&&signal.broken?"BREAK":signal[q]+" 组",x+132,186,34,i&&signal.broken?alertColor:mint);
        text(signal.fifo?"FIFO 已启用":"FIFO 未启用",x+132,234,22,soft);
      }
      break;
    case "camera":
      box(144,40,432,278);
      if (signal.captured){
        box(167,62,386,235,"#b9b6f4");
        circle(457,128,42,"#fff0b5");
        ctx.beginPath();ctx.moveTo(167,297);ctx.lineTo(329,140);ctx.lineTo(453,297);ctx.fillStyle="#53549b";ctx.fill();
        ctx.beginPath();ctx.moveTo(327,297);ctx.lineTo(449,183);ctx.lineTo(553,297);ctx.fillStyle="#236a76";ctx.fill();
        text("模拟 JPEG",277,264,24,"#fff");
      } else text(signal.on?"就绪 · 等待取图":"摄像头关闭",360,174,30,soft);
      break;
    case "eyes":
      for(const x of [221,499]){
        circle(x,172,103,quiet);
        if(!signal.awake){circle(x,172,91,"#18192f");continue}
        ctx.save();
        ctx.translate(x,172);
        ctx.scale(1,signal.blink ? .095 : 1);
        const shift=26*signal.shift;
        circle(0,0,91,"#faf6f1");circle(shift,0,54,"#8a85d3");circle(shift,0,33,"#2e315b");
        circle(shift-16,-21,12,"white");circle(shift+19,21,6,"#dce6ff");
        ctx.restore();
      }
      text(signal.awake?"双屏联动示意":"背光关闭",360,321,24,soft);
      break;
  }
}

function link(label, href) {
  const a=document.createElement("a");
  a.textContent=label;
  a.href=href;
  return a;
}
function select(id) {
  pending.forEach(clearTimeout);
  pending=[];
  current=id;
  const m=modules[id];
  get("title").textContent=m.name;
  get("desc").textContent=m.desc;
  for(const b of nav.children){
    if(b.dataset.id===id) b.setAttribute("aria-current","true");
    else b.removeAttribute("aria-current");
  }
  controls.replaceChildren();
  demos[id]();
  const board=get("board");
  const caption=document.createElement("figcaption");
  const figureLink=link("",m.image), image=document.createElement("img");
  image.src=m.image;
  image.alt=m.name+"布线或接线图";
  figureLink.append(image);
  board.replaceChildren(figureLink,caption);
  caption.textContent=id==="camera"?"台架接线与安装尺寸":"接线以表和板标为准。";
  get("wires").replaceChildren(...m.wires.map(([port,pins])=>{
    const tr=document.createElement("tr");
    for(const value of [port,pins]){const td=document.createElement("td");td.textContent=value;tr.append(td)}
    return tr;
  }));
  get("steps").replaceChildren(...m.steps.map(step=>{
    const li=document.createElement("li");li.textContent=step;return li;
  }));
  get("observe").textContent=m.observe;
  get("refs").replaceChildren(link("模块设计与物料",id+"-reva/README.md"));
  if(m.extra)get("refs").append(link(...m.extra));
  report("请选择演示动作。");
}
for(const [id,m] of Object.entries(modules)){
  const b=document.createElement("button");
  b.type="button"; b.dataset.id=id;b.textContent=m.name;
  b.onclick=()=>{select(id);history.replaceState(null,"","#"+id)};
  nav.append(b);
}
const page=location.hash.slice(1);
select(Object.hasOwn(modules,page)?page:"eyes");
