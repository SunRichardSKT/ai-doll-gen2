// SPDX-License-Identifier: AGPL-3.0-only
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const {chromium}=require('playwright')
const {pathToFileURL}=require('node:url')
const out=path.resolve(process.argv[2])
const src=path.resolve(__dirname,'../src')
const asset=fs.readFileSync(path.join(src,'os_page_asset.h'),'utf8')
const bytes=Buffer.from(asset.match(/0x[\da-f]{2}/g).map(Number))
const html=require('node:zlib').gunzipSync(bytes).toString()
assert.equal(html,fs.readFileSync(path.join(src,'os_page.html'),'utf8'))
assert(fs.readFileSync(path.join(out,'out/gen2-reve/firmware.bin')).includes(bytes))
const mock=fs.readFileSync(path.join(__dirname,'os_preview.js'),'utf8')
const file=path.join(out,'共感OS_离线预览.html')
fs.writeFileSync(file,html.replace('<!-- preview-adapter -->',()=>'<script>'+mock+'</script>'))
const executablePath=[chromium.executablePath(),'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe','C:/Program Files/Google/Chrome/Application/chrome.exe'].find(fs.existsSync)
async function main(){
 const browser=await chromium.launch({executablePath})
 try{
  for(const width of [390,320,1000]){
   const page=await browser.newPage({viewport:{width,height:850}})
   const errors=[],requests=[]
   page.on('pageerror',e=>{console.error(e);errors.push(e.message)})
   page.setDefaultTimeout(6000)
   const demo=width!==320
   if(demo){
    page.on('request',r=>{if(r.url().startsWith('http'))requests.push(r.url())})
    await page.goto(pathToFileURL(file).href)
   }else{
    const emulate=new Function('window',mock+';return window.osPreview')({})
    await page.route('**/*',async route=>{
     const r=route.request(),u=new URL(r.url())
     if(u.pathname==='/os')return route.fulfill({contentType:'text/html',body:html})
     if(u.pathname==='/api/setup')return route.fulfill({status:403,body:'{}'})
     assert.equal(u.pathname,'/api/os')
     assert.equal(r.headers()['x-setup-token'],'fixture')
     const body=r.postDataJSON()
     if(body)requests.push(body.op)
     await route.fulfill({json:await emulate(u.search,body)})
    })
    await page.goto('http://device.local/os')
    await page.fill('#token','fixture');await page.click('#connect')
   }
   await page.waitForSelector('#home')
   const fit=async()=>assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),'overflow at '+width)
   await fit()
   await page.screenshot({path:path.join(out,'os-'+width+'.png'),fullPage:true})
   await page.click('[data-touch="2"]')
   await page.waitForFunction(()=>document.querySelector('#mood').textContent.includes('安心'))
   await page.click('[data-tab="history"]');await page.waitForSelector('.timeline b')
   assert.equal(await page.textContent('.timeline b'),'拥抱')
   await page.click('#filter [data-i="1"]');assert.equal(await page.locator('.timeline b').count(),0)
   await page.click('[data-tab="sense"]');assert.equal(await page.locator('#sensors article').count(),8)
   await fit()
   await page.click('[data-tab="settings"]')
   await page.fill('[name="name"]','春芽')
   await page.click('#heartPanel summary');await page.selectOption('[name="mode"]','1')
   await page.click('#rulesPanel > summary');await page.click('[data-add="3"]')
   await fit()
   assert.equal(await page.locator('#rules details').count(),9)
   await page.click('#save');await page.waitForFunction(()=>document.querySelector('#pet').textContent==='春芽')
   await page.click('[data-tab="home"]');await page.click('#stop')
   await page.waitForFunction(()=>document.querySelector('#heart').textContent==='心跳关闭')
   if(!demo){
    await page.reload()
    await page.waitForSelector('#home')
    assert.deepEqual(requests,['touch','save','stop'])
   }else assert.deepEqual(requests,[])
   assert.deepEqual(errors,[])
   await page.close()
  }
  console.log('PASS OS UI: embedded gzip, 320/390/1000, pairing, offline preview, touch, filters, settings, rule, stop, reload')
 }finally{await browser.close()}
}
main().catch(e=>{console.error(e);process.exitCode=1})
