const vm=require('vm'),assert=require('assert'),fs=require('fs');
// Run with Node.js: node test/host_web_page.js
const path=require('path');
const header=fs.readFileSync(path.join(__dirname,'../include/WebDisplayPage.h'),'utf8');
const js=header.split('<script>')[1].split('</script>')[0];
const elements=new Map(),props=new Map(),plots=[];
const ctx=new Proxy({}, {get(o,k){return (...args)=>{if(k==='fillText')plots.push(args[0]);};},set(o,k,v){return true;}});
function elem(id){
 if(!elements.has(id))elements.set(id,{id,dataset:{},textContent:'',hidden:false,style:{},width:760,height:650,classList:{toggle(){}},setAttribute(){},replaceChildren(){},append(){},getContext(){return ctx}});
 return elements.get(id);
}
const s={fix:'FIX',clock:'14:24',error:-12,speed:5.2,hacc:1.4,vacc:2.1,lane:3,pass:4,passes:15,width:1.93,field:'圃場123',heightField:'圃場123',workState:'REC',heightState:'REC',percent:48.5,done:14.5,total:30,overlap:.51,left:15.5,eta:'15:02',remaining:'00:36',rate:25.1,high:22,low:-15,diff:37,measured:151,cells:260,range:30};
let document={documentElement:elem('html'),getElementById:elem,createElement:()=>elem('created'),createTextNode:x=>x,fullscreenEnabled:false};
let c={document,localStorage:{getItem:k=>props.get(k),setItem:(k,v)=>props.set(k,v)},getComputedStyle:()=>({getPropertyValue:()=> '#888888'}),setTimeout:()=>0,clearTimeout:()=>{},setInterval:()=>{},AbortController,fetch:async path=>({ok:true,json:async()=>s,arrayBuffer:async()=>Uint8Array.from([2,2,0,0,1,2,3,0]).buffer}),console};
vm.createContext(c);vm.runInContext(js,c);
(async()=>{await new Promise(setImmediate);assert.equal(elem('speed').textContent,'5.2 km/h');assert(plots.includes('-12 cm'));assert.equal(document.documentElement.dataset.theme,'day');elem('theme').onclick();assert.equal(document.documentElement.dataset.theme,'night');assert.equal(props.get('rtknaviTheme'),'night');elem('theme').onclick();assert.equal(document.documentElement.dataset.theme,'day');elem('b1').onclick();await new Promise(setImmediate);assert.equal(elem('raster').hidden,false);elem('b2').onclick();await new Promise(setImmediate);assert.equal(elem('raster').hidden,false);elem('b0').onclick();assert.equal(elem('dial').hidden,false);console.log('Web JS: state render, gauge, DAY/NIGHT persistence and both maps PASS');})().catch(e=>{console.error(e);process.exit(1)});
