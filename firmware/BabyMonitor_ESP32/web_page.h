#pragma once
// Trang điều khiển trong mạng nhà. Nhạc được nén ngay trên trình duyệt rồi mới tải lên đèn.
static const char WEB_PAGE[] = R"HTML(<!doctype html><html lang="vi"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Bé bơ</title>
<style>
body{font:17px/1.5 system-ui,sans-serif;max-width:460px;margin:20px auto;padding:0 16px;background:#f4f0c9;color:#22331a}
button,select,input{font:inherit;min-height:46px;border-radius:12px;border:1.5px solid #3f6b24;background:#fffdf0;color:inherit;padding:6px 12px}
button{width:100%;margin:4px 0;font-weight:600}button.on{background:#3f6b24;color:#fff}
.g{display:grid;grid-template-columns:1fr 1fr;gap:8px}label{display:grid;grid-template-columns:1fr 1.2fr;gap:10px;align-items:center;margin:8px 0}
h2{margin:22px 0 6px}#v{font-size:30px;font-weight:700}#m{min-height:26px;font-weight:600}
</style>
<h1>Bé bơ</h1><div id="v">...</div><div id="i"></div>
<div class="g"><button id="b0" onclick="go('light')">Đèn</button><button id="b1" onclick="go('music')">Nhạc</button>
<button id="b2" onclick="go('start')">Dỗ bé</button><button onclick="go('stop')">Dừng dỗ bé</button></div>
<h2>Âm thanh</h2>
<label>Khi bé khóc<select id="t" onchange="set('track',this.value)"></select></label>
<label>Khi chạm 2 lần<select id="tm" onchange="set('trackm',this.value)"></select></label>
<label>Âm lượng<input id="vol" type="range" min="1" max="100" onchange="set('vol',this.value)"></label>
<label>Tự tắt sau<select id="tmr" onchange="set('timer',this.value)"><option value="15">15 phút</option><option value="30">30 phút</option><option value="60">60 phút</option><option value="120">2 giờ</option></select></label>
<h2>Nhiệt độ</h2>
<label>Bù nhiệt độ (°C)<input id="off" type="number" min="-5" max="5" step="0.1" onchange="setOff(this)"></label>
<h2>Nhạc của bạn</h2><div id="f"></div>
<label>Lưu vào<select id="slot"><option value="4">Bài 4</option><option value="5">Bài 5</option></select></label>
<input id="file" type="file" accept="audio/*" style="width:100%;box-sizing:border-box">
<button id="up" onclick="upload()">Tải lên đèn</button><div id="m"></div>
<script>
const $=i=>document.getElementById(i),K=new URLSearchParams(location.search).get('key')||'';
const N={1:'White noise',2:'Ồn trầm',3:'Hộp nhạc',4:'Bài 4',5:'Bài 5'};let S=null,busy=false;
const url=(p,q)=>'/'+p+'?'+new URLSearchParams(Object.assign({key:K},q||{}));
async function load(){if(busy)return;try{const r=await fetch(url('status'));if(!r.ok)throw 0;S=await r.json();
$('v').textContent=S.t===null?'Chưa có nhiệt độ':S.t.toFixed(1).replace('.',',')+'°C  '+Math.round(S.h)+'%';
$('i').textContent='Mic '+Math.round(S.mic)+' dB, còn chỗ '+Math.floor(S.free/8000)+' giây nhạc';
[S.light,S.music,S.soothe].forEach((x,k)=>$('b'+k).className=x?'on':'');
for(const id of['t','tm']){const e=$(id);if(document.activeElement===e)continue;e.textContent='';
for(const k in N)if(k<4||S['s'+k]>0)e.add(new Option(N[k]+(k>3?' ('+Math.round(S['s'+k]/8000)+'s)':''),k));e.value=id==='t'?S.track:S.trackm}
if(document.activeElement!==$('vol'))$('vol').value=S.vol;
if(document.activeElement!==$('tmr'))$('tmr').value=S.timer;
if(document.activeElement!==$('off'))$('off').value=(S.off/10).toFixed(1);
$('f').textContent='';for(const k of[4,5])if(S['s'+k]>0){const b=document.createElement('button');b.textContent='Xóa bài '+k+' ('+Math.round(S['s'+k]/8000)+' giây)';let ask=false;
b.onclick=()=>{if(!ask){ask=true;b.textContent='Bấm lần nữa để xóa bài '+k;return}go('del',{slot:k})};$('f').append(b)}
}catch(e){$('v').textContent='Không kết nối được'}}
async function go(p,q){try{const r=await fetch(url(p,q));if(!r.ok)$('m').textContent=await r.text()}catch(e){}setTimeout(load,300)}
const set=(k,v)=>go('set',{[k]:v});
function setOff(e){const v=Math.round(parseFloat(e.value)*10);if(!(v>=-50&&v<=50)){$('m').textContent='Bù nhiệt độ từ -5 đến 5';return}$('m').textContent='Đã lưu, số mới hiện sau khoảng 10 giây';set('off',v)}
const STEP=[7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767],IDX=[-1,-1,-1,-1,2,4,6,8];
function level(x){let s=0;for(const v of x)s+=v*v;const g=Math.min(8,.16/(Math.sqrt(s/x.length)+1e-6)),n=x.length,f=Math.min(1600,n>>2),o=new Float32Array(n);
for(let i=0;i<n;i++){const e=Math.min(1,i/f,(n-1-i)/f);o[i]=Math.tanh(x[i]*g*1.1)*.9*e}return o}
function encode(x){const n=x.length,o=new Uint8Array(8+((n+1)>>1));o.set([66,66,65,49,n&255,n>>8&255,n>>16&255,n>>>24]);let p=0,ix=0;
for(let i=0;i<n;i++){let st=STEP[ix],d=Math.round(Math.max(-1,Math.min(1,x[i]))*32767)-p,c=0;if(d<0){c=8;d=-d}
let q=st>>3;if(d>=st){c|=4;d-=st;q+=st}if(d>=st>>1){c|=2;d-=st>>1;q+=st>>1}if(d>=st>>2){c|=1;q+=st>>2}
p+=c&8?-q:q;p=Math.max(-32768,Math.min(32767,p));ix=Math.max(0,Math.min(88,ix+IDX[c&7]));o[8+(i>>1)]|=i&1?c<<4:c}return o}
async function upload(){const F=$('file').files[0],m=$('m');if(!F){m.textContent='Chưa chọn file';return}
busy=true;$('up').disabled=true;try{m.textContent='Đang nén...';const A=new(window.AudioContext||window.webkitAudioContext)();
const b=await A.decodeAudioData(await F.arrayBuffer());A.close();
const room=Math.floor((S.free-16)/8000),sec=Math.min(b.duration,room);if(sec<1)throw Error('Hết chỗ hoặc bài quá ngắn, hãy xóa bài cũ');
const O=new OfflineAudioContext(1,Math.floor(sec*16000),16000),s=O.createBufferSource();s.buffer=b;s.connect(O.destination);s.start();
const d=encode(level((await O.startRendering()).getChannelData(0))),fd=new FormData();fd.append('f',new Blob([d]),'a.bba');
m.textContent='Đang tải lên...';const r=await fetch(url('upload',{slot:$('slot').value}),{method:'POST',body:fd});const x=await r.text();if(!r.ok)throw Error(x);
m.textContent='Xong, '+Math.round(sec)+' giây'+(sec<b.duration-1?' (đã cắt bớt vì hết chỗ)':'')}
catch(e){m.textContent='Lỗi: '+(e.message||'không đọc được file này')}busy=false;$('up').disabled=false;load()}
load();setInterval(load,5000);
</script></html>)HTML";
