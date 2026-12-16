#pragma once

static const char PAGE[] PROGMEM = R"PAGE(<!doctype html>
<html lang="zh-CN"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<title>小屋 · 低压智能家居</title>
<style>
*{box-sizing:border-box}
body{margin:0;color:#ecf3f3;background:#0f171d;font:16px/1.5 -apple-system,BlinkMacSystemFont,"PingFang SC","Microsoft YaHei",sans-serif}
main{max-width:600px;margin:0 auto;padding:18px 14px 32px}
header,.row,.spread{display:flex;align-items:center;justify-content:space-between}
header{padding:5px 3px 15px}section{background:#19252e;border:1px solid #2d3b42;border-radius:20px;margin:0 0 13px;padding:16px}
h1,h2,p{margin:0}h1{font-size:24px;font-weight:650}h2{font-size:16px;font-weight:600}
p,small,footer,#link{font-size:14px;color:#abbdc7}p{margin-top:8px}
#link{padding:5px 10px;background:#24343d;border-radius:22px}
#link.good,.accent{color:#93e6df}#link.bad,#notice.bad{color:#ffab9b}
#notice{font-size:14px;color:#93e6df;min-height:22px;padding:0 4px 10px}
.row{margin:10px -4px 0}.row>*{flex:1;min-width:0;margin:0 4px}
button,input,select{font:inherit}button,select{background:#2a3d47;color:#f1f7f8;border:1px solid #3b505a;border-radius:13px;min-height:48px;padding:10px 8px}
button{cursor:pointer;touch-action:manipulation}button:active{transform:scale(.97)}
button.on,button.primary{color:#0d1c22;background:#93e6df;border-color:#93e6df;font-weight:bold}
button.danger{border-color:#c16458;background:#512e30;color:#ffc4b9}button:disabled{opacity:.42;cursor:default}
input[type=range]{width:100%;height:38px;margin:8px 0 0;accent-color:#93e6df;cursor:pointer}
output,.value{font-variant-numeric:tabular-nums;color:#93e6df;font-weight:600}
.big{font-size:40px;line-height:1.2;letter-spacing:-1px;font-weight:600;font-variant-numeric:tabular-nums}
footer{padding:2px 4px}div,button{-webkit-tap-highlight-color:transparent}
@media(max-width:350px){main{padding:12px 8px}section{padding:12px}button{font-size:14px}h1{font-size:22px}.big{font-size:32px}}
.spread button{min-width:93px}
#scene{border-left:4px solid #93e6df}
#cut{width:100%;margin-top:4px}
#led{display:inline-block;background:#384a55;width:12px;height:12px;border-radius:50%;margin-right:7px}
</style></head>
<body><main>
<header><div><small>11 / 小屋</small><h1>低压智能家居</h1></div><span id="link">正在连接</span></header>
<div id="notice" role="status" aria-live="polite"></div>
<section id="scene">
  <div class="spread"><h2>一键场景</h2><small id="summary">读取中</small></div>
  <div class="row"><button onclick="send('scene=1')">回家</button><button onclick="send('scene=2')">夜间</button><button onclick="send('scene=0')">离开</button></div>
  <p>回家和夜间会同时断开辅助输出。</p>
</section>
<section>
  <div class="spread"><h2><span id="led"></span>房间灯</h2><button id="light" disabled>—</button></div>
  <div class="row"><button id="l1" onclick="send('lamp=1')">暖黄</button><button id="l2" onclick="send('lamp=2')">白光</button><button id="l3" onclick="send('lamp=3')">微光</button></div>
</section>
<section>
  <div class="spread"><h2>小风扇</h2><output id="speed">—</output></div>
  <div class="row"><button id="f0" onclick="send('fan=0')">关闭</button><button id="f1" onclick="send('fan=1')">低</button><button id="f2" onclick="send('fan=2')">中</button><button id="f3" onclick="send('fan=3')">高</button></div>
</section>
<section>
  <div class="spread"><div><h2>辅助输出</h2><small id="timer">低压指示灯</small></div><button id="aux" disabled>—</button></div>
  <p>每次接通最多 60 秒。仅接低压演示负载。</p>
</section>
<button class="danger" id="cut" onclick="send('scene=0')">全部关闭</button>
<footer>离开前请点“全部关闭”并核对实物。网页显示控制指令，设备未接反馈传感器。</footer>
</main>
<script>
'use strict';
var $=function(id){return document.getElementById(id)};
function txt(id,value){$(id).textContent=value}
function message(value,bad){
  txt('notice',value||'');
  $('notice').className=bad?'bad':'';
}
function request(data,done,timeout){
  var x=new XMLHttpRequest(), ended=false;
  function end(err,r){
    if(ended)return;
    ended=true;
    txt('link',err?'连接中断':'已连接');
    $('link').className=err?'bad':'good';
    if(err)message('请检查 Wi-Fi，连回 ESP32-Home-11 后刷新。',true);
    else if(r.error)message(r.error,true);
    else message('');
    done(err||r.error,r);
  }
  x.open(data?'POST':'GET',data?'/control':'/state',true);
  x.timeout=timeout||2100;
  if(data){
    x.setRequestHeader('Content-Type','application/x-www-form-urlencoded');
    x.setRequestHeader('X-Panel','local');
  }
  x.onload=function(){
    var r;
    try{r=JSON.parse(x.responseText)}catch(e){end(true,{});return}
    end(x.status!==200&&!r.error,r);
  };
  x.onerror=x.ontimeout=x.onabort=function(){end(true,{})};
  x.send(data||null);
}
function active(id,on){$(id).className=on?'on':''}
var changeId=0,pending=0,reading=false;
function send(data){
  var n=++changeId;
  pending++;
  request(data,function(err,s){
    pending--;
    if(!err&&n===changeId)render(s);
  });
}
function refresh(){
  if(pending||reading||document.hidden)return;
  var n=changeId;
  reading=true;
  request(null,function(err,s){
    reading=false;
    if(!err&&n===changeId)render(s);
  });
}
function start(ms){
  refresh();
  setInterval(refresh,ms);
  document.addEventListener('visibilitychange',refresh);
}
var state=null;
function render(s){
  state=s;
  txt('summary','已开 '+((s.lamp?1:0)+(s.fan?1:0)+s.aux)+' / 3');
  $('light').disabled=$('aux').disabled=false;
  $('led').style.background=['#384a55','#ffb46b','#ffffff','#ed905b'][s.lamp];
  txt('light',s.lamp?'关灯':'开灯');
  active('light',s.lamp);
  for(var i=0;i<4;i++){
    if(i)active('l'+i,s.lamp===i);
    active('f'+i,s.fan===i);
  }
  txt('speed',s.duty?s.duty+'% 输出':'已关闭');
  txt('aux',s.aux?'断开':'接通');
  active('aux',s.aux);
  txt('timer',s.aux?s.left+' 秒后断开':'低压指示灯');
}
$('light').onclick=function(){send('lamp='+(state.lamp?0:1))};
$('aux').onclick=function(){send('aux='+(state.aux?0:1))};
start(1000);
</script></body></html>)PAGE";
