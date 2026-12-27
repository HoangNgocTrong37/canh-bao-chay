// TrangWeb.h - Trang giám sát tại đường dẫn "/" (mục 2.8.4). Không dùng tài nguyên từ Internet.
#pragma once
#include <pgmspace.h>

const char TRANG_WEB[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="vi"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Giám sát cháy nhà trọ</title>
<style>
*{box-sizing:border-box}body{margin:0;padding:16px;background:#f3f4f6;color:#1a1d21;font:16px/1.45 system-ui,"Segoe UI",Roboto,sans-serif}
main{max-width:760px;margin:auto}h1{font-size:21px;margin:0 0 4px}.phu{color:#555c66;margin:0 0 14px}
.the{background:#fff;border:1px solid #d5d9df;border-left:10px solid #2e7d4f;border-radius:8px;padding:14px 16px;margin:0 0 12px}
.m1{border-left-color:#b7860b}.m2{border-left-color:#d2560b;background:#fff4ea}.m3{border-left-color:#c01818;background:#fdeaea}.mat{border-left-color:#6b7280;background:#eceef1}
.dau{display:flex;justify-content:space-between;gap:12px;flex-wrap:wrap}.ten{font-size:19px;font-weight:700}.muc{font-size:19px;font-weight:700}
.m1 .muc{color:#8a6400}.m2 .muc{color:#a83f00}.m3 .muc{color:#a80f0f}.m0 .muc{color:#1f6b40}
dl{display:grid;grid-template-columns:repeat(auto-fit,minmax(130px,1fr));gap:8px 16px;margin:10px 0 0}dt{color:#555c66;font-size:13px}dd{margin:0;font-weight:600;font-variant-numeric:tabular-nums}
.loi{margin:10px 0 0;color:#a80f0f;font-weight:600}button{font:inherit;font-weight:600;padding:12px 18px;border:0;border-radius:8px;background:#1f3a5f;color:#fff;cursor:pointer}button:disabled{background:#8a94a3}
a{color:#1f4f8f}.hang{display:flex;gap:18px;align-items:center;flex-wrap:wrap;margin-top:16px}#mat{display:none;background:#c01818;color:#fff;padding:10px 14px;border-radius:8px;margin-bottom:12px}
</style></head><body><main>
<h1>Giám sát cháy nhà trọ</h1><p class="phu" id="gw">Đang tải…</p>
<div id="mat">Không liên lạc được với Gateway. Số liệu bên dưới có thể đã cũ.</div>
<div id="ds"></div>
<div class="hang"><button id="tat" disabled>Tắt tiếng còi trung tâm 2 phút</button><a href="/api/log">Tải nhật ký CSV</a></div>
<p class="phu" style="margin-top:14px">Nút này chỉ tắt tiếng còi ở Gateway, không xóa cảnh báo. Còi trong phòng phải tắt bằng nút tại phòng đó.</p>
</main><script>
var TEN=["An toàn","Theo dõi","CẢNH BÁO","NGUY HIỂM"],$=function(i){return document.getElementById(i)},hong=0;
function o(t,v){return "<div><dt>"+t+"</dt><dd>"+v+"</dd></div>"}
function so(v,n){return v===null?"lỗi":v.toFixed(n).replace(".",",")}
function tuoi(s){return s<60?s+" giây trước":Math.floor(s/60)+" phút trước"}
function ve(d){
 $("gw").textContent=(d.gio||"Chưa có giờ")+" · "+(d.mat_dien?"Gateway chạy bằng pin":"Điện lưới bình thường")+" · "+(d.wifi?"có Wi-Fi":"không có Wi-Fi")+(d.lora?"":" · LỖI LORA")+(d.telegram_cho?" · "+d.telegram_cho+" tin Telegram chờ gửi":"");
 d.phong.sort(function(a,b){return b.muc-a.muc||b.mat_ket_noi-a.mat_ket_noi||a.id-b.id});
 $("ds").innerHTML=d.phong.map(function(p){
  var L=[];if(p.mat_ket_noi)L.push(p.co_tin?"Mất kết nối. Số liệu là lần nhận cuối cùng":"Mất kết nối, chưa nhận được tin nào");
  if(p.loi_nhiet)L.push("Lỗi cảm biến nhiệt");if(p.loi_khi)L.push("Lỗi cảm biến khí");if(p.loi_khoi)L.push("Lỗi cảm biến khói");if(p.lech_nen)L.push("Giá trị nền lệch, cần hiệu chuẩn lại");
  var h='<div class="the '+(p.co_tin&&(p.muc>1||!p.mat_ket_noi)?"m"+p.muc:"mat")+'"><div class="dau"><span class="ten">Phòng '+p.id+'</span><span class="muc">'+(p.co_tin?TEN[p.muc]:"Đang chờ tin")+"</span></div>";
  if(p.co_tin)h+="<dl>"+o("Nhiệt độ",so(p.nhiet,1)+(p.nhiet===null?"":" °C"))+o("Tăng nhiệt",so(p.toc_do,1)+" °C/phút")+o("Khí tăng",p.dang_say?"đang sấy":p.khi+" %")+o("Khói tăng",so(p.khoi/1000,2)+" V")+o("Rủi ro",p.rui_ro+"/100")+o("Nguồn",p.mat_dien?"Pin dự phòng":"Điện lưới")+o("RSSI",p.rssi+" dBm")+o("Nhận tin",tuoi(p.tuoi))+"</dl>";
  return h+(L.length?'<p class="loi">'+L.join(". ")+".</p>":"")+"</div>"}).join("");
 $("tat").disabled=!d.co_the_tat;$("tat").textContent=d.dang_tat?"Còi trung tâm đang tắt tiếng":"Tắt tiếng còi trung tâm 2 phút"}
function lay(){fetch("/api/status",{cache:"no-store"}).then(function(r){return r.json()}).then(function(d){hong=0;$("mat").style.display="none";ve(d)}).catch(function(){if(++hong>2)$("mat").style.display="block"}).finally(function(){setTimeout(lay,2000)})}
$("tat").onclick=function(){fetch("/api/silence",{method:"POST",headers:{"X-Bao-Chay":"1"}})};lay();
</script></body></html>)HTML";
