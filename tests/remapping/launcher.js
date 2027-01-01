// Exercise the embedded app's handlers in Node without requiring a console.
'use strict';
const fs=require('fs'), vm=require('vm'), assert=require('node:assert/strict');
const html=fs.readFileSync('payload/screen/page.html','utf8');
const script=html.match(/<script[^>]*>([\s\S]+?)<\/script>/)[1];
new vm.Script(script);
const nodes={};
class Element {
  constructor(){this.childNodes=[];this.handlers={};}
  appendChild(e){this.childNodes.push(e);}
  removeChild(e){this.childNodes.splice(this.childNodes.indexOf(e),1);}
  get firstChild(){return this.childNodes[0];}
  get lastChild(){return this.childNodes[this.childNodes.length-1];}
  addEventListener(name,act){this.handlers[name]=act;}
  click(){this.handlers.click();}
  getAttribute(){return '';}
}
for(const m of html.matchAll(/ id="([^"]+)"/g)) nodes[m[1]]=new Element();
let sent;
const app={
  document:{createElement:()=>new Element()}, $:id=>nodes[id],
  open:v=>app.view=v, goHome:()=>app.view='mods',focusFirst:()=>{},off:()=>false,
  say:(id,text)=>nodes[id].textContent=text, put:(el,text)=>el.textContent=text,
  order:(type,m,then)=>{sent=type+' '+m.id;then();},
  trouble:message=>app.error=message, mine:null,
  mods:{ready:1,keys:'BCDEFGHIJKLMNO'}
};
const cut=(begin,end)=>script.slice(script.indexOf(begin),script.indexOf(end,script.indexOf(begin)));
vm.runInNewContext(cut('function button(','var rows =')+cut('function press(','// Pre-launch controls')+
  cut('// Pre-launch controls',"press('toUsb',"),app);
const click=id=>nodes[id].click();
const pick=(i,clear=false)=>nodes.keyRows.childNodes[i].childNodes[Number(clear)].click();
const pc=0;
click('toKeys');assert.equal(app.view,'bind');
app.enterKeys(pc);assert.equal(nodes.keyRows.childNodes.length,7);
pick(6); assert.equal(app.packKeys(),'BCDEFGIHJKLMNO');
click('keyMore'); pick(0,true);assert.equal(app.packKeys(),'BCDEFGIAJKLMNO');
click('keyReset');assert.equal(app.packKeys(),app.mods.keys);
pick(6);click('keySave');assert.equal(sent,'keys BCDEFGHIJKLMNOBCDEFGHIJKLMNA');
const prior=sent;app.enterKeys(pc);pick(1);click('keyBack');assert.equal(sent,prior);
app.mods.keys='';app.enterKeys(pc);assert.match(app.error,/Cannot read/);
console.log('PASS launcher navigation, swapping, reset, cancel, payload and bad profile');
app.mods.keys='BCDEFGHIJKLMNO';
const automatic='P'.repeat(270), mod={name:'Test',scope:'0123456789abcdef',bindings:automatic,hints:automatic};
app.enterScoped(mod);
assert.equal(app.scope.ids[0],112);
pick(0);assert.equal(app.scope.codes[112],2);assert.equal(app.scope.codes[113],1);
pick(1,true);click('keyMore');click('keyMore');
assert.equal(app.scope.ids[14],256);pick(0);
assert.equal(app.scope.codes[256],2);assert.equal(app.scope.codes[257],1);
assert.equal(app.scope.codes[113],0);
click('keyPrev');assert.equal(app.scope.page,1);
click('keySave');
assert.equal(sent.slice(0,23),'scoped '+mod.scope);
assert.equal(sent.length,563);
assert.equal(sent.slice(293+112,293+114),'CA');
const priorScoped=sent;
app.enterScoped({...mod,scope:'1111111111111111',hints:automatic.slice(0,74)+'A'+automatic.slice(75)});
assert.equal(app.scope.ids[0],74);pick(0);click('keyReset');click('keySave');
assert.equal(sent,priorScoped);
app.enterScoped({});assert.match(app.error,/Read only/);
console.log('PASS per-mod launcher, observed VK priority, pad and PC separation, save and reset');
