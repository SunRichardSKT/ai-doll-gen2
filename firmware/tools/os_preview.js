// SPDX-License-Identifier: AGPL-3.0-only
// Only injected by test_os_ui.cjs into the exported offline preview.
window.osPreview=(()=>{
 const rule=(label,mask=0,mood=1)=>({label,mask,pose:0,hold:0,cooldown:1200,mood,level:65,minutes:10,beat:true})
 const inputs=['头顶','左手','右手','肩膀','后背','肚子','左脚','右脚'].map((name,id)=>({name,id,enabled:true,raw:120+id*35,on:1200}))
 let c={name:'小芽',character:'温柔，好奇，喜欢被轻轻抱着。',external:false,api:false,url:'',model:'',revision:1,
  low:3,high:30,mode:0,bpm:70,phoneCount:50,phoneMinutes:1440,aiCount:5,aiMinutes:10,
  rules:inputs.map(p=>rule('触摸',1<<p.id)),virtuals:[rule('摸头'),rule('握手',0,3),rule('拥抱',0,2)]}
 let entries=[],mood=0,start=0,duration=0,power=0
 return async(q,b)=>{
  const now=Date.now()
  if(b?.op==='save')c={...b.config,revision:c.revision+1}
  if(b?.op==='stop'){c.mode=0;c.revision++}
  if(b?.op==='touch'){
   const r=c.virtuals[b.index]
   if(r.mood!==6){
    start=now;power=r.level;mood=r.mood
    duration=mood?Math.min(c.high,Math.max(c.low,r.minutes))*60:0
   }
   entries.unshift({...r,source:b.index+1,owner:0,beat:r.beat&&c.mode===1,when:now})
  }
  entries=entries.filter(e=>now-e.when<c.phoneMinutes*60000).slice(0,c.phoneCount)
  if(q.startsWith('?view=history')){
   const i=+new URLSearchParams(q).get('offset')
   return {total:entries.length,items:entries.slice(i,i+12).map(e=>({...e,age:(now-e.when)/1000}))}
  }
  const seconds=Math.max(0,duration-(now-start)/1000)
  const level=seconds?Math.round(power*(Math.pow(2,2*seconds/duration)-1)/3):0
  return {config:q==='?view=config'?JSON.parse(JSON.stringify(c)):undefined,name:c.name,revision:c.revision,clock:now,
   ai:0,api:'off',waiting:0,mood:level?mood:0,seconds,level,mode:c.mode,bpm:c.bpm,heart:['off','ready','running'][c.mode],
   orientation:'+Z',reference:true,angle:12,storage:true,inputs}
 }
})()
