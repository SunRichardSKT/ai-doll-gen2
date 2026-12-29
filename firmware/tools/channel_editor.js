// Shared by the ESP32 portal and the computer page; labels are always rendered as text.
let channelDraft=[],channelCapabilities={};
const channelTypeLabels={pressure:'压力输入',wetness:'擦眼泪感应片',temperature:'温度输入',vibration:'振动输出',motion:'姿态与摇晃',light:'单色灯输出',switch:'开关输入'};
const channelDriverLabels={simulation:'仅模拟',mux_adc:'ADS1115 压力输入',gpio_adc:'独立 ADC',gpio_pwm:'独立 GPIO PWM',ds18b20:'DS18B20 数字温度',lis3dh:'LIS3DH 加速度',gpio_switch:'干接点开关'};

function resistiveDefaults(type){
 return type==='temperature'?{model:'ntc',r25_ohm:10000,beta:3435,pull_down_ohm:10000,series_ohm:4700,supply_mv:3300,offset_c:0,change_c:1,sample_ms:1000,report_ms:30000}:
  type==='wetness'?{wet_threshold:500,dry_threshold:250,hold_ms:600,dry_ms:1000,pressure_channel:channelDraft.find(c=>c.type==='pressure')?.channel??0}:{};
}
const isOutput=c=>c.type==='vibration'||c.type==='light';
const portModeLabels={off:'关闭',simulation:'模拟',connected:'已接入'};
function portMode(c){return c.mode||(!c.enabled?'off':c.driver==='simulation'?'simulation':'connected');}
function readChannelDraft(){
 return channelDraft.map(c=>{
  const type=$('type'+c.channel).value,driver=$('driver'+c.channel).value;
  const mode=$('portMode'+c.channel)?.value||portMode(c);
  const result={channel:c.channel,name:$('part'+c.channel).value,type,driver,enabled:mode!=='off',mode,
   options:JSON.parse($('options'+c.channel).value||'{}')};
  if(driver==='mux_adc')result.mux_port=Number($('binding'+c.channel).value);
  if(['gpio_adc','gpio_pwm','ds18b20','gpio_switch'].includes(driver))result.gpio=Number($('binding'+c.channel).value);
  if(driver==='lis3dh')result.address=Number($('binding'+c.channel).value);
  if(driver==='ds18b20')result.rom=$('rom'+c.channel).value.trim();
  return result;
 });
}
function fillChannelSelects(){
 for(const id of ['channel','vibrationChannel']){
  const select=$(id);if(!select)continue;const previous=select.value;select.replaceChildren();
  for(const c of channelDraft.filter(c=>c.enabled&&(id==='vibrationChannel'?c.type==='vibration':!isOutput(c))))
   select.add(new Option('CH'+c.channel+' · '+c.name+' · '+(channelTypeLabels[c.type]||c.type),c.channel));
  if(Array.from(select.options).some(o=>o.value===previous))select.value=previous;
 }
 for(const id of ['vibrate','stopVibration'])if($(id))$(id).disabled=!$('vibrationChannel').options.length;
 inputTypeChanged();
}
function inputTypeChanged(){
 const c=channelDraft.find(c=>c.channel===Number($('channel').value));
 const temp=c&&c.type==='temperature',motion=c?.type==='motion',contact=['switch','wetness'].includes(c?.type),input=$('pressure');
 input.min=temp?(c.driver==='ds18b20'?-55:-20):0;input.max=temp?(c.driver==='ds18b20'?125:80):motion?4:contact?1:4095;input.step=(temp||motion)?0.1:1;
 input.value=temp?32:motion?2:contact?1:3200;if($('inputUnit'))$('inputUnit').textContent=temp?'模拟温度（℃）':motion?'模拟摇晃（g）':contact?(c.type==='wetness'?'模拟湿润（0 干／1 湿）':'模拟开关（0 开／1 合）'):'压力原始值（0 表示释放）';
 if($('release'))$('release').disabled=!c||c.type!=='pressure';
}
function renderChannelEditor(){
 if(!document.getElementById('channelLayout')){const style=document.createElement('style');style.id='channelLayout';style.textContent='@media(max-width:600px){#parts{grid-template-columns:minmax(0,1fr)}}';document.head.append(style)}
 $('parts').replaceChildren();
 for(const c of channelDraft){
  const box=document.createElement('div');box.className='channel-card';
  const title=document.createElement('strong');title.textContent='CH'+c.channel;box.append(title);
  const name=document.createElement('input');name.id='part'+c.channel;name.name='channel_name';name.value=c.name;name.maxLength=96;name.setAttribute('aria-label','CH'+c.channel+' 部位或用途');box.append(name);
  const state=document.createElement('select');state.id='portMode'+c.channel;state.setAttribute('aria-label','CH'+c.channel+' 端口状态');
  for(const [value,label] of Object.entries(portModeLabels))state.add(new Option(label,value));state.value=portMode(c);box.append(state);
  const save=document.createElement('button');save.textContent='保存此端口';save.type='button';save.id='savePort'+c.channel;
  save.disabled=channelCapabilities.port_state_model!=='per_port_v1'||isOutput(c);
  save.onclick=async()=>{save.disabled=true;try{
   const result=await tool('set_channel_state',{channel:c.channel,mode:state.value,name:name.value});
   channelDraft=result.channels;renderChannelEditor();if($('saved'))$('saved').textContent='端口状态已保存；阈值、校准和其他端口保持原样，重启后保留。';
  }catch(e){$('error').textContent=e.message;save.disabled=false;}};box.append(save);
  const hardware=document.createElement('details'),hardwareTitle=document.createElement('summary');hardwareTitle.textContent='硬件高级设置';hardware.append(hardwareTitle);box.append(hardware);
  const type=document.createElement('select');type.id='type'+c.channel;type.setAttribute('aria-label','CH'+c.channel+' 类型');
  for(const t of channelCapabilities.types)type.add(new Option(channelTypeLabels[t.type]||t.type,t.type));type.value=c.type;hardware.append(type);
  const driver=document.createElement('select');driver.id='driver'+c.channel;driver.setAttribute('aria-label','CH'+c.channel+' 接口');
  for(const d of channelCapabilities.types.find(t=>t.type===c.type).drivers)driver.add(new Option(channelDriverLabels[d]||d,d));driver.value=c.driver;hardware.append(driver);
  const bindingLabel=document.createElement('label'),binding=document.createElement('input');binding.id='binding'+c.channel;binding.type='number';binding.step=1;binding.value=c.mux_port??c.gpio??c.address??0;
  const caption=document.createElement('span');bindingLabel.append(caption,binding);hardware.append(bindingLabel);
  const romBox=document.createElement('div'),romLabel=document.createElement('label'),rom=document.createElement('input');
  rom.id='rom'+c.channel;rom.value=c.rom||'';rom.maxLength=16;rom.style.fontFamily='monospace';rom.setAttribute('aria-label','CH'+c.channel+' 探头地址');romLabel.append(document.createTextNode('探头地址（16 位十六进制）'),rom);romBox.append(romLabel);
  const scan=document.createElement('button'),found=document.createElement('select'),scanNote=document.createElement('small');scan.type='button';scan.textContent='扫描数字温度探头';found.setAttribute('aria-label','CH'+c.channel+' 扫描到的探头');found.add(new Option('扫描后选择地址',''));romBox.append(scan,found,scanNote);hardware.append(romBox);
  found.onchange=()=>{if(found.value)rom.value=found.value};
  scan.onclick=async()=>{scan.disabled=true;try{const result=await tool('scan_input_devices',{driver:'ds18b20',gpio:Number(binding.value)});found.replaceChildren(new Option('选择探头地址',''));for(const probe of result.devices)found.add(new Option(probe.rom,probe.rom));scanNote.textContent=result.devices.length?'找到 '+result.devices.length+' 个探头；选择地址并保存。':'未发现探头，请检查外部 3.3V 供电、上拉和接线。';if(result.truncated)scanNote.textContent+=' 扫描达到上限。'}catch(e){scanNote.textContent=e.message}finally{scan.disabled=false}};
  const updateBinding=()=>{caption.textContent=driver.value==='mux_adc'?'ADS1115 逻辑端口（0～7）':driver.value==='lis3dh'?'I²C 地址（24 或 25，SDA6 / SCL7）':'GPIO 编号';bindingLabel.hidden=driver.value==='simulation';romBox.hidden=driver.value!=='ds18b20';};updateBinding();
  const enabled=document.createElement('input');enabled.type='checkbox';enabled.id='channelEnabled'+c.channel;enabled.checked=c.enabled;enabled.hidden=true;hardware.append(enabled);
  const advanced=document.createElement('details'),summary=document.createElement('summary'),options=document.createElement('textarea');summary.textContent='阈值 / 温度参数';options.id='options'+c.channel;options.value=JSON.stringify(c.options||{},null,2);options.rows=5;advanced.append(summary,options);hardware.append(advanced);
  const remove=document.createElement('button');remove.type='button';remove.textContent='移除此通道';remove.disabled=channelDraft.length<=1;
  remove.onclick=()=>{try{channelDraft=readChannelDraft().filter(x=>x.channel!==c.channel);renderChannelEditor()}catch(e){$('error').textContent=e.message}};hardware.append(remove);
  driver.onchange=()=>{try{
   if(driver.value==='simulation')state.value='simulation';
   if(driver.value==='gpio_adc'||driver.value==='ds18b20')binding.value=1;if(driver.value==='gpio_pwm')binding.value=c.type==='light'?20:10;
   if(driver.value==='lis3dh')binding.value=24;if(driver.value==='gpio_switch')binding.value=21;
   const current=JSON.parse(options.value||'{}');
   if(driver.value==='ds18b20'){options.value=JSON.stringify({model:'ds18b20',offset_c:current.offset_c??0,sample_ms:Math.max(1000,current.sample_ms??1000),report_ms:Math.max(1000,current.report_ms??30000)},null,2)}
   else if(current.model==='ds18b20')options.value=JSON.stringify({offset_c:current.offset_c??0,sample_ms:current.sample_ms??1000,report_ms:current.report_ms??30000},null,2);
   if(c.type==='motion')options.value=JSON.stringify({shake_threshold_g:.6,cooldown_ms:2000,sample_ms:40},null,2);
   if(c.type==='switch')options.value=JSON.stringify({active_low:true,debounce_ms:40},null,2);
   updateBinding();
  }catch(e){$('error').textContent=e.message}};
  type.onchange=()=>{try{channelDraft=readChannelDraft();const next=channelDraft.find(x=>x.channel===c.channel);const analog=['temperature','wetness','pressure'].includes(next.type)&&channelCapabilities.types.find(t=>t.type===next.type)?.drivers.includes('mux_adc');const port=c.mux_port;
   next.driver=analog&&Number.isInteger(port)?'mux_adc':'simulation';next.mode='off';next.enabled=false;next.options=resistiveDefaults(next.type);delete next.mux_port;delete next.gpio;delete next.address;delete next.rom;if(next.driver==='mux_adc')next.mux_port=port;
   if(next.type==='wetness')next.options.pressure_channel=channelDraft.find(x=>x.channel!==next.channel&&x.type==='pressure')?.channel??0;renderChannelEditor()}catch(e){$('error').textContent=e.message}};
  $('parts').append(box);
 }
 fillChannelSelects();

 if(channelCapabilities.physical_outputs_supported===false){const section=$('vibrationChannel')?.closest('section');if(section)section.hidden=true;}
 if($('calibrationChannel'))fillCalibrationChannels();
}
async function loadChannels(){
 try{channelCapabilities=await tool('get_channel_capabilities');channelDraft=(await tool('get_channel_config')).channels;}
 catch(original){
  if(!location.pathname.endsWith('/companion'))throw original;
  const [caps,cfg]=await Promise.all([tool('get_cached_channel_capabilities'),tool('get_cached_channel_config')]);
  if(!caps.types||!cfg.channels){$('addChannel').disabled=true;$('saveParts').disabled=true;throw original;}
  channelCapabilities=caps;channelDraft=cfg.channels;renderChannelEditor();
  installDeveloperOptions();
  for(const section of [$('parts').closest('section')])for(const input of section.querySelectorAll('input,select,textarea,button'))input.disabled=true;
  $('saved').textContent='设备离线，显示电脑保存的只读配置。重新连接后重新打开此页即可编辑。';
  return;
 }
 renderChannelEditor();
 if(channelCapabilities.retired_channel_count&&$('partResult'))$('partResult').textContent='已停用 '+channelCapabilities.retired_channel_count+' 个本固件不支持的旧扩展通道，原配置已保留；现有输入配置继续保留。';
 $('addChannel').onclick=()=>{try{channelDraft=readChannelDraft();const id=Array.from({length:channelCapabilities.max_channels},(_,i)=>i).find(i=>!channelDraft.some(c=>c.channel===i));if(id===undefined)throw Error('已达到逻辑通道上限');channelDraft.push({channel:id,name:'CH'+id,type:'pressure',driver:'simulation',enabled:true,options:{}});channelDraft.sort((a,b)=>a.channel-b.channel);renderChannelEditor()}catch(e){$('error').textContent=e.message}};
 await installSensorExperience();
}
async function saveChannelEditor(){
 const saved=await tool('set_channel_config',{schema_version:1,channels:readChannelDraft()});channelDraft=saved.channels;renderChannelEditor();
 if($('partResult'))$('partResult').textContent='硬件配置已保存；按各端口状态采样，物理输出保持关闭。';
 if($('saved'))$('saved').textContent='硬件配置已保存；按各端口状态采样，物理输出保持关闭。';
}
async function simulateSelected(){
 const c=channelDraft.find(c=>c.channel===Number($('channel').value));if(!c)throw Error('请先配置一个输入通道');
 return tool('simulate_channel_input',{channel:c.channel,value:Number($('pressure').value),unit:c.type==='temperature'?'degC':c.type==='motion'?'g':['switch','wetness'].includes(c.type)?'boolean':'adc_raw'});
}

async function runVibration(intensity=null){
 if(!$('vibrationChannel').options.length)throw Error('请先添加震动输出通道并保存');
 return tool('set_vibration',{channel:Number($('vibrationChannel').value),intensity:intensity??Number($('intensity').value),duration_ms:intensity===0?1:Number($('duration').value)});
}
async function updateChannelReadings(){
 const d=await tool('read_channel_values');
 if($('values'))$('values').textContent=d.values.map(v=>'CH'+v.channel+' '+v.name+' · '+(channelTypeLabels[v.type]||v.type)+' · '+(v.value==null?'暂无有效值':v.value+' '+v.unit)+' · '+v.source+' / '+v.quality).join('\n');
 const selected=channelDraft.find(c=>c.channel===Number($('channel').value));
 $('press').disabled=!selected||portMode(selected)!=='simulation';
 $('release').disabled=!selected||selected.type!=='pressure'||$('press').disabled;
 renderDiagnostics(d);
 if($('calibrationReadings')&&latestCalibration?.capturing){const value=d.values.find(v=>v.channel===Number($('calibrationChannel').value));$('calibrationReadings').textContent=value?'本阶段实时读数：'+(value.value??'无有效值')+' '+value.unit+' · '+value.source+' / '+value.quality:'';}
 return d;
}

let pressureBanksEdited = false;
function renderGen2Hardware(hardware) {
 const imu = hardware?.imu;
 const valid = !!imu?.valid;
 const tilted = valid && Number.isFinite(imu.inclination_deg);
 $('tiltValue').textContent = tilted ? imu.inclination_deg.toFixed(1) : '—';
 $('gen2Imu').textContent = valid ? (tilted ? '板面倾角' : '当前加速度不适合估算倾角') : '暂无有效姿态读数' + (imu?.error ? ' · 错误码 ' + imu.error : '');
 const axes = values => valid && Array.isArray(values) ? values.map(value => value.toFixed(2)).join(' / ') : '—';
 $('accelValue').textContent = axes(imu?.accel_g);
 $('gyroValue').textContent = axes(imu?.gyro_deg_s);
 const dial = $('tiltDial');
 dial.dataset.valid = String(tilted);
 if (tilted) dial.style.setProperty('--tilt',imu.inclination_deg+'deg');
 if (!hardware) {
  $('gen2Bus').textContent='暂无扩展总线状态';
  return;
 }
 $('gen2Bus').textContent = 'I²C ' + (hardware.external_i2c_ready ? '已初始化' : '未初始化') +
  ' · 异常 ' + hardware.external_i2c_errors + ' 次 · 恢复复位 ' + hardware.hub_resets + ' 次';
 if (!pressureBanksEdited && hardware.pressure_banks?.length === 2) {
  for (const [index, bank] of hardware.pressure_banks.entries()) {
   $('gen2Address' + index).value = bank.address;
   $('gen2Hub' + index).value = bank.mux_address ?? 0;
   $('gen2HubPort' + index).value = bank.channel ?? 0;
   $('gen2HubPort' + index).disabled = !bank.mux_address;
  }
  $('gen2BankFields').disabled = false;
 }
}

const benchQuality = {
 off:'未采集', waiting:'等待采样', stale:'读数过期', i2c_unavailable:'总线未初始化',
 ads1115_start_failed:'启动失败', ads1115_read_failed:'读取失败', ads1115_timeout:'转换超时',
 ads1115_config_changed:'配置变化', disconnected:'连接中断'
};
const heartbeatStates = {
 idle:'等待按键', playing:'双拍中', interval:'组间等待', done:'已完成', cancelled:'已取消',
 driver_fault:'驱动故障', power_fault:'端口供电故障', bus_reset:'总线已复位', wrong_chip:'驱动型号不符',
 busy:'驱动忙', i2c:'未收到驱动响应', timeout:'驱动超时', mode_lost:'驱动模式变化',
 start_unconfirmed:'启动未确认',stop_unconfirmed:'停止未确认，请断电检查'
};
let benchLast=null, benchBusy=false, benchRevision=0;
function drawBench(hw) {
 benchLast=hw;
 const fault=hw?.power_fault;
 $('boardId').textContent=hw ? (hw.carrier || 'S3')+' · '+hw.chip : '离线';
 $('railStatus').textContent=hw ? (fault?'检测到故障':'未触发') : '—';
 const line=hw?.sda_low || hw?.scl_low;
 $('lineStatus').textContent=!hw?'—':!hw.external_i2c_ready?'未初始化':line ?
   [hw.sda_low?'SDA 低':'',hw.scl_low?'SCL 低':''].filter(Boolean).join(' / ') : '空闲 · 累计异常 '+hw.external_i2c_errors;
 $('ramCheck').textContent=hw ? [hw.flash_bytes,hw.psram_heap_bytes].map(x=>x?(x/1048576).toFixed(1)+' MiB':'未检出').join(' / '):'—';
 const aux=hw?.expander;
 $('auxPins').textContent=aux?.valid ? Array.from({length:6},(_,i)=>(aux.inputs>>i)&1).join(' ') : aux?'无读数':'—';
 const warnings=[];
 if(!hw)warnings.push('未收到核心数据，已清空本页读数。');
 else{
  if(fault)warnings.push('请断电检查各模块供电。');
  if(line)warnings.push('总线电平低，若持续出现，请断电检查共享总线线束。');
  if(hw.flash_bytes!==16777216 || !hw.psram_heap_bytes)warnings.push('请核对 N16R8 型号与固件配置。');
  if(aux && !aux.valid)warnings.push('U17 暂无有效数据，累计异常 '+aux.errors+' 次。');
  if(hw.imu?.stalled)warnings.push('BMI270 数据停止更新，正在重试。');
 }
 $('benchAlert').textContent=warnings.join(' ');
 const imu=hw?.imu;
 const face=imu?.orientation;
 $('poseFace').textContent=!imu?.valid?'无有效数据':!imu.stable?'移动或尚未稳定':face==='oblique'?'斜放':face+' 朝上';
 $('poseDelta').textContent=Number.isFinite(imu?.relative_deg)?imu.relative_deg.toFixed(1)+'°':
   !hw?'—':imu?.reference_saved?'等待稳定':'未记录';
 $('poseSave').disabled=!imu?.stable;
 $('poseClear').disabled=!imu?.reference_saved;
 const hb=hw?.heartbeat_bench;
 $('heartSection').hidden=!hb;
 $('heartResult').textContent=hb?(heartbeatStates[hb.state]||hb.state)+' · 已完成 '+hb.pairs+' 组':'';
 $('benchRoutes').textContent=(hw?.pressure_banks||[]).map((bank,i)=>
   (i?'B':'A')+' · 0x'+bank.address.toString(16)+(bank.mux_address?' 经 0x'+bank.mux_address.toString(16)+' / CH'+bank.channel:' 直连')).join('　');
 const running=hw?.inspection_ms>0;
 $('inspectStart').disabled=!hw || running || !!fault;
 $('inspectStop').disabled=!running;
 $('inspectExport').disabled=!hw?.ports?.some(p=>p.samples||p.failures);
 $('inspectClock').textContent=!hw?'离线':running?'剩余 '+Math.ceil(hw.inspection_ms/1000)+' 秒':
   hw.ports.some(p=>p.samples||p.failures)?'已结束 · 保留本轮统计':'仅显示已启用端口';
 for(let i=0;i<8;i++){
  const row=hw?.ports?.[i], el=$('benchPort'+i);
  const ok=row?.quality==='ok' && Number.isFinite(row.raw) && Number.isFinite(row.mv);
  el.dataset.state=ok?'ok':!row||['off','waiting'].includes(row.quality)?'idle':'bad';
  el.querySelector('b').textContent=ok?String(row.raw):benchQuality[row?.quality||'disconnected']||'读数异常';
  el.querySelector('progress').value=ok?row.raw:0;
  el.querySelector('.voltage').textContent=ok?row.mv+' mV':'— mV';
  el.querySelector('.range').textContent=(row?.samples?'范围 '+row.min_raw+'–'+row.max_raw:'范围 —')+
    (row?.failures?' · 异常 '+row.failures+' 次':'');
 }
}
async function refreshBench(name='get_gen2_live',args={}) {
 const poll=name==='get_gen2_live';
 if(poll&&(benchBusy||document.hidden||$('benchPanel').hidden))return;
 const revision=++benchRevision;
 benchBusy=true;
 try{
  const result=await tool(name,args);
  if(revision!==benchRevision)return;
  $('benchFeedback').textContent=result.inspection_ms>0?'请依次按下和松开各路压力片。':'';
  drawBench(result);
 }catch(error){
  if(revision===benchRevision){
   if(poll)drawBench(null);
   $('benchFeedback').textContent=error.message;
  }
 }finally{if(revision===benchRevision)benchBusy=false;}
}
function benchCSV(hw) {
 const rows=['板,物理口,插座,地址,扩展地址,分支,有效样本,最低raw,最高raw,当前状态,当前raw,当前mV,本轮板级异常次数'];
 for(const row of hw.ports){
  const i=row.port,b=hw.pressure_banks[i>>2];
  rows.push([i<4?'A':'B',i,'J'+(i%4+2),b.address,b.mux_address,b.channel,row.samples,row.min_raw,row.max_raw,
   row.quality,row.quality==='ok'?row.raw:null,row.quality==='ok'?row.mv:null,row.failures].join(','));
 }
 return '\ufeff'+rows.join('\r\n')+'\r\n';
}
function installBench() {
 for(let i=0;i<8;i++){
  const el=document.createElement('div');
  el.className='port';el.id='benchPort'+i;
  const label=(i<4?'A':'B')+' · J'+(i%4+2)+' / 口 '+i;
  el.innerHTML='<small>'+label+'</small><b>—</b><progress value="0" max="4095" aria-label="'+label+'"></progress><small class="voltage">— mV</small><small class="range">范围 —</small>';
  $('benchPorts').append(el);
 }
 $('inspectStart').onclick=()=>refreshBench('set_gen2_inspection',{scope:$('inspectScope').value});
 $('inspectStop').onclick=()=>refreshBench('set_gen2_inspection',{scope:'off'});
 $('inspectExport').onclick=()=>{
  if(!benchLast)return;
  const link=document.createElement('a');
  link.href=URL.createObjectURL(new Blob([benchCSV(benchLast)],{type:'text/csv;charset=utf-8'}));
  link.download='Gen2-pressure-'+Date.now()+'.csv';link.click();
  setTimeout(()=>URL.revokeObjectURL(link.href),3000);
 };
 for(const [id,action] of [['poseSave','capture'],['poseClear','clear']]){
  $(id).onclick=async()=>{
   if(action==='clear'&&!confirm('清除保存的装机参考姿态？'))return;
   try{
    await tool('set_gen2_pose_reference',{action});
    $('poseFeedback').textContent=action==='clear'?'已清除参考姿态。':'已保存，重启后继续使用。';
    await refreshBench();
   }catch(error){$('poseFeedback').textContent=error.message;}
  };
 }
 for(const [id,hub] of [['directPreset',false],['hubPreset',true]]){
  $(id).onclick=()=>{
   for(const i of [0,1]){
    $('gen2Address'+i).value=hub?72:72+i;
    $('gen2Hub'+i).value=hub?112:0;
    $('gen2HubPort'+i).value=i;
   }
   $('gen2BankForm').onchange();
  };
 }
 setInterval(()=>refreshBench(),450);
}
function installGen2Hardware() {
 installBench();
 const fields = $('gen2BankFields');
 const result = $('gen2BankResult');
 for (const index of [0, 1]) {
  const channel = $('gen2HubPort' + index);
  for (let port = 0; port < 8; port++) channel.add(new Option('CH' + port, port));
 }
 $('gen2BankForm').onchange = () => {
  pressureBanksEdited = true;
  for (const index of [0, 1]) $('gen2HubPort' + index).disabled = $('gen2Hub' + index).value === '0';
  result.textContent = '接线配置待保存。';
 };
 $('gen2BankForm').onsubmit = async event => {
  event.preventDefault();
  const banks = [0, 1].map(index => {
   const address = Number($('gen2Address' + index).value);
   const mux_address = Number($('gen2Hub' + index).value);
   return mux_address ? {address, mux_address, channel: Number($('gen2HubPort' + index).value)} : {address};
  });
  fields.disabled = true;
  try {
   const hardware = await tool('set_gen2_pressure_banks', {banks});
   for (const channel of channelDraft) {
    if (channel.driver === 'mux_adc') diagnosticHistory.delete(channel.channel);
   }
   pressureBanksEdited = false;
   renderGen2Hardware(hardware);
   result.textContent = '接线配置已保存，部位和校准值已保留。';
  } catch (error) {
   result.textContent = error.message;
  } finally {
   fields.disabled = false;
  }
 };
}

const diagnosticHistory=new Map();let diagnosticValues=[],sensorExperienceReady=false,diagnosticPolling=false;
function renderDiagnostics(d){
 if(!$('diagnosticCanvas'))return;diagnosticValues=d.values;
 for(const v of d.values){
  const points=diagnosticHistory.get(v.channel)||[];
  if(v.value!=null&&v.quality==='ok'&&(!points.length||points.at(-1).at!==v.uptime_ms||points.at(-1).source!==v.source)){
   points.push({at:v.uptime_ms,value:v.value,source:v.source});if(points.length>120)points.shift();diagnosticHistory.set(v.channel,points);
  }
 }
 const select=$('diagnosticChannel'),previous=select.value;
 if(Array.from(select.options).map(o=>o.value).join(',')!==d.values.map(v=>String(v.channel)).join(',')){
  select.replaceChildren();for(const v of d.values)select.add(new Option('CH'+v.channel+' · '+v.name,v.channel));select.value=previous;if(!select.value&&select.options.length)select.selectedIndex=0;
 }
 for(const option of select.options){const value=d.values.find(v=>String(v.channel)===option.value);if(value)option.textContent='CH'+value.channel+' · '+value.name;}
 drawDiagnostic();
}
const diagnosticQuality = {
 ok: '正常', not_sampled: '等待读数', disabled: '通道已关闭', inputs_disabled: '体感采样已停用',
  stale: '读数已过期', ads1115_start_failed: '体感板未响应', ads1115_read_failed: '体感板读取失败',
  ads1115_timeout: '转换超时', ads1115_config_changed: 'ADC 配置发生变化'
};
function drawDiagnostic(){
 const v=diagnosticValues.find(v=>v.channel===Number($('diagnosticChannel').value));if(!v)return;
 const source = {sensor: '传感器', simulation: '模拟'}[v.source];
 const summary = [v.value == null ? null : v.value+' '+v.unit, source, diagnosticQuality[v.quality] || v.quality];
 if (v.type === 'pressure' && v.quality === 'ok') {
  summary.push(v.calibrating ? '校准中' : v.active ? '按压中' : '已释放');
  summary.push('阈值 '+v.release_threshold+' / '+v.press_threshold);
 }
 $('diagnosticSummary').textContent = summary.filter(Boolean).join(' · ');
 const canvas=$('diagnosticCanvas'),width=canvas.clientWidth,height=canvas.clientHeight,scale=window.devicePixelRatio||1;if(!width||!height)return;
 canvas.width=Math.round(width*scale);canvas.height=Math.round(height*scale);
 const ctx=canvas.getContext('2d');ctx.setTransform(scale,0,0,scale,0,0);
 ctx.clearRect(0,0,width,height);const points=diagnosticHistory.get(v.channel)||[];
 let low=v.type==='pressure'?0:Math.min(0,...points.map(p=>p.value)),high=v.type==='pressure'?4095:Math.max(1,...points.map(p=>p.value));
 const style=getComputedStyle(canvas);
 const color=key=>style.getPropertyValue(key).trim();
 const left=43,right=width-12,top=12,bottom=height-12;
 const y=n=>bottom-(n-low)/(high-low)*(bottom-top);
 ctx.font='11px system-ui';ctx.textBaseline='middle';
 for(let row=0;row<=3;row++){
  const value=low+(high-low)*row/3,lineY=y(value);
  ctx.fillStyle=color('--axis');ctx.fillText(String(Math.round(value)),2,lineY);
  ctx.strokeStyle=color('--rule');ctx.beginPath();ctx.moveTo(left,lineY);ctx.lineTo(right,lineY);ctx.stroke();
 }
 if(points.length<2){ctx.fillText('等待更多采样…',left+10,top+18);return;}
 const x=i=>left+i*(right-left)/Math.max(1,points.length-1);
 ctx.lineWidth=2.5;ctx.lineJoin='round';
 for(let i=1;i<points.length;i++){
  if(points[i].source!==points[i-1].source||points[i].at<points[i-1].at)continue;
  ctx.strokeStyle=color(points[i].source==='sensor'?'--line':'--sim');
  ctx.beginPath();ctx.moveTo(x(i-1),y(points[i-1].value));ctx.lineTo(x(i),y(points[i].value));ctx.stroke();
 }
}
function fillCalibrationChannels(){
 const select=$('calibrationChannel'),old=select.value;select.replaceChildren();
 for(const c of channelDraft.filter(c=>c.type==='pressure'&&portMode(c)==='connected'))select.add(new Option('CH'+c.channel+' · '+c.name,c.channel));
 if(Array.from(select.options).some(o=>o.value===old))select.value=old;
}
const calibrationReasons={capture_all_stages:'请依次采集三个阶段',too_few_samples:'样本不足，请重新采集',light_press_not_separated:'轻按和静置未能区分，请重新采集',baseline_unstable:'静置阶段不稳定，请不要碰传感器',strong_press_below_light:'用力按的数据低于轻按，请重新采集',adc_saturated:'ADC 饱和，请检查接线',ok:'数据有效，可保存阈值'};
const sensorActions=new Set();let latestCalibration=null;
function showCalibration(c){
 latestCalibration=c;
 if(!c.capturing&&$('calibrationReadings'))$('calibrationReadings').textContent='';
 $('calibrationStatus').textContent=(c.applied?'阈值已保存。':c.capturing?'正在采集，剩余 '+Math.ceil(c.remaining_ms/1000)+' 秒。':calibrationReasons[c.reason]||c.reason)+' '+(c.error||'')+'\n'+c.stages.map(s=>['静置','轻按','用力按'][s.stage]+'：'+s.samples+' 个样本，中位值 '+s.median).join('\n')+(c.press_threshold!=null?'\n推荐：按下 '+c.press_threshold+' / 释放 '+c.release_threshold:'');
 for(const [stage,id] of ['calibrateIdle','calibrateLight','calibrateStrong'].entries())$(id).disabled=sensorActions.has(id)||c.capturing||!$('calibrationChannel').options.length||(stage>0&&(!c.engaged||c.stages[stage-1].samples<20));
 $('applyCalibration').disabled=sensorActions.has('applyCalibration')||!c.ready;
}
async function refreshSensorExperience(){
 $('operatingStatus').textContent=channelCapabilities.port_state_model==='per_port_v1'?'端口选择“已接入”即真实采样，选择“关闭”即停用；“模拟”只接收测试输入。重启自动恢复。':'旧版固件尚未支持端口三态；已有采样状态保持，升级后可按端口设置。';
 showCalibration(await tool('get_pressure_calibration'));
}
function developerVisible(){const options=$('developerOptions');return !!options?.open&&options.getClientRects().length>0&&!document.hidden;}
function installDeveloperOptions(){
 if($('developerOptions'))return;
 const holder=document.createElement('section');holder.id='developerSection';
 holder.innerHTML='<details id="developerOptions"><summary>开发者选项 · 模拟与调试</summary><p>展开哪个窗口才刷新对应数据，收起后停止。诊断只读；模拟和输出按钮会发送明确标记的测试事件，不用于证明硬件可用。</p><details id="debugReadings"><summary>传感器读数与模拟测试</summary></details><details id="debugEvents"><summary>事件记录（最多 40 条）</summary><pre id="debugEventsData"></pre></details><details id="debugConfig"><summary>当前配置与校准</summary><pre id="debugConfigData"></pre></details><details id="debugDevice"><summary>设备连接诊断</summary><pre id="debugDeviceData"></pre></details><p id="debugError" role="status"></p></details>';
 $('systemPanel').append(holder);
 for(const id of ['values','vibrationChannel']){const section=$(id)?.closest('section');if(section&&section!==holder)$('debugReadings').append(section);}
 const refresh=async()=>{if(!developerVisible()||diagnosticPolling)return;diagnosticPolling=true;
  try{
   $('debugError').textContent='';
   if($('debugReadings').open){const values=await updateChannelReadings();if($('raw'))$('raw').textContent=JSON.stringify(values,null,2);}
   if($('debugConfig').open)$('debugConfigData').textContent=JSON.stringify({channels:await tool('get_channel_config'),calibration:await tool('get_pressure_calibration')},null,2);
   if($('debugDevice').open)$('debugDeviceData').textContent=JSON.stringify(await tool('doll_get_status'),null,2);
   if($('debugEvents').open){const result=await tool('get_touch_events',{after:0});$('debugEventsData').textContent=JSON.stringify({boot_id:result.boot_id,events:(result.events||[]).slice(-40)},null,2);}
  }catch(e){$('debugError').textContent=e.message;}finally{diagnosticPolling=false;}
 };
 holder.addEventListener('toggle',refresh,true);
 document.addEventListener('visibilitychange',refresh);
 const timer=setInterval(refresh,1500);window.addEventListener('pagehide',()=>clearInterval(timer),{once:true});
}
async function installSensorExperience(){
 if(sensorExperienceReady){fillCalibrationChannels();return;}
 const section=document.createElement('section');section.id='sensorExperience';
 section.innerHTML='<h2>压力校准</h2><p id="operatingStatus"></p><div id="realInputControls" hidden></div><p>先将此端口设为“已接入”，再逐路校准。校准期间本通道暂停触摸事件，每阶段约3秒；无效数据不会保存。</p><select id="calibrationChannel" aria-label="校准压力通道"></select><button id="calibrateIdle">1. 静置采集</button><button id="calibrateLight">2. 轻按采集</button><button id="calibrateStrong">3. 用力按采集</button><pre id="calibrationStatus"></pre><p id="calibrationReadings"></p><button id="applyCalibration" disabled>保存推荐阈值</button><button id="cancelCalibration">取消校准</button>';
 $('parts').closest('section').after(section);fillCalibrationChannels();
 $('realInputControls').append($('physical').closest('label'),$('sensors'));
 const action=(id,fn)=>{$(id).onclick=async()=>{if(sensorActions.has(id))return;sensorActions.add(id);try{$(id).disabled=true;$('error').textContent='';await fn();await refreshSensorExperience()}catch(e){$('error').textContent=e.message}finally{sensorActions.delete(id);if(latestCalibration)showCalibration(latestCalibration);if(!id.startsWith('calibrate')&&id!=='applyCalibration')$(id).disabled=false}}};
 for(const [stage,id] of ['calibrateIdle','calibrateLight','calibrateStrong'].entries())action(id,()=>tool('capture_pressure_calibration',{channel:Number($('calibrationChannel').value),stage,duration_ms:3000}));
 action('applyCalibration',async()=>{await tool('apply_pressure_calibration');channelDraft=(await tool('get_channel_config')).channels;renderChannelEditor()});
 action('cancelCalibration',()=>tool('cancel_pressure_calibration'));
 $('diagnosticChannel').onchange=drawDiagnostic;installDeveloperOptions();
 sensorExperienceReady=true;
 try{await refreshSensorExperience();}catch(e){$('calibrationStatus').textContent='暂时无法读取校准状态，请检查设备连接。';}
 setInterval(async()=>{
  if(diagnosticPolling||document.hidden)return;
  const overview=!$('overviewPanel').hidden,calibrating=!$('inputsPanel').hidden;
  if(!overview&&!calibrating)return;
  diagnosticPolling=true;
  try{
   if(overview||latestCalibration?.capturing)await updateChannelReadings();
   if(calibrating)await refreshSensorExperience();
   $('diagnosticConnection').textContent='最近 120 次有效采样 · 绿色为传感器，琥珀色为模拟';
  }catch(e){
   $('diagnosticConnection').textContent='连接中断 · 显示上次收到的采样';
  }finally{diagnosticPolling=false}
 },750);

}
