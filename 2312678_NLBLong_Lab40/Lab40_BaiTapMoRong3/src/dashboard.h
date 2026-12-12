// Lab 40 - BTMR3 - Nguyễn Lê Bảo Long - MSSV 2312678.
// Trang HTML/CSS/JavaScript nhúng trong flash; không cần thư viện Internet phía trình duyệt.
#pragma once
const char PAGE[] PROGMEM = R"DASH40(<!doctype html><html lang="vi"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Lab40 - Dashboard cảm biến</title><style>
body{font:16px system-ui;max-width:900px;margin:24px auto;padding:0 16px;background:#f5f7fa;color:#182438}.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(170px,1fr));gap:12px}.card,section{background:white;padding:16px;border-radius:12px;margin-bottom:12px}.v{font-size:28px;font-weight:700}button,select,input,a.btn{padding:9px;margin:4px;border:1px solid #aeb9ca;border-radius:6px;background:white;color:#123}canvas{width:100%;height:auto;background:white}#status{min-height:24px;color:#475569}.alarm{background:#fee2e2;outline:2px solid #dc2626}.muted{color:#64748b}table{border-collapse:collapse;width:100%;font-size:14px}td,th{border:1px solid #cbd5e1;padding:8px}input{width:95px}.scroll{overflow:auto}</style>
<h1>ESP32-S3 · Sensor Dashboard</h1><p>Dữ liệu và thư viện vẽ được phục vụ trực tiếp từ ESP32.</p>
<div class="grid"><div class="card" id="card_temp"><div>Nhiệt độ</div><div class="v" id="temp">--</div><small>°C</small></div><div class="card" id="card_hum"><div>Độ ẩm</div><div class="v" id="hum">--</div><small>%RH</small></div><div class="card" id="card_lux"><div>Ánh sáng</div><div class="v" id="lux">--</div><small>lux</small></div><div class="card" id="card_pot"><div>Biến trở</div><div class="v" id="pot">--</div><small>ADC 0–4095</small></div></div><section><label>Biểu đồ <select id="key"><option value="temp">Nhiệt độ (°C)</option><option value="hum">Độ ẩm (%RH)</option><option value="lux">Ánh sáng (lux)</option><option value="pot">Biến trở (ADC)</option></select></label> <span id="up"></span>
<p><label>Chu kỳ polling <select id="interval"><option value="2000">2 giây</option><option value="200">200 ms</option></select></label><button id="bench">Đo chế độ đang chọn (70 giây)</button></p>
<p id="metrics">CPU/heap: đang chờ…</p><p id="benchStatus">Mỗi lượt: ổn định 10 giây, đo 60 giây. Chỉ mở một tab.</p><div class="scroll"><table><thead><tr><th>Polling</th><th>CPU TB hai lõi (%)</th><th>Heap TB / thấp nhất mẫu (B)</th><th>API req/s</th><th>Độ trễ TB / lỗi</th></tr></thead><tbody id="results"></tbody></table></div>
<p id="status" role="status">Đang kết nối…</p><canvas id="c" width="820" height="300"></canvas><p class="muted">Tối đa 60 mẫu RAM, chu kỳ lấy mẫu 2 giây. Khởi động lại ESP32 sẽ mất lịch sử. Trục ngang: uptime (giây).</p></section>
<script>
// Chọn tính năng giao diện theo bài; bốn khóa tương ứng bốn đại lượng cảm biến.
const VARIANT=3,keys=['temp','hum','lux','pot'];
// H chứa lịch sử nhận từ ESP32; polling mặc định 2 giây, measure chứa lượt đo hiệu năng.
let H=[],pollMs=2000,measure=null;
const el=id=>document.getElementById(id),valid=v=>typeof v==='number'&&Number.isFinite(v);
// Ngưỡng dưới/trên cho từng đại lượng dùng ở BTMR2; chỉ lưu trong phiên trang web.
const limits={temp:[18,30],hum:[30,70],lux:[100,1000],pot:[0,3000]};
// BTMR2: tô thẻ đỏ và cập nhật thông báo khi giá trị hợp lệ nằm ngoài ngưỡng.
function mark(d){if(VARIANT!==2)return;for(const k of keys){const [lo,hi]=limits[k];el('card_'+k).classList.toggle('alarm',valid(d[k])&&(d[k]<lo||d[k]>hi));}const k=el('key').value,v=d[k];el('alarmText').textContent=!valid(v)?'Chưa có dữ liệu hợp lệ.':v<limits[k][0]||v>limits[k][1]?'Cảnh báo: ngoài ngưỡng.':'Trong ngưỡng.';}
// Vẽ bằng canvas thuần: chọn đại lượng, tính miền trục tung, bỏ qua mẫu không hợp lệ.
function draw(){const k=el('key').value,c=el('c'),x=c.getContext('2d'),values=H.map(s=>s[k]).filter(valid);
 x.clearRect(0,0,c.width,c.height);if(!values.length){x.fillText('Chưa có mẫu hợp lệ',60,40);return;}
 let mn=Math.min(...values),mx=Math.max(...values);if(VARIANT===2){mn=Math.min(mn,limits[k][0]);mx=Math.max(mx,limits[k][1]);}
 const pad=Math.max((mx-mn)*.1,1);mn-=pad;mx+=pad;
// Ánh xạ chỉ số mẫu và giá trị đo sang tọa độ pixel trong vùng biểu đồ.
 const left=65,right=c.width-16,top=20,bottom=c.height-38,py=v=>bottom-(v-mn)*(bottom-top)/(mx-mn),px=i=>left+i*(right-left)/Math.max(1,H.length-1);
// Tô vùng ngoài ngưỡng màu đỏ và vẽ hai đường ngưỡng bằng nét đứt.
 if(VARIANT===2){const [lo,hi]=limits[k];x.fillStyle='rgba(220,38,38,.15)';x.fillRect(left,top,right-left,py(hi)-top);x.fillRect(left,py(lo),right-left,bottom-py(lo));x.strokeStyle='#dc2626';x.setLineDash([5,4]);for(const t of [lo,hi]){x.beginPath();x.moveTo(left,py(t));x.lineTo(right,py(t));x.stroke();}x.setLineDash([]);}
 x.font='12px system-ui';x.lineWidth=1;x.fillStyle='#475569';x.strokeStyle='#cbd5e1';for(let i=0;i<=4;i++){const v=mn+(mx-mn)*i/4,y=py(v);x.beginPath();x.moveTo(left,y);x.lineTo(right,y);x.stroke();x.fillText(v.toFixed(1),2,y+4);}
 x.fillText(String(H[0].uptime)+' s',left,bottom+24);x.fillText(String(H[H.length-1].uptime)+' s',right-60,bottom+24);
 x.strokeStyle='#2563eb';x.fillStyle='#2563eb';x.lineWidth=2;x.beginPath();let pen=false;
// Ngắt đường tại mẫu lỗi để không nối qua khoảng dữ liệu bị thiếu.
 H.forEach((s,i)=>{if(!valid(s[k])){pen=false;return;}const a=px(i),b=py(s[k]);if(pen)x.lineTo(a,b);else x.moveTo(a,b);pen=true;});x.stroke();
 H.forEach((s,i)=>{if(valid(s[k])){x.beginPath();x.arc(px(i),py(s[k]),2,0,Math.PI*2);x.fill();}});
}
// Gọi API không dùng cache, hủy yêu cầu sau 4 giây và báo lỗi nếu HTTP không thành công.
async function getJSON(path){const controller=new AbortController(),timer=setTimeout(()=>controller.abort(),4000);try{const r=await fetch(path,{cache:'no-store',signal:controller.signal});if(!r.ok)throw Error('HTTP '+r.status);return await r.json();}finally{clearTimeout(timer);}}
// Đọc API mẫu hiện tại và lịch sử, cập nhật thẻ/biểu đồ rồi lên lịch lượt tiếp.
async function poll(){const started=performance.now();try{
 const d=await getJSON('/api/sensors'),h=await getJSON('/api/history');
 for(const k of keys)el(k).textContent=valid(d[k])?(k==='pot'?d[k]:d[k].toFixed(1)):'--';
 H=h;el('up').textContent='uptime '+d.uptime+' s';mark(d);draw();el('status').textContent='Đã cập nhật · polling '+pollMs+' ms';
 if(measure){measure.latency+=performance.now()-started;measure.rounds++;}
 }catch(e){el('status').textContent='Mất kết nối: '+e.message;if(measure)measure.errors++;}
// Trừ thời gian xử lý khỏi chu kỳ; không chồng nhiều lượt polling khi mạng chậm.
 setTimeout(poll,Math.max(0,pollMs-(performance.now()-started)));}
el('key').addEventListener('change',()=>{if(VARIANT===2)loadLimits();draw();});

let activeRun=false;
// Đổi riêng tốc độ hỏi API giữa 200 ms và 2 giây; chu kỳ đọc cảm biến vẫn là 2 giây.
el('interval').onchange=()=>{pollMs=Number(el('interval').value);};
// Lấy CPU/heap mỗi 5 giây; không đếm lại mẫu CPU có cùng dấu thời gian.
async function metrics(){try{const m=await getJSON('/api/metrics');el('metrics').textContent='CPU '+(valid(m.cpu_avg_pct)?m.cpu_avg_pct.toFixed(1)+'%':'chưa sẵn sàng')+' · heap '+m.heap_free+' B · min từ boot '+m.heap_min_boot+' B';if(measure&&performance.now()-measure.start>=5000){if(valid(m.cpu_avg_pct)&&m.cpu_stamp_ms!==measure.lastCpuStamp){measure.cpu.push(m.cpu_avg_pct);measure.lastCpuStamp=m.cpu_stamp_ms;}measure.heap.push(m.heap_free);}}catch(e){el('metrics').textContent='Chưa đọc được số đo: '+e.message;}setTimeout(metrics,5000);}
// Chờ bất đồng bộ trong trình duyệt, không khóa giao diện hay vòng lặp ESP32.
const wait=ms=>new Promise(resolve=>setTimeout(resolve,ms));
// Mỗi lượt đo: ổn định 10 giây rồi đo 60 giây; khóa nút và bộ chọn để tránh trộn chế độ.
el('bench').onclick=async()=>{if(activeRun)return;activeRun=true;el('bench').disabled=true;el('interval').disabled=true;const mode=pollMs;
 try{el('benchStatus').textContent='Đang ổn định 10 giây ở '+mode+' ms…';await wait(10000);const first=await getJSON('/api/metrics');
 const run={lastCpuStamp:first.cpu_stamp_ms,start:performance.now(),cpu:[],heap:[],latency:0,rounds:0,errors:0};measure=run;el('benchStatus').textContent='Đang đo trong 60 giây…';await wait(60000);measure=null;
// Tổng hợp CPU, heap, tốc độ API và độ trễ từ dữ liệu thực thu trong lượt đo.
 const end=await getJSON('/api/metrics'),duration=(performance.now()-run.start)/1000,avg=a=>a.reduce((s,v)=>s+v,0)/a.length;
// Thêm một hàng kết quả để so sánh hai chế độ; không tự giả định polling nhanh sẽ tải cao hơn.
 const row=el('results').insertRow();const cells=[mode+' ms',run.cpu.length?avg(run.cpu).toFixed(1):'N/A',run.heap.length?avg(run.heap).toFixed(0)+' / '+Math.min(...run.heap):'N/A',((end.sensor_requests+end.history_requests-first.sensor_requests-first.history_requests)/duration).toFixed(2), (run.rounds?(run.latency/run.rounds).toFixed(1)+' ms':'N/A')+' / '+run.errors];for(const v of cells)row.insertCell().textContent=v;
 el('benchStatus').textContent='Đã đo '+duration.toFixed(1)+' s, '+run.cpu.length+' mẫu CPU. Chuyển chế độ để đo lượt tiếp theo.';
 }catch(e){measure=null;el('benchStatus').textContent='Không hoàn tất phép đo: '+e.message;}finally{activeRun=false;el('bench').disabled=false;el('interval').disabled=false;}};metrics();

poll();
</script></html>)DASH40";
