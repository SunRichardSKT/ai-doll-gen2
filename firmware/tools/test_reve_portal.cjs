// SPDX-License-Identifier: AGPL-3.0-only
// Load the exact compressed assets that will ship. Every request is intercepted locally.
const { chromium } = require('playwright');
const fs = require('node:fs');
const path = require('node:path');
const zlib = require('node:zlib');
const assert = require('node:assert/strict');
function asset(name) {
  const source = fs.readFileSync(path.join(__dirname,'../src/'+name+'_asset.h'),'utf8');
  return zlib.gunzipSync(Buffer.from(source.match(/0x[0-9a-f]{2}/g).map(Number)));
}
const pages = {'/settings':'device_page','/wifi-feedback.js':'wifi_feedback','/channel-editor.js':'channel_editor',
               '/pairing.js':'pairing','/ota-manager.js':'ota_manager'};
const channels = Array.from({length:8},(_,i)=>({channel:i,enabled:false,name:'CH'+i,type:'pressure',mode:'off',
  driver:'mux_adc',mux_port:i,options:{press_threshold:1200,release_threshold:800}}));
const hardware = {
  carrier:'RevE',chip:'esp32s3',flash_bytes:16777216,psram_heap_bytes:8388608,
  external_i2c_ready:true,external_i2c_errors:0,hub_resets:0,expander:{valid:true,inputs:37},power_fault:false,
  imu:{valid:true,stable:true,orientation:'+Z',inclination_deg:0,gyro_deg_s:[0,0,0],accel_g:[0,0,1]},
  heartbeat_bench:{state:'idle',pairs:0},
  pressure_banks:[{address:72},{address:73}],inspection_ms:0,
  ports:channels.map((c,i)=>({port:i,quality:'off',samples:0}))
};
const mockTools={
  get_channel_capabilities:{max_channels:16,port_state_model:'per_port_v1',physical_outputs_supported:false,
    types:[{type:'pressure',drivers:['simulation','mux_adc']}]},
  get_channel_config:{channels},read_channel_values:{physical_inputs_enabled:false,physical_outputs_enabled:false,
    values:channels.map(c=>({...c,quality:'disabled',source:'',value:null}))},
  get_pressure_calibration:{engaged:false,capturing:false,reason:'capture_all_stages',
    stages:[0,1,2].map(stage=>({stage,samples:0,median:-1}))},
  get_gen2_live:hardware
};
async function main(){
  const executablePath=[chromium.executablePath(),'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe',
    'C:/Program Files/Google/Chrome/Application/chrome.exe'].find(fs.existsSync);
  const browser=await chromium.launch({executablePath});
  try{
    const page=await browser.newPage({viewport:{width:390,height:844}});
    page.setDefaultTimeout(5000);
    const errors=[];
    page.on('pageerror',e=>errors.push(e.message));
    await page.route('**/*',async route=>{
      const req=route.request(),uri=new URL(req.url());
      assert.equal(uri.hostname,'mock.invalid');
      const p=uri.pathname;
      if(pages[p])return route.fulfill({contentType:p.endsWith('.js')?'application/javascript':'text/html;charset=utf-8',body:asset(pages[p])});
      if(p==='/api/setup')return route.fulfill({json:{token:'local-test',enabled:true}});
      if(p==='/api/uplink')return route.fulfill({json:{enabled:false}});
      if(p==='/api/status')return route.fulfill({json:{hardware,firmware:'doll-lab-0.3.0',empathy_os:true,network_mode:'SETUP',
        config_ap_open:true,setup_hotspot_always_on:false,setup_remaining_sec:600,event_storage:{available:true},
        ota:{capacity_bytes:6553600},sensor_mode:'off'}});
      if(p==='/api/tool'){
        const {name,arguments:args}=req.postDataJSON().params;
        if(req.headers()['x-setup-token']!=='local-test')errors.push('Missing token');
        let data=mockTools[name];
        if(name==='set_gen2_inspection'){
          hardware.inspection_ms=args.scope==='off'?0:60000;
          hardware.ports=channels.map((c,i)=>({port:i,quality:hardware.inspection_ms?'ok':'off',
             raw:2048-i*151,mv:1650+i*122,samples:37,min_raw:11,max_raw:2200+i*132}));
          data=hardware;
        }
        if (!data)errors.push('Unexpected tool '+name);
        return route.fulfill({json:{result:{content:[{type:'text',text:JSON.stringify(data||{})}]}}});
      }
      return route.abort();
    });
    await page.goto('http://mock.invalid/settings');
    await page.waitForFunction(()=>document.getElementById('fwVersion').textContent.includes('v0.3.0') ||
      document.getElementById('error').textContent);
    assert.equal(await page.textContent('#error'),'');
    assert.equal(await page.isVisible('#osLink'),true);
    assert.equal(await page.getAttribute('#osLink','href'),'/os');
    assert.equal(await page.locator('#parts .channel-card').count(),8);
    await page.click('[data-panel="bench"]');
    await page.waitForFunction(()=>document.getElementById('boardId').textContent.includes('RevE'));
    assert.equal(await page.textContent('#benchPort0 b'),'未采集');
    await page.click('#inspectStart');
    await page.waitForFunction(()=>document.getElementById('benchPort0').textContent.includes('2048'));
    for(const width of [320,390,960]){
      await page.setViewportSize({width,height:900});
      assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),true,'overflow '+width);
      if(process.argv[2])await page.screenshot({path:path.join(process.argv[2],'mock-reve-'+width+'.png'),fullPage:true});
    }
    const download=page.waitForEvent('download');
    await page.click('#inspectExport');
    const file=await download;
    assert.equal(fs.readFileSync(await file.path(),'utf8').trim().split('\n').length,9);
    await page.click('#inspectStop');
    await page.click('[data-panel="network"]');
    assert.equal(await page.isDisabled('#keepHotspot'),false);
    await page.click('[data-panel="inputs"]');
    assert.equal(await page.inputValue('#portMode0'),'off');
    assert.deepEqual(errors,[]);
    console.log('PASS: embedded GZIP portal boot, eight disabled ports, live fixture, CSV download, 320/390/960px and pairing controls');
  }finally{await browser.close();}
}
main().catch(e=>{console.error(e);process.exitCode=1});
