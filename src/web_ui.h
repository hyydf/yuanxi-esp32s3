#pragma once
#include <Arduino.h>

// Web console for the Yuanxi four-colour display application.
// Kept as one PROGMEM string so the firmware has no filesystem dependency for
// its UI. Application UI and interactions are authored by hyydf.
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!doctype html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>鸢息 · 四色墨水屏智能终端</title>
<style>
:root{
  --bg:#F4F7FB;--g1:rgba(120,180,255,.28);--g2:rgba(255,175,205,.24);
  --cd:#fff;--cb:rgba(120,150,200,.20);--ch:rgba(120,150,200,.07);
  --cs:0 8px 30px rgba(90,120,170,.10);
  --sf:rgba(245,249,255,.78);--sb:rgba(120,150,200,.18);
  --tx:#22303F;--t2:rgba(70,95,125,.66);
  --ac:#4C8DFF;--a2:#7FD1FF;--ag:rgba(76,141,255,.26);
  --ok:#1F9D55;--er:#E0453A;--wn:#DA8400;
  --hv:rgba(76,141,255,.09);--tg:rgba(76,141,255,.16);
  --deco:"";
}
/* Weather-driven themes. The active theme is chosen from the current WMO code
   and wind speed; precipitation always wins over wind. */
[data-theme="rain"]{
  --bg:#E7EEF8;--g1:rgba(64,124,200,.30);--g2:rgba(116,156,226,.20);
  --cd:rgba(255,255,255,.88);--cb:rgba(78,120,180,.25);--ch:rgba(78,120,180,.07);
  --cs:0 10px 34px rgba(48,78,128,.16);
  --sf:rgba(245,249,255,.86);--sb:rgba(78,120,180,.22);
  --tx:#1B2B3A;--t2:rgba(55,80,110,.70);
  --ac:#3371C6;--a2:#7FB8F5;--ag:rgba(51,113,198,.28);
  --hv:rgba(51,113,198,.10);--tg:rgba(51,113,198,.18);
}
[data-theme="snow"]{
  --bg:#DEEAF7;--g1:rgba(110,170,240,.42);--g2:rgba(200,228,255,.50);
  --cd:rgba(255,255,255,.93);--cb:rgba(108,148,198,.24);--ch:rgba(108,148,198,.06);
  --cs:0 10px 34px rgba(90,125,170,.14);
  --sf:rgba(250,253,255,.90);--sb:rgba(108,148,198,.22);
  --tx:#223547;--t2:rgba(68,94,124,.66);
  --ac:#4A7FC4;--a2:#9CCBFA;--ag:rgba(74,127,196,.26);
  --hv:rgba(74,127,196,.09);--tg:rgba(74,127,196,.16);
}
[data-theme="wind"]{
  --bg:#EDF7F4;--g1:rgba(66,180,160,.25);--g2:rgba(150,215,195,.20);
  --cd:rgba(255,255,255,.90);--cb:rgba(76,150,136,.24);--ch:rgba(76,150,136,.07);
  --cs:0 10px 34px rgba(55,120,110,.13);
  --sf:rgba(248,253,251,.88);--sb:rgba(76,150,136,.22);
  --tx:#1F3835;--t2:rgba(55,95,88,.68);
  --ac:#238B7F;--a2:#6FD0C0;--ag:rgba(35,139,127,.26);
  --hv:rgba(35,139,127,.10);--tg:rgba(35,139,127,.17);
}
[data-theme="sunny"]{
  --bg:#FFF9EE;--g1:rgba(255,198,92,.34);--g2:rgba(255,150,90,.17);
  --cd:rgba(255,255,255,.92);--cb:rgba(190,150,90,.24);--ch:rgba(190,150,90,.07);
  --cs:0 10px 34px rgba(160,120,60,.13);
  --sf:rgba(255,252,244,.90);--sb:rgba(190,150,90,.22);
  --tx:#3A2C1D;--t2:rgba(108,84,56,.66);
  --ac:#C9821E;--a2:#F5C15C;--ag:rgba(201,130,30,.27);
  --hv:rgba(201,130,30,.10);--tg:rgba(201,130,30,.18);
}
[data-theme="sunny"][data-night="1"]{
  --bg:#121B2B;--g1:rgba(70,110,190,.28);--g2:rgba(150,110,210,.16);
  --cd:rgba(23,33,49,.90);--cb:rgba(120,150,190,.24);--ch:rgba(120,150,190,.08);
  --cs:0 10px 34px rgba(0,0,0,.38);
  --sf:rgba(26,36,52,.88);--sb:rgba(120,150,190,.24);
  --tx:#E8EEF6;--t2:rgba(170,195,220,.72);
  --ac:#6FA8FF;--a2:#9FD8FF;--ag:rgba(111,168,255,.30);
  --ok:#3ED27A;--er:#FF6B60;--wn:#FFB84D;
  --hv:rgba(111,168,255,.12);--tg:rgba(111,168,255,.20);
}
[data-theme="cloudy"]{
  --bg:#EEF2F6;--g1:rgba(136,158,184,.26);--g2:rgba(186,198,214,.24);
  --cd:rgba(255,255,255,.88);--cb:rgba(112,134,160,.24);--ch:rgba(112,134,160,.07);
  --cs:0 10px 34px rgba(80,100,125,.12);
  --sf:rgba(248,251,254,.86);--sb:rgba(112,134,160,.22);
  --tx:#24313E;--t2:rgba(72,88,108,.68);
  --ac:#5E7189;--a2:#9FB0C4;--ag:rgba(94,113,137,.25);
  --hv:rgba(94,113,137,.09);--tg:rgba(94,113,137,.16);
}
*{box-sizing:border-box;transition:background-color .3s,border-color .3s,color .25s,box-shadow .3s}
html,body{margin:0}
body{
  font-family:"Segoe UI",system-ui,-apple-system,"PingFang SC","Microsoft YaHei",Roboto,sans-serif;
  background:radial-gradient(1200px 800px at 18% -12%,var(--g1),transparent 62%),
             radial-gradient(900px 620px at 102% -4%,var(--g2),transparent 58%),var(--bg);
  color:var(--tx);min-height:100vh;line-height:1.55;
}
.wrap{max-width:1280px;margin:0 auto;padding:22px 16px 64px;position:relative;z-index:1}

/* weather effects: particles above the console, sky and clouds layered */
#weatherFx{position:fixed;inset:0;z-index:3;pointer-events:none;overflow:hidden}
#fxCanvas{width:100%;height:100%;display:block;opacity:0;transition:opacity .8s ease}
body[data-theme="rain"] #fxCanvas,body[data-theme="snow"] #fxCanvas,
body[data-theme="wind"] #fxCanvas,body[data-theme="sunny"] #fxCanvas{opacity:1}

/* sun / moon: cartoon line-and-gradient icons */
.skyLayer{position:fixed;inset:0;z-index:0;pointer-events:none;overflow:hidden}
.sunArt,.moonArt{position:absolute;top:-50px;right:13%;width:270px;height:270px;opacity:0;
  transition:opacity .9s ease,transform .9s ease;transform:scale(.96)}
body[data-theme="sunny"][data-night="0"] .sunArt{opacity:1;transform:scale(1)}
body[data-theme="sunny"][data-night="1"] .moonArt{opacity:1;transform:scale(1)}
.sunArt{filter:drop-shadow(0 0 32px rgba(245,180,60,.45))}
.moonArt{top:-46px;right:14%;width:250px;height:250px;
  filter:drop-shadow(0 0 28px rgba(180,205,255,.38))}
.windArt{position:absolute;left:2vw;bottom:16px;width:150px;opacity:0;
  transition:opacity .9s ease;filter:drop-shadow(0 8px 16px rgba(80,130,120,.16))}
body[data-theme="wind"] .windArt{opacity:.42}
body[data-theme="sunny"]::before{content:"";position:fixed;top:-20vh;right:-14vw;width:62vw;height:62vw;
  border-radius:50%;z-index:0;pointer-events:none;
  background:radial-gradient(circle,rgba(255,206,92,.42),rgba(255,196,80,.13) 42%,transparent 68%);
  animation:sunPulse 10s ease-in-out infinite}
body[data-theme="sunny"][data-night="1"]::before{
  background:radial-gradient(circle,rgba(150,190,255,.17),transparent 66%);animation:none}
body[data-theme="rain"]::before{content:"";position:fixed;inset:0;z-index:0;pointer-events:none;
  background:linear-gradient(180deg,rgba(28,66,124,.13),transparent 42%,rgba(28,66,124,.06))}
body[data-theme="snow"]::before{content:"";position:fixed;inset:0;z-index:0;pointer-events:none;
  background:radial-gradient(ellipse at 50% -8%,rgba(255,255,255,.62),transparent 62%)}
body[data-theme="wind"]::before{content:"";position:fixed;inset:0;z-index:0;pointer-events:none;
  background:linear-gradient(105deg,transparent 20%,rgba(105,205,185,.16) 42%,rgba(105,205,185,.08) 55%,transparent 78%);
  animation:windSweep 5.5s ease-in-out infinite}

/* wind sway */
body[data-theme="wind"] .hdr{transform-origin:50% 10%;animation:swayHeader 5.2s ease-in-out infinite}
body[data-theme="wind"] .tabs{transform-origin:50% 10%;animation:swayTabs 6.4s ease-in-out infinite}
body[data-theme="wind"] .card{transform-origin:50% 6%;animation:swayCard 7.2s ease-in-out infinite;will-change:transform}
body[data-theme="wind"] .card:nth-child(2n){animation-duration:8.1s;animation-direction:alternate-reverse}
body[data-theme="wind"] .card:nth-child(3n){animation-duration:9.3s}

/* clouds: cartoon cloud art, semi-transparent above the cards */
.cloudLayer{position:fixed;inset:0;z-index:2;pointer-events:none;overflow:hidden}
.cloudArt,.rainArt,.snowArt{position:absolute;display:block;height:auto;opacity:0;
  transition:opacity .9s ease;animation:cloudDrift 80s linear infinite;
  filter:drop-shadow(0 14px 26px rgba(70,90,120,.18))}
body[data-theme="cloudy"] .cloudArt{opacity:.40}
body[data-theme="cloudy"] .cloudArt.c2{opacity:.33}
body[data-theme="cloudy"] .cloudArt.c3{opacity:.26}
body[data-theme="rain"] .rainArt,body[data-theme="snow"] .snowArt{opacity:.50}
body[data-theme="rain"] .cloudArt.c2,body[data-theme="snow"] .cloudArt.c2{opacity:.14}
.cloudArt.c1{left:-2vw;top:-110px;width:320px}
.cloudArt.c2{right:0;top:-10px;width:250px;transform:scaleX(-1);animation-duration:94s;animation-direction:reverse}
.cloudArt.c3{left:72vw;top:58vh;width:210px;animation-duration:104s}
.rainArt,.snowArt{left:-2vw;top:-100px;width:300px;animation-duration:88s}

@keyframes sunPulse{0%,100%{transform:scale(1);opacity:.82}50%{transform:scale(1.07);opacity:1}}
@keyframes swayHeader{0%,100%{transform:rotate(0) translateX(0)}20%{transform:rotate(.62deg) translateX(2px)}46%{transform:rotate(-.44deg) translateX(-1.5px)}72%{transform:rotate(.28deg) translateX(1px)}}
@keyframes swayTabs{0%,100%{transform:rotate(0) translateX(0)}26%{transform:rotate(-.34deg) translateX(-1px)}58%{transform:rotate(.4deg) translateX(1.5px)}}
@keyframes swayCard{0%,100%{transform:rotate(0) translateX(0)}24%{transform:rotate(.46deg) translateX(1.5px)}56%{transform:rotate(-.34deg) translateX(-1px)}80%{transform:rotate(.22deg)}}
@keyframes windSweep{0%{transform:translateX(-60%)}50%{transform:translateX(10%)}100%{transform:translateX(60%)}}
@keyframes cloudDrift{0%{translate:-4vw 0}50%{translate:7vw 0}100%{translate:-4vw 0}}
@media (max-width:700px){
  .sunArt,.moonArt{width:200px;height:200px;top:-34px;right:-24px}
  .moonArt{width:185px;height:185px}
  .windArt{width:130px;bottom:12px;left:1vw}
  .cloudArt.c1{width:220px}
  .cloudArt.c2{width:180px}
  .cloudArt.c3{width:150px}
  .rainArt,.snowArt{width:220px}
}
@media (prefers-reduced-motion:reduce){
  #fxCanvas{display:none}
  body[data-theme="wind"] .hdr,body[data-theme="wind"] .tabs,body[data-theme="wind"] .card,
  body[data-theme="sunny"]::before,body[data-theme="wind"]::before,
  .cloudArt,.rainArt,.snowArt,.windArt{animation:none!important}
}

/* header */
.hdr{display:flex;gap:14px;align-items:flex-start;justify-content:space-between;flex-wrap:wrap;margin-bottom:18px}
.brand{display:flex;gap:12px;align-items:center}
.mark{width:44px;height:44px;border-radius:14px;flex:none;
  background:linear-gradient(135deg,var(--ac),var(--a2));box-shadow:0 8px 22px var(--ag);
  display:grid;place-items:center;color:#fff;font-weight:800;font-size:17px;letter-spacing:-.5px}
.title{font-size:21px;font-weight:800;letter-spacing:-.2px;margin:0}
.subtitle{color:var(--t2);font-size:12.5px;margin-top:1px}
.tools{display:flex;gap:8px;align-items:center;flex-wrap:wrap}
.pill{font-size:12px;color:var(--t2);padding:7px 12px;border:1px solid var(--cb);
  border-radius:999px;background:var(--sf);white-space:nowrap;display:inline-flex;align-items:center;gap:6px}
.pill.ok{color:var(--ok);border-color:rgba(31,157,85,.42)}
.pill.warn{color:var(--wn);border-color:rgba(218,132,0,.42)}
.pill.bad{color:var(--er);border-color:rgba(224,69,58,.42)}
.sceneSelect{width:auto;min-width:104px;padding:7px 10px;border-radius:999px;font-size:12px;
  background:var(--sf);border:1px solid var(--cb);color:var(--t2);cursor:pointer}
.dot{width:7px;height:7px;border-radius:50%;background:var(--wn);flex:none}
.dot.ok{background:var(--ok)}.dot.bad{background:var(--er)}
.dot.themeDot{background:var(--ac);box-shadow:0 0 0 3px var(--ag)}

/* tabs */
.tabs{display:flex;gap:6px;margin:0 0 18px;padding:5px;border:1px solid var(--cb);
  border-radius:14px;background:var(--sf);width:100%;max-width:100%;overflow:auto}
.tab{border:1px solid transparent;background:transparent;color:var(--t2);padding:9px 16px;
  border-radius:10px;font:inherit;font-size:13px;font-weight:600;cursor:pointer;white-space:nowrap;
  flex:1 0 auto}
.tab:hover{background:var(--hv);color:var(--tx)}
.tab.active{background:linear-gradient(135deg,var(--ac),var(--a2));color:#fff;
  box-shadow:0 6px 18px var(--ag)}

/* layout + cards */
.grid{display:grid;grid-template-columns:repeat(12,minmax(0,1fr));gap:16px}
.card{grid-column:span 12;position:relative;background:var(--cd);border:1px solid var(--cb);
  border-radius:18px;box-shadow:var(--cs);overflow:hidden;min-width:0}
.card>.hd{padding:16px 20px 0;display:flex;justify-content:space-between;
  align-items:center;gap:12px;flex-wrap:wrap}
.card>.bd{padding:14px 20px 20px}
.card h2{margin:0;font-size:13px;font-weight:750;letter-spacing:.06em;
  text-transform:uppercase;color:var(--t2)}
.s3{grid-column:span 3}.s4{grid-column:span 4}.s5{grid-column:span 5}
.s6{grid-column:span 6}.s7{grid-column:span 7}.s8{grid-column:span 8}
.s9{grid-column:span 9}.s12{grid-column:span 12}
@media(max-width:900px){.s3,.s4,.s5,.s6,.s7,.s8,.s9{grid-column:span 12}}

.value{font-size:22px;font-weight:800;letter-spacing:-.3px;overflow-wrap:anywhere}
.value.lg{font-size:34px;letter-spacing:-1px}
.small{font-size:12px;color:var(--t2)}
.mono{font-family:ui-monospace,SFMono-Regular,Consolas,monospace;font-size:12px}
.good{color:var(--ok)}.warn{color:var(--wn)}.bad{color:var(--er)}

/* buttons + inputs */
.btn{cursor:pointer;border:0;border-radius:12px;padding:10px 15px;font:inherit;font-size:13px;
  font-weight:700;color:#fff;background:linear-gradient(135deg,var(--ac),var(--a2));
  box-shadow:0 6px 20px var(--ag);transition:filter .18s,transform .14s}
.btn:hover{filter:brightness(1.06);transform:translateY(-1px)}
.btn:active{transform:translateY(0)}
.btn.ghost{background:var(--sf);color:var(--tx);border:1px solid var(--cb);box-shadow:none}
.btn.ghost:hover{background:var(--hv);border-color:var(--ac)}
.btn.danger{background:linear-gradient(135deg,#E0453A,#FF8078);box-shadow:0 6px 20px rgba(224,69,58,.26)}
.btn.sm{padding:6px 11px;font-size:12px;border-radius:9px}
.btn:disabled{opacity:.55;cursor:not-allowed;transform:none;filter:none}
input,select,textarea{width:100%;border:1px solid var(--sb);background:var(--sf);color:var(--tx);
  border-radius:12px;padding:10px 12px;font:inherit;font-size:13px;outline:0}
input:focus,select:focus,textarea:focus{border-color:var(--ac);box-shadow:0 0 0 3px var(--tg);background:var(--cd)}
textarea{resize:vertical;min-height:120px}
label{display:block;color:var(--t2);font-size:12px;font-weight:600;margin-bottom:6px}
.field{margin-bottom:13px}
.row{display:flex;gap:10px;align-items:center;flex-wrap:wrap}
.between{justify-content:space-between}
.checkline{display:flex;align-items:center;gap:9px;margin:6px 0 14px}
.checkline input{width:auto;accent-color:var(--ac)}
.checkline label{margin:0;color:var(--tx)}

/* key/value */
.kv{display:grid;grid-template-columns:118px minmax(0,1fr);gap:9px 14px;font-size:13px;align-items:baseline}
.kv .k{color:var(--t2)}
.kv .v{font-weight:700;overflow-wrap:anywhere}

/* meter */
.meter{height:8px;border-radius:6px;background:var(--sb);overflow:hidden;margin-top:10px}
.meter i{display:block;height:100%;border-radius:6px;width:0;
  background:linear-gradient(90deg,var(--er),var(--wn),var(--ok));transition:width .45s}

/* weather hero */
.hero{display:grid;grid-template-columns:minmax(0,1.15fr) minmax(0,1fr) minmax(0,.85fr);
  gap:22px;align-items:center}
@media(max-width:900px){.hero{grid-template-columns:1fr}}
.hero-main{display:flex;align-items:center;gap:18px}
.hero-icon{font-size:58px;line-height:1;filter:drop-shadow(0 8px 18px rgba(0,0,0,.14))}
.hero-temp{font-size:52px;font-weight:850;line-height:.94;letter-spacing:-2.4px}
.hero-unit{font-size:20px;color:var(--t2);letter-spacing:0;font-weight:600}
.hero-desc{font-size:16px;font-weight:750;margin-top:6px}
.hero-meta{display:flex;gap:14px;flex-wrap:wrap;color:var(--t2);font-size:12px;margin-top:5px}
.details{display:grid;grid-template-columns:repeat(2,minmax(96px,1fr));gap:12px 18px}
.detail span{display:block;color:var(--t2);font-size:11px;font-weight:600}
.detail b{font-size:15px}
.city-form{display:grid;gap:9px}
.city-form .row{gap:8px}
.city-form input{flex:1;min-width:110px}

/* forecast */
.fc{display:grid;grid-template-columns:repeat(7,minmax(0,1fr));gap:9px;margin-top:6px}
@media(max-width:900px){.fc{grid-template-columns:repeat(4,minmax(0,1fr))}}
@media(max-width:520px){.fc{grid-template-columns:repeat(3,minmax(0,1fr))}}
.fc-day{border:1px solid var(--cb);border-radius:14px;padding:11px 8px;text-align:center;
  background:var(--sf)}
.fc-day.today{border-color:var(--ac);box-shadow:0 0 0 2px var(--tg) inset}
.fc-name{font-weight:750;font-size:13px}
.fc-date{font-size:10px;color:var(--t2);margin-top:1px}
.fc-icon{font-size:26px;line-height:1;margin:8px 0}
.fc-temp b{font-size:15px}
.fc-temp span{font-size:11px;color:var(--t2);margin-left:4px}
.fc-rain{font-size:10px;color:var(--ac);margin-top:4px;font-weight:600}
.chips{display:flex;gap:6px;flex-wrap:wrap}
.chip{border:1px solid var(--cb);border-radius:999px;padding:4px 10px;font-size:11px;
  background:var(--sf);font-weight:600}

/* calendar */
.cal-head{display:flex;align-items:center;gap:7px}
.cal-head button{padding:5px 10px;border-radius:9px;font-size:12px}
.cal-today{margin:10px 0 14px;padding:12px 14px;border-radius:14px;
  background:var(--hv);border:1px solid var(--tg)}
.cal-today b{font-size:17px}
.cal-today .small{display:block;margin-top:2px}
.cal-wd,.cal-days{display:grid;grid-template-columns:repeat(7,1fr);gap:5px}
.cal-wd div{text-align:center;color:var(--t2);font-size:10px;font-weight:700;padding:4px 0}
.cal-day{min-height:58px;border:1px solid transparent;border-radius:11px;padding:5px 3px;
  text-align:center;background:var(--sf);position:relative}
.cal-day.empty{background:transparent}
.cal-day .dn{font-size:13px;font-weight:700}
.cal-day .lunar{font-size:9px;color:var(--t2);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.cal-day .ev{font-size:9px;font-weight:750;margin-top:2px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.cal-day.today{border-color:var(--ac);background:var(--hv);box-shadow:0 0 0 2px var(--tg) inset}
.cal-day.is-holiday{border-color:rgba(224,69,58,.45);background:rgba(224,69,58,.10)}
.cal-day.is-holiday .ev{color:var(--er)}
.cal-day.is-makeup{border-color:rgba(218,132,0,.45);background:rgba(218,132,0,.10)}
.cal-day.is-makeup .ev{color:var(--wn)}
.cal-day.is-term .ev{color:var(--ok)}
.cal-day.is-festival .ev{color:var(--ac)}
.legend{display:flex;gap:12px;flex-wrap:wrap;align-items:center;color:var(--t2);
  font-size:10px;margin-top:10px}
.cal-stats{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px;margin-top:16px}
.cal-stat{padding:10px 12px;border:1px solid var(--cb);border-radius:12px;background:var(--sf)}
.cal-stat b{display:block;font-size:19px;line-height:1.1}
.cal-stat span{display:block;color:var(--t2);font-size:10.5px;margin-top:3px}
.cal-next{margin-top:10px;padding:10px 12px;border-radius:12px;background:var(--hv);
  border:1px solid var(--tg);font-size:11.5px;color:var(--t2)}
.cal-dot{display:inline-block;width:7px;height:7px;border-radius:50%;margin-right:5px}
.cal-dot.holiday{background:var(--er)}.cal-dot.makeup{background:var(--wn)}
.cal-dot.term{background:var(--ok)}.cal-dot.festival{background:var(--ac)}

/* air / environment */
.env{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:12px 18px}
@media(max-width:620px){.env{grid-template-columns:repeat(2,minmax(0,1fr))}}
.env-item{padding:9px 0;border-bottom:1px solid var(--sb)}
.env-item span{display:block;color:var(--t2);font-size:11px;font-weight:600}
.env-item b{font-size:18px}
.aqi-score{font-size:30px;font-weight:850;line-height:1}
.chart{height:130px;margin-top:12px}
.chart canvas{width:100%;height:100%;display:block}

/* network */
.net-grid{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:12px}
@media(max-width:760px){.net-grid{grid-template-columns:repeat(2,minmax(0,1fr))}}
.net-grid.sys{grid-template-columns:repeat(3,minmax(0,1fr))}
@media(max-width:760px){.net-grid.sys{grid-template-columns:1fr}}
.net-item span{display:block;color:var(--t2);font-size:11px;font-weight:600}
.net-item b{font-size:15px;overflow-wrap:anywhere}
.net-item.wide{grid-column:1/-1}

/* table */
.tbl-wrap{max-height:330px;overflow:auto;border-radius:12px}
table{width:100%;border-collapse:collapse}
th,td{text-align:left;padding:9px 8px;font-size:12.5px;border-bottom:1px solid var(--sb)}
th{color:var(--t2);font-weight:700;font-size:11px;text-transform:uppercase;
  letter-spacing:.05em;position:sticky;top:0;background:var(--cd);z-index:1}
td:last-child,th:last-child{text-align:right}
.net-name{font-weight:750}
.sub{font-size:10.5px;color:var(--t2)}
.empty{padding:22px;text-align:center;color:var(--t2);font-size:13px}

/* bars for channels */
.bars{display:flex;align-items:flex-end;gap:6px;height:150px;padding-top:10px}
.chan{flex:1;min-width:10px;display:flex;flex-direction:column;justify-content:flex-end;
  align-items:center;gap:5px;height:100%}
.chan .bar{width:100%;max-width:26px;border-radius:6px 6px 3px 3px;min-height:3px;
  background:linear-gradient(180deg,var(--ac),var(--a2));transition:height .35s}
.chan .cn{font-size:10px;color:var(--t2);font-weight:700}
.chan .cc{font-size:10px;font-weight:600}

/* events */
.events{display:flex;flex-direction:column;gap:8px;max-height:270px;overflow:auto}
.ev-item{display:flex;gap:10px;align-items:flex-start;border-left:3px solid var(--tg);
  padding:4px 0 4px 11px;font-size:12px}
.ev-item time{color:var(--t2);white-space:nowrap;font-family:ui-monospace,Consolas,monospace;font-size:11px}

/* dashboard shortcuts */
.quick-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:9px}
.quick{border:1px solid var(--cb);background:var(--sf);color:var(--tx);border-radius:13px;
  padding:12px 13px;text-align:left;font:inherit;cursor:pointer}
.quick:hover{background:var(--hv);border-color:var(--ac)}
.quick b{display:block;font-size:12.5px}
.quick span{display:block;margin-top:2px;color:var(--t2);font-size:10.5px}
.quick-note{margin-top:11px;padding:10px 12px;border-radius:12px;background:var(--hv);
  border:1px solid var(--tg);font-size:11.5px;color:var(--t2)}

/* lyrics */
.lyrics-columns{display:grid;grid-template-columns:1fr 1fr;gap:26px;min-height:100%}
.lyrics-column{min-width:0;padding-right:10px;border-right:1px dashed var(--cb)}
.lyrics-column:last-child{border-right:0;padding-right:0}
.lyrics-column div{text-align:left}

/* panel preview */
.preview{border-radius:14px;border:1px solid var(--cb);overflow:hidden;background:#fff;
  aspect-ratio:4/3;display:grid;place-items:center;position:relative}
.preview img{width:100%;height:100%;object-fit:contain;display:block}
.preview canvas{width:100%;height:100%;object-fit:contain;display:block;
  image-rendering:pixelated;image-rendering:crisp-edges}
.preview .ph{color:#889;font-size:12px;text-align:center;padding:20px}
.player-placeholder{height:96px;border:1px dashed var(--cb);border-radius:12px;background:var(--sf);
  display:flex;flex-direction:column;align-items:center;justify-content:center;gap:3px;text-align:center}
.player-placeholder .note{font-size:24px;line-height:1;color:var(--ac)}
.player-placeholder b{font-size:13px}
.player-placeholder small{font-size:10.5px;color:var(--t2)}
.page-grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(112px,1fr));gap:8px;margin-top:12px}
.page-group .page-grid{grid-template-columns:repeat(auto-fit,minmax(112px,1fr))}
.page-groups{display:grid;gap:10px;margin-top:12px}
.page-group{border:1px solid var(--cb);border-radius:14px;padding:10px 11px;background:var(--ch)}
.page-group .page-grid{margin-top:7px}
.page-group-head{display:flex;align-items:center;justify-content:space-between;gap:12px}
.page-group-title{font-size:12px;font-weight:800;letter-spacing:.04em}
.page-group-meta{font-size:10px;color:var(--t2);font-weight:650}
.page-btn{border:1px solid var(--cb);background:var(--sf);color:var(--tx);border-radius:11px;
  padding:9px 8px;font:inherit;font-size:12px;font-weight:650;cursor:pointer;text-align:center}
.page-btn:hover{background:var(--hv);border-color:var(--ac)}
.page-btn.active{background:linear-gradient(135deg,var(--ac),var(--a2));color:#fff;
  border-color:transparent;box-shadow:0 6px 16px var(--ag)}

/* toast */
.toast{position:fixed;left:50%;bottom:26px;transform:translate(-50%,16px);opacity:0;
  pointer-events:none;background:var(--cd);color:var(--tx);padding:11px 18px;border-radius:999px;
  font-weight:700;font-size:13px;border:1px solid var(--cb);box-shadow:0 12px 32px rgba(30,50,80,.22);
  transition:.24s;z-index:50}
.toast.show{opacity:1;transform:translate(-50%,0)}
.footer{text-align:center;color:var(--t2);font-size:11.5px;margin-top:26px}
a{color:var(--ac)}
[hidden]{display:none!important}
</style>
</head>
<body data-theme="cloudy" data-night="0">
<div class="skyLayer" aria-hidden="true">
  <img class="sunArt" alt="" src="data:image/svg+xml;base64,PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA2NCA2NCIgd2lkdGg9IjY0IiBoZWlnaHQ9IjY0IiByb2xlPSJpbWciPjx0aXRsZT5DbGVhciBkYXk8L3RpdGxlPjxkZWZzPjxsaW5lYXJHcmFkaWVudCBpZD0id3RjLWNsZWFyLWRheS1zdW4iIHgxPSIwIiB5MT0iMCIgeDI9IjEiIHkyPSIxIj48c3RvcCBvZmZzZXQ9IjAiIHN0b3AtY29sb3I9IiNGQ0QzNEQiLz48c3RvcCBvZmZzZXQ9IjEiIHN0b3AtY29sb3I9IiNGNTlFMEIiLz48L2xpbmVhckdyYWRpZW50PjwvZGVmcz48c3R5bGU+Lnd0Yy1jbGVhci1kYXktcmF5c3t0cmFuc2Zvcm0tYm94OmZpbGwtYm94O3RyYW5zZm9ybS1vcmlnaW46Y2VudGVyO2FuaW1hdGlvbjp3dGMtY2xlYXItZGF5LXNwaW4gMjRzIGxpbmVhciBpbmZpbml0ZX1Aa2V5ZnJhbWVzIHd0Yy1jbGVhci1kYXktc3Bpbnt0b3t0cmFuc2Zvcm06cm90YXRlKDM2MGRlZyl9fUBtZWRpYSAocHJlZmVycy1yZWR1Y2VkLW1vdGlvbjpyZWR1Y2Upeyp7YW5pbWF0aW9uOm5vbmUhaW1wb3J0YW50fX08L3N0eWxlPjxwYXRoIGNsYXNzPSJ3dGMtY2xlYXItZGF5LXJheXMiIGQ9Ik00OC45IDMyTDU0Ljc1IDMyTTQzLjk1IDQzLjk1TDQ4LjA5IDQ4LjA5TTMyIDQ4LjlMMzIgNTQuNzVNMjAuMDUgNDMuOTVMMTUuOTEgNDguMDlNMTUuMSAzMkw5LjI1IDMyTTIwLjA1IDIwLjA1TDE1LjkxIDE1LjkxTTMyIDE1LjFMMzIgOS4yNU00My45NSAyMC4wNUw0OC4wOSAxNS45MSIgc3Ryb2tlPSIjRjU5RTBCIiBzdHJva2Utd2lkdGg9IjMuNTEiIHN0cm9rZS1saW5lY2FwPSJyb3VuZCIvPjxjaXJjbGUgY3g9IjMyIiBjeT0iMzIiIHI9IjEzIiBmaWxsPSJ1cmwoI3d0Yy1jbGVhci1kYXktc3VuKSIvPjwvc3ZnPgo=">
  <img class="moonArt" alt="" src="data:image/svg+xml;base64,PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA2NCA2NCIgd2lkdGg9IjY0IiBoZWlnaHQ9IjY0IiByb2xlPSJpbWciPjx0aXRsZT5DbGVhciBuaWdodDwvdGl0bGU+PGRlZnM+PGxpbmVhckdyYWRpZW50IGlkPSJ3dGMtY2xlYXItbmlnaHQtbW9vbiIgeDE9IjAiIHkxPSIwIiB4Mj0iMSIgeTI9IjEiPjxzdG9wIG9mZnNldD0iMCIgc3RvcC1jb2xvcj0iI0UwRTdGRiIvPjxzdG9wIG9mZnNldD0iMSIgc3RvcC1jb2xvcj0iI0E1QjRGQyIvPjwvbGluZWFyR3JhZGllbnQ+PC9kZWZzPjxzdHlsZT5Aa2V5ZnJhbWVzIHd0Yy1jbGVhci1uaWdodC10d3swJSwxMDAle29wYWNpdHk6MTt0cmFuc2Zvcm06c2NhbGUoMSl9NTAle29wYWNpdHk6LjM1O3RyYW5zZm9ybTpzY2FsZSguNyl9fS53dGMtY2xlYXItbmlnaHQtdDB7dHJhbnNmb3JtLWJveDpmaWxsLWJveDt0cmFuc2Zvcm0tb3JpZ2luOmNlbnRlcjthbmltYXRpb246d3RjLWNsZWFyLW5pZ2h0LXR3IDIuNHMgZWFzZS1pbi1vdXQgMHMgaW5maW5pdGV9Lnd0Yy1jbGVhci1uaWdodC10MXt0cmFuc2Zvcm0tYm94OmZpbGwtYm94O3RyYW5zZm9ybS1vcmlnaW46Y2VudGVyO2FuaW1hdGlvbjp3dGMtY2xlYXItbmlnaHQtdHcgMi40cyBlYXNlLWluLW91dCAtMS4xcyBpbmZpbml0ZX1AbWVkaWEgKHByZWZlcnMtcmVkdWNlZC1tb3Rpb246cmVkdWNlKXsqe2FuaW1hdGlvbjpub25lIWltcG9ydGFudH19PC9zdHlsZT48cGF0aCBkPSJNNDcuMzQgMzkuOTdBMTkgMTkgMCAxIDEgMjkuMzYgMTZBMTUuMiAxNS4yIDAgMCAwIDQ3LjM0IDM5Ljk3WiIgZmlsbD0idXJsKCN3dGMtY2xlYXItbmlnaHQtbW9vbikiLz48cGF0aCBjbGFzcz0id3RjLWNsZWFyLW5pZ2h0LXQwIiBkPSJNNDcgMTBRNDggMTQgNTIgMTVRNDggMTYgNDcgMjBRNDYgMTYgNDIgMTVRNDYgMTQgNDcgMTBaIiBmaWxsPSIjQzdEMkZFIi8+PHBhdGggY2xhc3M9Ind0Yy1jbGVhci1uaWdodC10MSIgZD0iTTU0IDI2LjhRNTQuNjQgMjkuMzYgNTcuMiAzMFE1NC42NCAzMC42NCA1NCAzMy4yUTUzLjM2IDMwLjY0IDUwLjggMzBRNTMuMzYgMjkuMzYgNTQgMjYuOFoiIGZpbGw9IiNDN0QyRkUiLz48L3N2Zz4K">
  
</div>
<div id="weatherFx" aria-hidden="true"><canvas id="fxCanvas"></canvas></div>
<div class="cloudLayer" aria-hidden="true">
  <img class="cloudArt c1" alt="" src="data:image/svg+xml;base64,PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA2NCA2NCIgd2lkdGg9IjY0IiBoZWlnaHQ9IjY0IiByb2xlPSJpbWciPjx0aXRsZT5DbG91ZHk8L3RpdGxlPjxkZWZzPjxsaW5lYXJHcmFkaWVudCBpZD0id3RjLWNsb3VkeS1jbCIgeDE9IjAiIHkxPSIwIiB4Mj0iMCIgeTI9IjEiPjxzdG9wIG9mZnNldD0iMCIgc3RvcC1jb2xvcj0iI0ZGRkZGRiIvPjxzdG9wIG9mZnNldD0iMSIgc3RvcC1jb2xvcj0iI0UyRThGMCIvPjwvbGluZWFyR3JhZGllbnQ+PC9kZWZzPjxzdHlsZT5Aa2V5ZnJhbWVzIHd0Yy1jbG91ZHktZHJpZnR7ZnJvbXt0cmFuc2Zvcm06dHJhbnNsYXRlWCgtMS41cHgpfXRve3RyYW5zZm9ybTp0cmFuc2xhdGVYKDEuNXB4KX19Lnd0Yy1jbG91ZHktYzB7YW5pbWF0aW9uOnd0Yy1jbG91ZHktZHJpZnQgNnMgZWFzZS1pbi1vdXQgaW5maW5pdGUgYWx0ZXJuYXRlfUBtZWRpYSAocHJlZmVycy1yZWR1Y2VkLW1vdGlvbjpyZWR1Y2Upeyp7YW5pbWF0aW9uOm5vbmUhaW1wb3J0YW50fX08L3N0eWxlPjxwYXRoIGNsYXNzPSJ3dGMtY2xvdWR5LWMwIiBkPSJNMTcuOTUgNDdBMTAgMTAgMCAxIDEgMTkuNjggMjcuMTVBMTMuNzUgMTMuNzUgMCAwIDEgNDYuNDggMjguMjVBOS4zOCA5LjM4IDAgMSAxIDQ2LjcgNDdaIiBmaWxsPSJ1cmwoI3d0Yy1jbG91ZHktY2wpIiBzdHJva2U9IiNDQkQ1RTEiIHN0cm9rZS13aWR0aD0iMS41IiBzdHJva2UtbGluZWpvaW49InJvdW5kIi8+PC9zdmc+Cg==">
  <img class="cloudArt c2" alt="" src="data:image/svg+xml;base64,PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA2NCA2NCIgd2lkdGg9IjY0IiBoZWlnaHQ9IjY0IiByb2xlPSJpbWciPjx0aXRsZT5DbG91ZHk8L3RpdGxlPjxkZWZzPjxsaW5lYXJHcmFkaWVudCBpZD0id3RjLWNsb3VkeS1jbCIgeDE9IjAiIHkxPSIwIiB4Mj0iMCIgeTI9IjEiPjxzdG9wIG9mZnNldD0iMCIgc3RvcC1jb2xvcj0iI0ZGRkZGRiIvPjxzdG9wIG9mZnNldD0iMSIgc3RvcC1jb2xvcj0iI0UyRThGMCIvPjwvbGluZWFyR3JhZGllbnQ+PC9kZWZzPjxzdHlsZT5Aa2V5ZnJhbWVzIHd0Yy1jbG91ZHktZHJpZnR7ZnJvbXt0cmFuc2Zvcm06dHJhbnNsYXRlWCgtMS41cHgpfXRve3RyYW5zZm9ybTp0cmFuc2xhdGVYKDEuNXB4KX19Lnd0Yy1jbG91ZHktYzB7YW5pbWF0aW9uOnd0Yy1jbG91ZHktZHJpZnQgNnMgZWFzZS1pbi1vdXQgaW5maW5pdGUgYWx0ZXJuYXRlfUBtZWRpYSAocHJlZmVycy1yZWR1Y2VkLW1vdGlvbjpyZWR1Y2Upeyp7YW5pbWF0aW9uOm5vbmUhaW1wb3J0YW50fX08L3N0eWxlPjxwYXRoIGNsYXNzPSJ3dGMtY2xvdWR5LWMwIiBkPSJNMTcuOTUgNDdBMTAgMTAgMCAxIDEgMTkuNjggMjcuMTVBMTMuNzUgMTMuNzUgMCAwIDEgNDYuNDggMjguMjVBOS4zOCA5LjM4IDAgMSAxIDQ2LjcgNDdaIiBmaWxsPSJ1cmwoI3d0Yy1jbG91ZHktY2wpIiBzdHJva2U9IiNDQkQ1RTEiIHN0cm9rZS13aWR0aD0iMS41IiBzdHJva2UtbGluZWpvaW49InJvdW5kIi8+PC9zdmc+Cg==">
  <img class="cloudArt c3" alt="" src="data:image/svg+xml;base64,PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA2NCA2NCIgd2lkdGg9IjY0IiBoZWlnaHQ9IjY0IiByb2xlPSJpbWciPjx0aXRsZT5PdmVyY2FzdDwvdGl0bGU+PGRlZnM+PGxpbmVhckdyYWRpZW50IGlkPSJ3dGMtb3ZlcmNhc3QtY2QiIHgxPSIwIiB5MT0iMCIgeDI9IjAiIHkyPSIxIj48c3RvcCBvZmZzZXQ9IjAiIHN0b3AtY29sb3I9IiNDQkQ1RTEiLz48c3RvcCBvZmZzZXQ9IjEiIHN0b3AtY29sb3I9IiM5NEEzQjgiLz48L2xpbmVhckdyYWRpZW50PjxsaW5lYXJHcmFkaWVudCBpZD0id3RjLW92ZXJjYXN0LWNsIiB4MT0iMCIgeTE9IjAiIHgyPSIwIiB5Mj0iMSI+PHN0b3Agb2Zmc2V0PSIwIiBzdG9wLWNvbG9yPSIjRkZGRkZGIi8+PHN0b3Agb2Zmc2V0PSIxIiBzdG9wLWNvbG9yPSIjRTJFOEYwIi8+PC9saW5lYXJHcmFkaWVudD48L2RlZnM+PHN0eWxlPkBrZXlmcmFtZXMgd3RjLW92ZXJjYXN0LWRyaWZ0e2Zyb217dHJhbnNmb3JtOnRyYW5zbGF0ZVgoLTEuNXB4KX10b3t0cmFuc2Zvcm06dHJhbnNsYXRlWCgxLjVweCl9fS53dGMtb3ZlcmNhc3QtYzF7YW5pbWF0aW9uOnd0Yy1vdmVyY2FzdC1kcmlmdCA2cyBlYXNlLWluLW91dCAtM3MgaW5maW5pdGUgYWx0ZXJuYXRlLXJldmVyc2V9Lnd0Yy1vdmVyY2FzdC1jMHthbmltYXRpb246d3RjLW92ZXJjYXN0LWRyaWZ0IDZzIGVhc2UtaW4tb3V0IGluZmluaXRlIGFsdGVybmF0ZX1AbWVkaWEgKHByZWZlcnMtcmVkdWNlZC1tb3Rpb246cmVkdWNlKXsqe2FuaW1hdGlvbjpub25lIWltcG9ydGFudH19PC9zdHlsZT48cGF0aCBjbGFzcz0id3RjLW92ZXJjYXN0LWMxIiBkPSJNMjkuNiAzNC44QTcuNiA3LjYgMCAxIDEgMzAuOTEgMTkuNzFBMTAuNDUgMTAuNDUgMCAwIDEgNTEuMjggMjAuNTVBNy4xMyA3LjEzIDAgMSAxIDUxLjQ1IDM0LjhaIiBmaWxsPSJ1cmwoI3d0Yy1vdmVyY2FzdC1jZCkiIHN0cm9rZT0iIzY0NzQ4QiIgc3Ryb2tlLXdpZHRoPSIxLjUiIHN0cm9rZS1saW5lam9pbj0icm91bmQiLz48cGF0aCBjbGFzcz0id3RjLW92ZXJjYXN0LWMwIiBkPSJNMTUuMiA1MS42QTkuMiA5LjIgMCAxIDEgMTYuNzkgMzMuMzRBMTIuNjUgMTIuNjUgMCAwIDEgNDEuNDQgMzQuMzVBOC42MyA4LjYzIDAgMSAxIDQxLjY1IDUxLjZaIiBmaWxsPSJ1cmwoI3d0Yy1vdmVyY2FzdC1jbCkiIHN0cm9rZT0iI0NCRDVFMSIgc3Ryb2tlLXdpZHRoPSIxLjUiIHN0cm9rZS1saW5lam9pbj0icm91bmQiLz48L3N2Zz4K">
  <img class="rainArt" alt="" src="data:image/svg+xml;base64,PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA2NCA2NCIgd2lkdGg9IjY0IiBoZWlnaHQ9IjY0IiByb2xlPSJpbWciPjx0aXRsZT5SYWluPC90aXRsZT48ZGVmcz48bGluZWFyR3JhZGllbnQgaWQ9Ind0Yy1yYWluLWNsIiB4MT0iMCIgeTE9IjAiIHgyPSIwIiB5Mj0iMSI+PHN0b3Agb2Zmc2V0PSIwIiBzdG9wLWNvbG9yPSIjRkZGRkZGIi8+PHN0b3Agb2Zmc2V0PSIxIiBzdG9wLWNvbG9yPSIjRTJFOEYwIi8+PC9saW5lYXJHcmFkaWVudD48L2RlZnM+PHN0eWxlPkBrZXlmcmFtZXMgd3RjLXJhaW4tZHJpZnR7ZnJvbXt0cmFuc2Zvcm06dHJhbnNsYXRlWCgtMS41cHgpfXRve3RyYW5zZm9ybTp0cmFuc2xhdGVYKDEuNXB4KX19Lnd0Yy1yYWluLWMwe2FuaW1hdGlvbjp3dGMtcmFpbi1kcmlmdCA2cyBlYXNlLWluLW91dCBpbmZpbml0ZSBhbHRlcm5hdGV9QGtleWZyYW1lcyB3dGMtcmFpbi1mYWxsezAle3RyYW5zZm9ybTp0cmFuc2xhdGUoMXB4LC0zcHgpO29wYWNpdHk6MH0yNSUsNzUle29wYWNpdHk6MX0xMDAle3RyYW5zZm9ybTp0cmFuc2xhdGUoLTFweCw0cHgpO29wYWNpdHk6MH19Lnd0Yy1yYWluLWQwe2FuaW1hdGlvbjp3dGMtcmFpbi1mYWxsIDEuMnMgbGluZWFyIDBzIGluZmluaXRlfS53dGMtcmFpbi1kMXthbmltYXRpb246d3RjLXJhaW4tZmFsbCAxLjJzIGxpbmVhciAtMC40NXMgaW5maW5pdGV9Lnd0Yy1yYWluLWQye2FuaW1hdGlvbjp3dGMtcmFpbi1mYWxsIDEuMnMgbGluZWFyIC0wLjlzIGluZmluaXRlfUBtZWRpYSAocHJlZmVycy1yZWR1Y2VkLW1vdGlvbjpyZWR1Y2Upeyp7YW5pbWF0aW9uOm5vbmUhaW1wb3J0YW50fX08L3N0eWxlPjxwYXRoIGNsYXNzPSJ3dGMtcmFpbi1jMCIgZD0iTTE5LjA1IDM1LjZBOS4yIDkuMiAwIDEgMSAyMC42NCAxNy4zNEExMi42NSAxMi42NSAwIDAgMSA0NS4yOSAxOC4zNUE4LjYzIDguNjMgMCAxIDEgNDUuNSAzNS42WiIgZmlsbD0idXJsKCN3dGMtcmFpbi1jbCkiIHN0cm9rZT0iI0NCRDVFMSIgc3Ryb2tlLXdpZHRoPSIxLjUiIHN0cm9rZS1saW5lam9pbj0icm91bmQiLz48cGF0aCBjbGFzcz0id3RjLXJhaW4tZDAiIGQ9Ik0yMyA0MWwtMi4zMiA3LjY4IiBzdHJva2U9IiMzQjgyRjYiIHN0cm9rZS13aWR0aD0iMyIgc3Ryb2tlLWxpbmVjYXA9InJvdW5kIi8+PHBhdGggY2xhc3M9Ind0Yy1yYWluLWQxIiBkPSJNMzMgNDRsLTIuMzIgNy42OCIgc3Ryb2tlPSIjM0I4MkY2IiBzdHJva2Utd2lkdGg9IjMiIHN0cm9rZS1saW5lY2FwPSJyb3VuZCIvPjxwYXRoIGNsYXNzPSJ3dGMtcmFpbi1kMiIgZD0iTTQzIDQxbC0yLjMyIDcuNjgiIHN0cm9rZT0iIzNCODJGNiIgc3Ryb2tlLXdpZHRoPSIzIiBzdHJva2UtbGluZWNhcD0icm91bmQiLz48L3N2Zz4K">
  <img class="snowArt" alt="" src="data:image/svg+xml;base64,PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA2NCA2NCIgd2lkdGg9IjY0IiBoZWlnaHQ9IjY0IiByb2xlPSJpbWciPjx0aXRsZT5Tbm93PC90aXRsZT48ZGVmcz48bGluZWFyR3JhZGllbnQgaWQ9Ind0Yy1zbm93LWNsIiB4MT0iMCIgeTE9IjAiIHgyPSIwIiB5Mj0iMSI+PHN0b3Agb2Zmc2V0PSIwIiBzdG9wLWNvbG9yPSIjRkZGRkZGIi8+PHN0b3Agb2Zmc2V0PSIxIiBzdG9wLWNvbG9yPSIjRTJFOEYwIi8+PC9saW5lYXJHcmFkaWVudD48L2RlZnM+PHN0eWxlPkBrZXlmcmFtZXMgd3RjLXNub3ctZHJpZnR7ZnJvbXt0cmFuc2Zvcm06dHJhbnNsYXRlWCgtMS41cHgpfXRve3RyYW5zZm9ybTp0cmFuc2xhdGVYKDEuNXB4KX19Lnd0Yy1zbm93LWMwe2FuaW1hdGlvbjp3dGMtc25vdy1kcmlmdCA2cyBlYXNlLWluLW91dCBpbmZpbml0ZSBhbHRlcm5hdGV9QGtleWZyYW1lcyB3dGMtc25vdy1zbm93ezAle3RyYW5zZm9ybTp0cmFuc2xhdGVZKC0zcHgpIHJvdGF0ZSgwKTtvcGFjaXR5OjB9MjAlLDgwJXtvcGFjaXR5OjF9MTAwJXt0cmFuc2Zvcm06dHJhbnNsYXRlWSg0cHgpIHJvdGF0ZSgxMjBkZWcpO29wYWNpdHk6MH19Lnd0Yy1zbm93LWYwe3RyYW5zZm9ybS1ib3g6ZmlsbC1ib3g7dHJhbnNmb3JtLW9yaWdpbjpjZW50ZXI7YW5pbWF0aW9uOnd0Yy1zbm93LXNub3cgM3MgbGluZWFyIDBzIGluZmluaXRlfS53dGMtc25vdy1mMXt0cmFuc2Zvcm0tYm94OmZpbGwtYm94O3RyYW5zZm9ybS1vcmlnaW46Y2VudGVyO2FuaW1hdGlvbjp3dGMtc25vdy1zbm93IDNzIGxpbmVhciAtMS4xNXMgaW5maW5pdGV9Lnd0Yy1zbm93LWYye3RyYW5zZm9ybS1ib3g6ZmlsbC1ib3g7dHJhbnNmb3JtLW9yaWdpbjpjZW50ZXI7YW5pbWF0aW9uOnd0Yy1zbm93LXNub3cgM3MgbGluZWFyIC0yLjNzIGluZmluaXRlfUBtZWRpYSAocHJlZmVycy1yZWR1Y2VkLW1vdGlvbjpyZWR1Y2Upeyp7YW5pbWF0aW9uOm5vbmUhaW1wb3J0YW50fX08L3N0eWxlPjxwYXRoIGNsYXNzPSJ3dGMtc25vdy1jMCIgZD0iTTE5LjA1IDM1LjZBOS4yIDkuMiAwIDEgMSAyMC42NCAxNy4zNEExMi42NSAxMi42NSAwIDAgMSA0NS4yOSAxOC4zNUE4LjYzIDguNjMgMCAxIDEgNDUuNSAzNS42WiIgZmlsbD0idXJsKCN3dGMtc25vdy1jbCkiIHN0cm9rZT0iI0NCRDVFMSIgc3Ryb2tlLXdpZHRoPSIxLjUiIHN0cm9rZS1saW5lam9pbj0icm91bmQiLz48cGF0aCBjbGFzcz0id3RjLXNub3ctZjAiIGQ9Ik0yMSAzOS41VjQ4LjVNMTcuMSA0MS43NUwyNC45IDQ2LjI1TTE3LjEgNDYuMjVMMjQuOSA0MS43NSIgc3Ryb2tlPSIjNjBBNUZBIiBzdHJva2Utd2lkdGg9IjEuNzUiIHN0cm9rZS1saW5lY2FwPSJyb3VuZCIvPjxwYXRoIGNsYXNzPSJ3dGMtc25vdy1mMSIgZD0iTTMyIDQ1LjVWNTQuNU0yOC4xIDQ3Ljc1TDM1LjkgNTIuMjVNMjguMSA1Mi4yNUwzNS45IDQ3Ljc1IiBzdHJva2U9IiM2MEE1RkEiIHN0cm9rZS13aWR0aD0iMS43NSIgc3Ryb2tlLWxpbmVjYXA9InJvdW5kIi8+PHBhdGggY2xhc3M9Ind0Yy1zbm93LWYyIiBkPSJNNDMgMzkuNVY0OC41TTM5LjEgNDEuNzVMNDYuOSA0Ni4yNU0zOS4xIDQ2LjI1TDQ2LjkgNDEuNzUiIHN0cm9rZT0iIzYwQTVGQSIgc3Ryb2tlLXdpZHRoPSIxLjc1IiBzdHJva2UtbGluZWNhcD0icm91bmQiLz48L3N2Zz4K"><img class="windArt" alt="" src="data:image/svg+xml;base64,PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA2NCA2NCIgd2lkdGg9IjY0IiBoZWlnaHQ9IjY0IiByb2xlPSJpbWciPjx0aXRsZT5XaW5kPC90aXRsZT48c3R5bGU+QGtleWZyYW1lcyB3dGMtd2luZC1mbG93ezAlLDIwJXtzdHJva2UtZGFzaG9mZnNldDowfTEwMCV7c3Ryb2tlLWRhc2hvZmZzZXQ6LTIwMH19Lnd0Yy13aW5kLXcwe3N0cm9rZS1kYXNoYXJyYXk6MTAwIDEwMDthbmltYXRpb246d3RjLXdpbmQtZmxvdyAzLjJzIGxpbmVhciAwcyBpbmZpbml0ZX0ud3RjLXdpbmQtdzF7c3Ryb2tlLWRhc2hhcnJheToxMDAgMTAwO2FuaW1hdGlvbjp3dGMtd2luZC1mbG93IDMuMnMgbGluZWFyIC0wLjdzIGluZmluaXRlfS53dGMtd2luZC13MntzdHJva2UtZGFzaGFycmF5OjEwMCAxMDA7YW5pbWF0aW9uOnd0Yy13aW5kLWZsb3cgMy4ycyBsaW5lYXIgLTEuNHMgaW5maW5pdGV9QG1lZGlhIChwcmVmZXJzLXJlZHVjZWQtbW90aW9uOnJlZHVjZSl7KnthbmltYXRpb246bm9uZSFpbXBvcnRhbnR9fTwvc3R5bGU+PHBhdGggY2xhc3M9Ind0Yy13aW5kLXcwIiBwYXRoTGVuZ3RoPSIxMDAiIGQ9Ik0xMyAyNEgzOWE2IDYgMCAxIDAtNi02IiBmaWxsPSJub25lIiBzdHJva2U9IiM5NEEzQjgiIHN0cm9rZS13aWR0aD0iMi41IiBzdHJva2UtbGluZWNhcD0icm91bmQiLz48cGF0aCBjbGFzcz0id3RjLXdpbmQtdzEiIHBhdGhMZW5ndGg9IjEwMCIgZD0iTTkgMzNINDlhNiA2IDAgMSAxLTYgNiIgZmlsbD0ibm9uZSIgc3Ryb2tlPSIjOTRBM0I4IiBzdHJva2Utd2lkdGg9IjIuNSIgc3Ryb2tlLWxpbmVjYXA9InJvdW5kIi8+PHBhdGggY2xhc3M9Ind0Yy13aW5kLXcyIiBwYXRoTGVuZ3RoPSIxMDAiIGQ9Ik0xNSA0NEgzM2E1IDUgMCAxIDEtNSA1IiBmaWxsPSJub25lIiBzdHJva2U9IiM5NEEzQjgiIHN0cm9rZS13aWR0aD0iMi41IiBzdHJva2UtbGluZWNhcD0icm91bmQiLz48L3N2Zz4K">
</div>
<div id="fxSources" hidden>
  <img id="rainSprite" alt="" src="data:image/svg+xml;base64,PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA2NCA2NCIgd2lkdGg9IjY0IiBoZWlnaHQ9IjY0IiByb2xlPSJpbWciPjx0aXRsZT5SYWluZHJvcDwvdGl0bGU+PGRlZnM+PGxpbmVhckdyYWRpZW50IGlkPSJ3dGMtcmFpbmRyb3AtZHJvcCIgeDE9IjAiIHkxPSIwIiB4Mj0iMCIgeTI9IjEiPjxzdG9wIG9mZnNldD0iMCIgc3RvcC1jb2xvcj0iIzYwQTVGQSIvPjxzdG9wIG9mZnNldD0iMSIgc3RvcC1jb2xvcj0iIzI1NjNFQiIvPjwvbGluZWFyR3JhZGllbnQ+PC9kZWZzPjxnPjxwYXRoIGQ9Ik0zMiAxMUMyOCAxOCAxNyAzMCAxNyA0MUExNSAxNSAwIDAgMCA0NyA0MUM0NyAzMCAzNiAxOCAzMiAxMVoiIGZpbGw9InVybCgjd3RjLXJhaW5kcm9wLWRyb3ApIi8+PHBhdGggZD0iTTIzIDQwYTkgOSAwIDAgMCA1IDgiIGZpbGw9Im5vbmUiIHN0cm9rZT0iI2ZmZiIgc3Ryb2tlLW9wYWNpdHk9Ii43IiBzdHJva2Utd2lkdGg9IjIuNSIgc3Ryb2tlLWxpbmVjYXA9InJvdW5kIi8+PC9nPjwvc3ZnPgo=">
  <img id="snowSprite0" alt="" src="data:image/svg+xml;base64,PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCAzNiAzNiI+PHBhdGggZmlsbD0iIzg4QzlGOSIgZD0iTTE5IDI3LjU4NlY4LjQxNWw0LjgyOC00LjgyOXMuNzA3LS43MDcgMC0xLjQxNWMtLjcwNy0uNzA3LTEuNDE0IDAtMS40MTQgMEwxOSA1LjU4NlYxczAtMS0xLTEtMSAxLTEgMXY0LjU4NmwtMy40MTQtMy40MTVzLS43MDctLjcwNy0xLjQxNCAwYy0uNzA3LjcwOCAwIDEuNDE1IDAgMS40MTVMMTcgOC40MTV2MTkuMTcxbC00LjgyOCA0LjgyOHMtLjcwNy43MDcgMCAxLjQxNCAxLjQxNCAwIDEuNDE0IDBMMTcgMzAuNDE0VjM1czAgMSAxIDEgMS0xIDEtMXYtNC41ODZsMy40MTQgMy40MTRzLjcwNy43MDcgMS40MTQgMCAwLTEuNDE0IDAtMS40MTRMMTkgMjcuNTg2eiIvPjxwYXRoIGZpbGw9IiM4OEM5RjkiIGQ9Ik0zNC42MjIgMjAuODY2Yy0uMjU5LS45NjYtMS4yMjUtLjcwNy0xLjIyNS0uNzA3bC02LjU5NSAxLjc2Ny0xNi42MDMtOS41ODYtMS43NjctNi41OTVzLS4yNTktLjk2Ni0xLjIyNS0uNzA3QzYuMjQgNS4yOTcgNi41IDYuMjYzIDYuNSA2LjI2M2wxLjI1IDQuNjY0LTMuOTcyLTIuMjk0cy0uODY2LS41LTEuMzY2LjM2NmMtLjUuODY2LjM2NiAxLjM2Ni4zNjYgMS4zNjZsMy45NzEgMi4yOTMtNC42NjQgMS4yNDlzLS45NjcuMjU5LS43MDcgMS4yMjVjLjI1OS45NjcgMS4yMjUuNzA4IDEuMjI1LjcwOGw2LjU5Ni0xLjc2NyAxNi42MDMgOS41ODYgMS43NjcgNi41OTZzLjI1OS45NjYgMS4yMjUuNzA3Yy45NjYtLjI2LjcwNy0xLjIyNS43MDctMS4yMjVsLTEuMjUtNC42NjQgMy45NzIgMi4yOTNzLjg2Ny41IDEuMzY3LS4zNjVjLjUtLjg2Ny0uMzY3LTEuMzY3LS4zNjctMS4zNjdsLTMuOTcxLTIuMjkzIDQuNjYzLTEuMjQ5YzAtLjAwMS45NjYtLjI2LjcwNy0xLjIyNnoiLz48cGF0aCBmaWxsPSIjODhDOUY5IiBkPSJNMzMuOTE1IDEzLjkwN2wtNC42NjQtMS4yNSAzLjk3Mi0yLjI5M3MuODY3LS41MDEuMzY3LTEuMzY3Yy0uNTAxLS44NjctMS4zNjctLjM2Ni0xLjM2Ny0uMzY2bC0zLjk3MSAyLjI5MiAxLjI0OS00LjY2M3MuMjU5LS45NjYtLjcwNy0xLjIyNWMtLjk2Ni0uMjU5LTEuMjI1LjcwNy0xLjIyNS43MDdsLTEuNzY3IDYuNTk1LTE2LjYwNCA5LjU4OS02LjU5NC0xLjc2OHMtLjk2Ni0uMjU5LTEuMjI1LjcwN2MtLjI2Ljk2Ny43MDcgMS4yMjUuNzA3IDEuMjI1bDQuNjYzIDEuMjQ5LTMuOTcxIDIuMjkzcy0uODY1LjUwMS0uMzY1IDEuMzY3Yy41Ljg2NSAxLjM2NS4zNjUgMS4zNjUuMzY1bDMuOTcyLTIuMjkzLTEuMjUgNC42NjNzLS4yNTkuOTY3LjcwNyAxLjIyNWMuOTY3LjI2IDEuMjI2LS43MDYgMS4yMjYtLjcwNmwxLjc2OC02LjU5NyAxNi42MDQtOS41ODUgNi41OTUgMS43NjhzLjk2Ni4yNTkgMS4yMjUtLjcwN2MuMjU1LS45NjctLjcxLTEuMjI1LS43MS0xLjIyNXoiLz48L3N2Zz4=">
  <img id="snowSprite1" alt="" src="data:image/svg+xml;base64,PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCAzNiAzNiI+PHBhdGggZmlsbD0iIzg4QzlGOSIgZD0iTTE5IDI3LjU4NlY4LjQxNWw0LjgyOC00LjgyOXMuNzA3LS43MDcgMC0xLjQxNWMtLjcwNy0uNzA3LTEuNDE0IDAtMS40MTQgMEwxOSA1LjU4NlYxczAtMS0xLTEtMSAxLTEgMXY0LjU4NmwtMy40MTQtMy40MTVzLS43MDctLjcwNy0xLjQxNCAwYy0uNzA3LjcwOCAwIDEuNDE1IDAgMS40MTVMMTcgOC40MTV2MTkuMTcxbC00LjgyOCA0LjgyOHMtLjcwNy43MDcgMCAxLjQxNCAxLjQxNCAwIDEuNDE0IDBMMTcgMzAuNDE0VjM1czAgMSAxIDEgMS0xIDEtMXYtNC41ODZsMy40MTQgMy40MTRzLjcwNy43MDcgMS40MTQgMCAwLTEuNDE0IDAtMS40MTRMMTkgMjcuNTg2eiIvPjxwYXRoIGZpbGw9IiM4OEM5RjkiIGQ9Ik0zNC42MjIgMjAuODY2Yy0uMjU5LS45NjYtMS4yMjUtLjcwNy0xLjIyNS0uNzA3bC02LjU5NSAxLjc2Ny0xNi42MDMtOS41ODYtMS43NjctNi41OTVzLS4yNTktLjk2Ni0xLjIyNS0uNzA3QzYuMjQgNS4yOTcgNi41IDYuMjYzIDYuNSA2LjI2M2wxLjI1IDQuNjY0LTMuOTcyLTIuMjk0cy0uODY2LS41LTEuMzY2LjM2NmMtLjUuODY2LjM2NiAxLjM2Ni4zNjYgMS4zNjZsMy45NzEgMi4yOTMtNC42NjQgMS4yNDlzLS45NjcuMjU5LS43MDcgMS4yMjVjLjI1OS45NjcgMS4yMjUuNzA4IDEuMjI1LjcwOGw2LjU5Ni0xLjc2NyAxNi42MDMgOS41ODYgMS43NjcgNi41OTZzLjI1OS45NjYgMS4yMjUuNzA3Yy45NjYtLjI2LjcwNy0xLjIyNS43MDctMS4yMjVsLTEuMjUtNC42NjQgMy45NzIgMi4yOTNzLjg2Ny41IDEuMzY3LS4zNjVjLjUtLjg2Ny0uMzY3LTEuMzY3LS4zNjctMS4zNjdsLTMuOTcxLTIuMjkzIDQuNjYzLTEuMjQ5YzAtLjAwMS45NjYtLjI2LjcwNy0xLjIyNnoiLz48cGF0aCBmaWxsPSIjODhDOUY5IiBkPSJNMzMuOTE1IDEzLjkwN2wtNC42NjQtMS4yNSAzLjk3Mi0yLjI5M3MuODY3LS41MDEuMzY3LTEuMzY3Yy0uNTAxLS44NjctMS4zNjctLjM2Ni0xLjM2Ny0uMzY2bC0zLjk3MSAyLjI5MiAxLjI0OS00LjY2M3MuMjU5LS45NjYtLjcwNy0xLjIyNWMtLjk2Ni0uMjU5LTEuMjI1LjcwNy0xLjIyNS43MDdsLTEuNzY3IDYuNTk1LTE2LjYwNCA5LjU4OS02LjU5NC0xLjc2OHMtLjk2Ni0uMjU5LTEuMjI1LjcwN2MtLjI2Ljk2Ny43MDcgMS4yMjUuNzA3IDEuMjI1bDQuNjYzIDEuMjQ5LTMuOTcxIDIuMjkzcy0uODY1LjUwMS0uMzY1IDEuMzY3Yy41Ljg2NSAxLjM2NS4zNjUgMS4zNjUuMzY1bDMuOTcyLTIuMjkzLTEuMjUgNC42NjNzLS4yNTkuOTY3LjcwNyAxLjIyNWMuOTY3LjI2IDEuMjI2LS43MDYgMS4yMjYtLjcwNmwxLjc2OC02LjU5NyAxNi42MDQtOS41ODUgNi41OTUgMS43NjhzLjk2Ni4yNTkgMS4yMjUtLjcwN2MuMjU1LS45NjctLjcxLTEuMjI1LS43MS0xLjIyNXoiLz48L3N2Zz4=">
  <img id="snowSprite2" alt="" src="data:image/svg+xml;base64,PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCAzNiAzNiI+PHBhdGggZmlsbD0iIzg4QzlGOSIgZD0iTTE5IDI3LjU4NlY4LjQxNWw0LjgyOC00LjgyOXMuNzA3LS43MDcgMC0xLjQxNWMtLjcwNy0uNzA3LTEuNDE0IDAtMS40MTQgMEwxOSA1LjU4NlYxczAtMS0xLTEtMSAxLTEgMXY0LjU4NmwtMy40MTQtMy40MTVzLS43MDctLjcwNy0xLjQxNCAwYy0uNzA3LjcwOCAwIDEuNDE1IDAgMS40MTVMMTcgOC40MTV2MTkuMTcxbC00LjgyOCA0LjgyOHMtLjcwNy43MDcgMCAxLjQxNCAxLjQxNCAwIDEuNDE0IDBMMTcgMzAuNDE0VjM1czAgMSAxIDEgMS0xIDEtMXYtNC41ODZsMy40MTQgMy40MTRzLjcwNy43MDcgMS40MTQgMCAwLTEuNDE0IDAtMS40MTRMMTkgMjcuNTg2eiIvPjxwYXRoIGZpbGw9IiM4OEM5RjkiIGQ9Ik0zNC42MjIgMjAuODY2Yy0uMjU5LS45NjYtMS4yMjUtLjcwNy0xLjIyNS0uNzA3bC02LjU5NSAxLjc2Ny0xNi42MDMtOS41ODYtMS43NjctNi41OTVzLS4yNTktLjk2Ni0xLjIyNS0uNzA3QzYuMjQgNS4yOTcgNi41IDYuMjYzIDYuNSA2LjI2M2wxLjI1IDQuNjY0LTMuOTcyLTIuMjk0cy0uODY2LS41LTEuMzY2LjM2NmMtLjUuODY2LjM2NiAxLjM2Ni4zNjYgMS4zNjZsMy45NzEgMi4yOTMtNC42NjQgMS4yNDlzLS45NjcuMjU5LS43MDcgMS4yMjVjLjI1OS45NjcgMS4yMjUuNzA4IDEuMjI1LjcwOGw2LjU5Ni0xLjc2NyAxNi42MDMgOS41ODYgMS43NjcgNi41OTZzLjI1OS45NjYgMS4yMjUuNzA3Yy45NjYtLjI2LjcwNy0xLjIyNS43MDctMS4yMjVsLTEuMjUtNC42NjQgMy45NzIgMi4yOTNzLjg2Ny41IDEuMzY3LS4zNjVjLjUtLjg2Ny0uMzY3LTEuMzY3LS4zNjctMS4zNjdsLTMuOTcxLTIuMjkzIDQuNjYzLTEuMjQ5YzAtLjAwMS45NjYtLjI2LjcwNy0xLjIyNnoiLz48cGF0aCBmaWxsPSIjODhDOUY5IiBkPSJNMzMuOTE1IDEzLjkwN2wtNC42NjQtMS4yNSAzLjk3Mi0yLjI5M3MuODY3LS41MDEuMzY3LTEuMzY3Yy0uNTAxLS44NjctMS4zNjctLjM2Ni0xLjM2Ny0uMzY2bC0zLjk3MSAyLjI5MiAxLjI0OS00LjY2M3MuMjU5LS45NjYtLjcwNy0xLjIyNWMtLjk2Ni0uMjU5LTEuMjI1LjcwNy0xLjIyNS43MDdsLTEuNzY3IDYuNTk1LTE2LjYwNCA5LjU4OS02LjU5NC0xLjc2OHMtLjk2Ni0uMjU5LTEuMjI1LjcwN2MtLjI2Ljk2Ny43MDcgMS4yMjUuNzA3IDEuMjI1bDQuNjYzIDEuMjQ5LTMuOTcxIDIuMjkzcy0uODY1LjUwMS0uMzY1IDEuMzY3Yy41Ljg2NSAxLjM2NS4zNjUgMS4zNjUuMzY1bDMuOTcyLTIuMjkzLTEuMjUgNC42NjNzLS4yNTkuOTY3LjcwNyAxLjIyNWMuOTY3LjI2IDEuMjI2LS43MDYgMS4yMjYtLjcwNmwxLjc2OC02LjU5NyAxNi42MDQtOS41ODUgNi41OTUgMS43NjhzLjk2Ni4yNTkgMS4yMjUtLjcwN2MuMjU1LS45NjctLjcxLTEuMjI1LS43MS0xLjIyNXoiLz48L3N2Zz4=">
</div>
<div class="wrap">

  <div class="hdr">
    <div class="brand">
      <div class="mark">鸢</div>
      <div>
        <h1 class="title">鸢息</h1>
        <div class="subtitle">软件研发：会咬鸢的风（hyydf） · 喵哎 ESP32-S3 4.2 英寸硬件平台</div>
      </div>
    </div>
    <div class="tools">
      <select id="weatherMode" class="sceneSelect" onchange="setWeatherMode(this.value)" title="默认自动跟随天气；可手动固定场景">
        <option value="auto">场景 · 自动</option>
        <option value="rain">雨</option>
        <option value="snow">雪</option>
        <option value="wind">大风</option>
        <option value="sunny">晴天</option>
        <option value="cloudy">阴天</option>
        <option value="night">晴夜</option>
      </select>
      <span class="pill" id="weatherThemePill" title="当前生效的天气主题"><i class="dot themeDot"></i><span id="weatherThemeText">天气主题 · 同步中</span></span>
      <span class="pill"><i id="modeDot" class="dot"></i><span id="modeText">连接中…</span></span>
      <span class="pill" id="batteryPill">电量 —</span>
    </div>
  </div>

  <nav class="tabs">
    <button class="tab active" data-tab="dash" onclick="showTab('dash')">概览</button>
    <button class="tab" data-tab="weather" onclick="showTab('weather')">天气与空气</button>
    <button class="tab" data-tab="calendar" onclick="showTab('calendar')">日历</button>
    <button class="tab" data-tab="network" onclick="showTab('network')">网络诊断</button>
    <button class="tab" data-tab="system" onclick="showTab('system')">系统信息</button>
    <button class="tab" data-tab="screen" onclick="showTab('screen')">屏幕</button>
    <button class="tab" data-tab="ai" onclick="showTab('ai')">AI 额度</button>
    <button class="tab" data-tab="music" onclick="showTab('music')">音乐与电台</button>
    <button class="tab" data-tab="settings" onclick="showTab('settings')">设置</button>
  </nav>

  <!-- ================= 概览 ================= -->
  <div class="grid" id="tab-dash">
    <section class="card s3"><div class="hd"><h2>当前 Wi-Fi</h2></div><div class="bd">
      <div id="dSsid" class="value">—</div><div id="dIp" class="small">IP —</div></div></section>
    <section class="card s3"><div class="hd"><h2>信号强度</h2></div><div class="bd">
      <div id="dRssi" class="value">— dBm</div>
      <div class="meter"><i id="dRssiBar"></i></div>
      <div id="dChannel" class="small">信道 —</div></div></section>
    <section class="card s3"><div class="hd"><h2>互联网</h2></div><div class="bd">
      <div id="dInternet" class="value">—</div><div id="dLatency" class="small">延迟 —</div></div></section>
    <section class="card s3"><div class="hd"><h2>设备时间</h2></div><div class="bd">
      <div id="dClock" class="value">同步中</div><div id="dUptime" class="small">运行 —</div></div></section>

    <section class="card">
      <div class="hd"><h2>屏幕状态</h2><span id="dPanelBadge" class="pill">—</span></div>
      <div class="bd">
        <div class="kv">
          <div class="k">驱动</div><div class="v" id="dPanelDriver">—</div>
          <div class="k">当前页面</div><div class="v" id="dPanelPage">—</div>
          <div class="k">刷新次数</div><div class="v" id="dPanelRefresh">—</div>
          <div class="k">可用内存</div><div class="v" id="dHeap">—</div>
          <div class="k">PSRAM</div><div class="v" id="dPsram">—</div>
        </div>
      </div>
    </section>

    <section class="card s7">
      <div class="hd"><h2>近期事件</h2><button class="btn ghost sm" onclick="loadEvents()">刷新</button></div>
      <div class="bd"><div id="dEvents" class="events"><div class="empty">暂无事件</div></div></div>
    </section>

    <section class="card s5">
      <div class="hd"><h2>快捷入口</h2></div>
      <div class="bd">
        <div class="quick-grid">
          <button class="quick" onclick="refreshDashboard()"><b>刷新全站状态</b><span>网络、天气与设备信息</span></button>
          <button class="quick" onclick="showTab('screen')"><b>打开屏幕预览</b><span>读取当前四色显存</span></button>
          <button class="quick" onclick="openNetworkTools()"><b>网络诊断</b><span>扫描 Wi-Fi 与 TCP / DNS</span></button>
          <button class="quick" onclick="showTab('ai')"><b>AI 余额</b><span>查看 DeepSeek 额度</span></button>
        </div>
        <div id="dQuickNote" class="quick-note">正在汇总设备状态…</div>
      </div>
    </section>
  </div>

  <!-- ================= 天气 ================= -->
  <div class="grid" id="tab-weather" hidden>
    <section class="card">
      <div class="hd"><h2>实时天气</h2><span id="wSource" class="pill">Open-Meteo</span></div>
      <div class="bd">
        <div class="hero">
          <div class="hero-main">
            <div id="wIcon" class="hero-icon">☁️</div>
            <div>
              <div><span id="wTemp" class="hero-temp">--</span><span class="hero-unit"> °C</span></div>
              <div id="wDesc" class="hero-desc">正在获取…</div>
              <div class="hero-meta"><span id="wCity">—</span><span id="wTime">—</span></div>
            </div>
          </div>
          <div class="details">
            <div class="detail"><span>体感温度</span><b id="wFeels">—</b></div>
            <div class="detail"><span>相对湿度</span><b id="wHumidity">—</b></div>
            <div class="detail"><span>风速 / 阵风</span><b id="wWind">—</b></div>
            <div class="detail"><span>今日最低 / 最高</span><b id="wRange">—</b></div>
          </div>
          <form class="city-form" onsubmit="searchCity(event)">
            <label>城市 / 区县</label>
            <div class="row">
              <input id="cityInput" maxlength="40" autocomplete="off" placeholder="例如 朝阳区">
              <button class="btn" type="submit">查询</button>
            </div>
            <div class="row">
              <button class="btn ghost sm" type="button" onclick="locateByIp(true)">IP 定位</button>
              <button class="btn ghost sm" type="button" onclick="pushLocationToPanel()">同步到墨水屏</button>
            </div>
          </form>
        </div>
      </div>
    </section>

    <section class="card">
      <div class="hd"><h2>未来 7 天</h2><div id="wAdvice" class="chips"></div></div>
      <div class="bd"><div id="forecast" class="fc"></div></div>
    </section>

    <section class="card s6">
      <div class="hd"><h2>日出日落 · 户外</h2></div>
      <div class="bd">
        <div class="env">
          <div class="env-item"><span>日出</span><b id="eSunrise">—</b></div>
          <div class="env-item"><span>日落</span><b id="eSunset">—</b></div>
          <div class="env-item"><span>白昼时长</span><b id="eDaylight">—</b></div>
          <div class="env-item"><span>今日 UV 最大</span><b id="eUv">—</b></div>
          <div class="env-item"><span>降水概率</span><b id="eRain">—</b></div>
          <div class="env-item"><span>空气质量</span><b id="eAqi">—</b></div>
        </div>
      </div>
    </section>

    <section class="card s6">
      <div class="hd"><h2>空气质量</h2></div>
      <div class="bd">
        <div class="env">
          <div class="env-item"><span>US AQI</span><b id="aAqi">—</b></div>
          <div class="env-item"><span>PM2.5</span><b id="aPm25">—</b></div>
          <div class="env-item"><span>PM10</span><b id="aPm10">—</b></div>
          <div class="env-item"><span>臭氧 O₃</span><b id="aO3">—</b></div>
        </div>
        <div id="aqiLevel" class="small" style="margin-top:10px">正在获取空气质量…</div>
      </div>
    </section>

    <section class="card">
      <div class="hd"><h2>公网 IP · 运营商 · IP 定位</h2>
        <button class="btn ghost sm" onclick="locateByIp(true)">重新定位</button></div>
      <div class="bd">
        <div class="net-grid">
          <div class="net-item"><span>公网 IP</span><b id="pIp">—</b></div>
          <div class="net-item"><span>运营商 / 组织</span><b id="pIsp">—</b></div>
          <div class="net-item"><span>IP 定位</span><b id="pCity">—</b></div>
          <div class="net-item"><span>经纬度</span><b id="pCoords">—</b></div>
        </div>
        <div id="pNote" class="small" style="margin-top:10px">正在获取 IP 定位…</div>
      </div>
    </section>
  </div>

  <!-- ================= 日历 ================= -->
  <div class="grid" id="tab-calendar" hidden>
    <section class="card s7">
      <div class="hd">
        <h2>日历牌</h2>
        <div class="cal-head">
          <button class="btn ghost sm" onclick="shiftMonth(-1)">‹</button>
          <b id="calTitle">—</b>
          <button class="btn ghost sm" onclick="shiftMonth(1)">›</button>
          <button class="btn ghost sm" onclick="calGoToday()">今天</button>
        </div>
      </div>
      <div class="bd">
        <div id="calToday" class="cal-today"><b>—</b><span class="small">—</span></div>
        <div id="calSummary" class="small" style="margin-bottom:10px">正在加载农历、节气与节假日…</div>
        <div class="cal-wd"><div>日</div><div>一</div><div>二</div><div>三</div><div>四</div><div>五</div><div>六</div></div>
        <div id="calDays" class="cal-days"></div>
        <div class="legend">
          <span><i class="cal-dot holiday"></i>法定假日</span>
          <span><i class="cal-dot makeup"></i>调休补班</span>
          <span><i class="cal-dot term"></i>节气</span>
          <span><i class="cal-dot festival"></i>传统节日</span>
        </div>
      </div>
    </section>

    <section class="card s5">
      <div class="hd"><h2>今日详情</h2></div>
      <div class="bd">
        <div class="kv" id="calDetail"><div class="k">—</div><div class="v">加载中</div></div>
        <div class="small" style="margin-top:18px">本月节日与节气</div>
        <div id="calMonthEvents" class="chips" style="margin-top:8px">
          <span class="chip">加载中</span>
        </div>
        <div id="calStats" class="cal-stats"></div>
        <div id="calNext" class="cal-next">正在查找本月后续节日与节气…</div>
      </div>
    </section>
  </div>

  <!-- ================= 网络 ================= -->
  <div class="grid" id="tab-network" hidden>
    <section class="card">
      <div class="hd"><h2>网络延迟曲线</h2>
        <div class="chips"><span class="chip">互联网 TCP</span><span class="chip">网关 TCP</span>
        <span class="chip">按全局刷新周期采样 · 60 点</span></div></div>
      <div class="bd"><div class="chart" style="height:200px"><canvas id="latencyChart"></canvas></div></div>
    </section>

    <section class="card s7">
      <div class="hd"><h2>附近 2.4 GHz Wi-Fi</h2>
        <div class="row"><button class="btn sm" onclick="scanWifi()">扫描 Wi-Fi</button>
        <span id="scanState" class="small">尚未扫描</span></div></div>
      <div class="bd">
        <div class="tbl-wrap"><table>
          <thead><tr><th>网络 / BSSID</th><th>信号</th><th>信道</th><th>安全</th><th></th></tr></thead>
          <tbody id="networks"><tr><td colspan="5" class="empty">尚未扫描</td></tr></tbody>
        </table></div>
      </div>
    </section>

    <section class="card s5">
      <div class="hd"><h2>TCP / DNS 诊断</h2></div>
      <div class="bd">
        <form onsubmit="runTool(event)" style="display:none">
          <div class="row" style="align-items:flex-end">
            <div style="flex:2;min-width:140px"><label>主机名或 IP</label>
              <input id="toolHost" value="www.baidu.com" maxlength="96" autocomplete="off"></div>
            <div style="width:86px"><label>端口</label>
              <input id="toolPort" type="number" min="1" max="65535" value="80"></div>
            <button class="btn" type="submit">测试</button>
          </div>
        </form>
        <div id="toolResult" class="small" style="margin-top:12px;padding:12px;border:1px dashed var(--cb);border-radius:12px">
          输入主机和端口，测试 DNS 解析与 TCP 连接延迟。</div>
      </div>
    </section>

    <section class="card s7">
      <div class="hd"><h2>信道拥挤度</h2><button class="btn ghost sm" onclick="scanWifi()">重新扫描</button></div>
      <div class="bd"><div id="channelBars" class="bars"></div></div>
    </section>

    <section class="card s5">
      <div class="hd"><h2>事件日志</h2><button class="btn ghost sm" onclick="loadEvents()">刷新</button></div>
      <div class="bd"><div id="events" class="events"><div class="empty">暂无事件</div></div></div>
    </section>

    </div>

  <!-- ================= 屏幕 ================= -->
  <div class="grid" id="tab-system" hidden>
    <section class="card s6">
      <div class="hd"><h2>芯片与固件</h2><span class="pill">ESP32-S3</span></div>
      <div class="bd">
        <div class="kv">
          <div class="k">芯片型号</div><div class="v" id="sysChip">—</div>
          <div class="k">芯片版本</div><div class="v" id="sysChipRev">—</div>
          <div class="k">核心 / 主频</div><div class="v" id="sysCpu">—</div>
          <div class="k">复位原因</div><div class="v" id="sysReset">—</div>
          <div class="k">固件版本</div><div class="v" id="sysFw">—</div>
          <div class="k">构建时间</div><div class="v" id="sysBuild">—</div>
          <div class="k">ESP-IDF SDK</div><div class="v mono" id="sysSdk">—</div>
        </div>
      </div>
    </section>

    <section class="card s6">
      <div class="hd"><h2>内存占用</h2><span class="pill" id="sysMemBadge">—</span></div>
      <div class="bd">
        <div class="kv">
          <div class="k">Heap</div><div class="v" id="sysHeap">—</div>
          <div class="k">最大可分配块</div><div class="v" id="sysMaxBlock">—</div>
          <div class="k">PSRAM</div><div class="v" id="sysPsram">—</div>
        </div>
        <div class="meter" style="margin-top:14px"><i id="sysHeapBar"></i></div>
        <div class="small" style="margin-top:5px">Heap 使用率</div>
        <div class="meter"><i id="sysPsramBar"></i></div>
        <div class="small" style="margin-top:5px">PSRAM 使用率</div>
      </div>
    </section>

    <section class="card s6">
      <div class="hd"><h2>存储占用</h2><span class="pill">16 MB Flash</span></div>
      <div class="bd">
        <div class="kv">
          <div class="k">应用分区</div><div class="v" id="sysSketch">—</div>
          <div class="k">Flash 模式</div><div class="v" id="sysFlashMode">—</div>
          <div class="k">Flash 速度</div><div class="v" id="sysFlashSpeed">—</div>
        </div>
        <div class="meter" style="margin-top:14px"><i id="sysSketchBar"></i></div>
        <div class="small" style="margin-top:5px">当前应用占用 / 分区容量</div>
      </div>
    </section>

    <section class="card s6">
      <div class="hd"><h2>温度与运行</h2><span class="pill" id="sysTempBadge">—</span></div>
      <div class="bd">
        <div class="kv">
          <div class="k">芯片温度</div><div class="v" id="sysTemp">—</div>
          <div class="k">运行时间</div><div class="v" id="sysUptime">—</div>
          <div class="k">电池</div><div class="v" id="sysBattery">—</div>
          <div class="k">显示任务栈</div><div class="v" id="sysDisplayStack">—</div>
          <div class="k">网络任务栈</div><div class="v" id="sysNetworkStack">—</div>
          <div class="k">按键任务栈</div><div class="v" id="sysButtonStack">—</div>
        </div>
      </div>
    </section>

    <section class="card s7">
      <div class="hd"><h2>Wi-Fi 信号质量</h2><span class="pill" id="sysQuality">—</span></div>
      <div class="bd">
        <div class="net-grid sys">
          <div class="net-item wide"><span>网络</span><b id="sysSsid">—</b></div>
          <div class="net-item"><span>信号</span><b id="sysRssi">—</b></div>
          <div class="net-item"><span>信道 / 主信道</span><b id="sysChannel">—</b></div>
          <div class="net-item"><span>发射功率</span><b id="sysTxPower">—</b></div>
        </div>
        <div class="kv" style="margin-top:15px">
          <div class="k">BSSID</div><div class="v mono" id="sysBssid">—</div>
          <div class="k">设备 MAC</div><div class="v mono" id="sysMac">—</div>
          <div class="k">自动扫描</div><div class="v" id="sysScan">—</div>
        </div>
      </div>
    </section>

    <section class="card s5">
      <div class="hd"><h2>网络地址与延迟</h2><span class="pill" id="sysNetBadge">—</span></div>
      <div class="bd">
        <div class="kv">
          <div class="k">设备 IP</div><div class="v mono" id="sysIp">—</div>
          <div class="k">网关</div><div class="v mono" id="sysGateway">—</div>
          <div class="k">子网掩码</div><div class="v mono" id="sysSubnet">—</div>
          <div class="k">DNS</div><div class="v mono" id="sysDns">—</div>
          <div class="k">互联网 / 网关</div><div class="v" id="sysLatency">—</div>
        </div>
      </div>
    </section>

    <section class="card s6">
      <div class="hd"><h2>墨水屏状态</h2><span class="pill" id="sysPanelBadge">—</span></div>
      <div class="bd">
        <div class="kv">
          <div class="k">驱动</div><div class="v" id="sysDriver">—</div>
          <div class="k">当前页面</div><div class="v" id="sysPanelPage">—</div>
          <div class="k">刷新次数</div><div class="v" id="sysRefreshCount">—</div>
          <div class="k">最近刷新</div><div class="v" id="sysRefreshMs">—</div>
          <div class="k">BUSY</div><div class="v" id="sysBusy">—</div>
          <div class="k">面板规格</div><div class="v">400 × 300 · 黑 / 白 / 红 / 黄</div>
          <div class="k">刷新队列</div><div class="v">单槽合并 · 请求串行</div>
        </div>
      </div>
    </section>

    <section class="card s6">
      <div class="hd"><h2>健康检查</h2><span class="pill" id="sysHealthBadge">—</span></div>
      <div class="bd">
        <div class="kv">
          <div class="k">互联网检测</div><div class="v" id="sysChecks">—</div>
          <div class="k">定时网络采样</div><div class="v" id="sysHeartbeat">—</div>
          <div class="k">网关检测</div><div class="v" id="sysGatewayState">—</div>
          <div class="k">Wi-Fi 重连</div><div class="v" id="sysReconnect">—</div>
          <div class="k">屏幕请求 / 完成</div><div class="v" id="sysPanelEpoch">—</div>
          <div class="k">按键事件</div><div class="v" id="sysButtons">—</div>
          <div class="k">按键空闲电平</div><div class="v mono" id="sysButtonPins">—</div>
          <div class="k">低有效键掩码</div><div class="v mono" id="sysButtonPolarity">—</div>
          <div class="k">按键队列</div><div class="v" id="sysButtonQueue">—</div>
        </div>
      </div>
    </section>
  </div>

  <div class="grid" id="tab-screen" hidden>
    <section class="card s5">
      <div class="hd"><h2>墨水屏预览</h2>
        <div class="row"><span id="scrBadge" class="pill">—</span>
          <button class="btn ghost sm" type="button" onclick="refreshPanelPreview()">读取真实帧</button></div>
      </div>
      <div class="bd">
        <div class="preview" id="scrPreview">
          <canvas id="scrCanvas" width="400" height="300"></canvas>
        </div>
        <div class="small" style="margin-top:8px">这里是设备当前 Canvas 四色显存的真实合成图，不是网页示意图。全刷约需 15–25 秒。</div>
        <div class="page-groups" id="pageGrid"></div>
        <div class="small" style="margin-top:10px">
          实体键自上而下：前两个切换功能组（如天气 / 日历 / 网络 / 音乐），
          后两个切换组内页面；停在歌词页时，后两个按键专门翻歌词上一页 / 下一页。
        </div>
      </div>
    </section>

    <section class="card s7">
      <div class="hd"><h2>屏幕设置</h2></div>
      <div class="bd">
        <form onsubmit="savePanelSettings(event)">
          <div class="grid">
            <div class="s12 field">
              <label>天气定位方式</label>
              <select id="pSource" onchange="syncPanelForm()">
                <option value="manual">手动经纬度</option>
                <option value="auto">自动公网 IP 定位</option>
              </select>
            </div>
            <div class="s6 field"><label>城市标签</label>
              <input id="pCityInput" maxlength="10" placeholder="显示在屏幕上"></div>
            <div class="s3 field"><label>纬度</label>
              <input id="pLat" type="number" step="0.0001" min="-90" max="90" value="39.9042"></div>
            <div class="s3 field"><label>经度</label>
              <input id="pLon" type="number" step="0.0001" min="-180" max="180" value="116.4074"></div>
            <div class="s6 field"><label>每页停留（秒，最长 12 小时）</label>
              <input id="pSeconds" type="number" min="5" max="43200" step="30" value="3600">
              <div class="row" style="margin-top:6px">
                <button class="btn ghost sm" type="button" onclick="setDwell(300)">5 分</button>
                <button class="btn ghost sm" type="button" onclick="setDwell(900)">15 分</button>
                <button class="btn ghost sm" type="button" onclick="setDwell(1800)">30 分</button>
                <button class="btn ghost sm" type="button" onclick="setDwell(3600)">1 小时</button>
              </div>
            </div>
            <div class="s6 field" style="display:flex;align-items:flex-end">
              <div class="checkline" style="margin:0 0 10px">
                <input id="pAutoRotate" type="checkbox"><label for="pAutoRotate">自动轮播页面</label>
              </div>
            </div>
            <div class="s12 field">
              <button class="btn" type="submit">保存屏幕设置</button>
              <button class="btn ghost" type="button" onclick="refreshPanel()">立即刷新</button>
            </div>
            <div class="s12 field">
              <label>四色面板硬件测试</label>
              <div class="row">
                <button class="btn ghost sm" type="button" onclick="panelTest(1)">全白</button>
                <button class="btn ghost sm" type="button" onclick="panelTest(2)">全黑</button>
                <button class="btn ghost sm" type="button" onclick="panelTest(3)">全红</button>
                <button class="btn ghost sm" type="button" onclick="panelTest(5)">全黄</button>
                <button class="btn ghost sm" type="button" onclick="panelTest(4)">四色测试</button>
              </div>
              <div class="small" style="margin-top:8px">官方驱动：JD79668 / 面板 ID 37 / BUSY 空闲低</div>
            </div>
          </div>
        </form>
        <p class="small">
          日历页使用固件内置的农历与 2004–2026 法定节假日/调休表；
          网页与墨水屏共用同一套结果。
        </p>
      </div>
    </section>
  </div>

  <!-- ================= AI 额度 ================= -->
  <div class="grid" id="tab-ai" hidden>
    <section class="card s7">
      <div class="hd"><h2>DeepSeek API 额度</h2><span id="aiBadge" class="pill">未配置</span></div>
      <div class="bd">
        <div class="net-grid">
          <div class="net-item"><span>可用余额</span><b id="aiBalance">—</b></div>
          <div class="net-item"><span>赠送余额</span><b id="aiGranted">—</b></div>
          <div class="net-item"><span>充值余额</span><b id="aiToppedUp">—</b></div>
          <div class="net-item"><span>更新时间</span><b id="aiUpdated">—</b></div>
        </div>
        <div class="kv" style="margin-top:22px">
          <div class="k">接口</div><div class="v mono">DeepSeek /user/balance</div>
          <div class="k">账户状态</div><div class="v" id="aiStatusDetail">—</div>
        </div>
        <div class="meter" style="margin-top:18px"><i id="aiCompositionBar"></i></div>
        <div class="small" style="margin-top:6px">充值余额占可用余额</div>
        <div class="cal-stats" style="margin-top:12px">
          <div class="cal-stat"><b id="aiGrantedShare">—</b><span>赠送余额占比</span></div>
          <div class="cal-stat"><b id="aiTopUpShare">—</b><span>充值余额占比</span></div>
        </div>
        <div id="aiError" class="small" style="margin-top:12px"></div>
        <div class="small" style="margin-top:12px">
          API Key 只保存在设备 NVS 中，网页读取接口不会返回完整 Key。
        </div>
      </div>
    </section>
    <section class="card s5">
      <div class="hd"><h2>连接设置</h2></div>
      <div class="bd">
        <form onsubmit="saveAiQuota(event)">
          <div class="checkline" style="margin-bottom:12px">
            <input id="aiEnabled" type="checkbox">
            <label for="aiEnabled">启用 DeepSeek 余额页</label>
          </div>
          <div class="field"><label>API Base（只填 https://api.deepseek.com）</label>
            <input id="aiBase" maxlength="120" value="https://api.deepseek.com"
              placeholder="https://api.deepseek.com"></div>
          <div class="field"><label>API Key</label>
            <input id="aiKey" type="password" maxlength="180" autocomplete="new-password"
              placeholder="填写 DeepSeek API Key，留空表示不修改"></div>
          <div class="row">
            <button class="btn" type="submit">保存设置</button>
            <button class="btn ghost" type="button" onclick="refreshAiQuota()">立即刷新余额</button>
            <button class="btn ghost" type="button" onclick="openAiQuotaPage()">显示到墨水屏</button>
            <button class="btn ghost sm" type="button" onclick="clearAiKey()">清除已保存 Key</button>
          </div>
        </form>
      </div>
    </section>
  </div>

  <!-- ================= 音乐 ================= -->
  <div class="grid" id="tab-music" hidden>
    <section class="card s7">
      <div class="hd"><h2>国内音乐电台</h2><span class="pill">Radio Browser</span></div>
      <div class="bd">
        <div id="mTitle" class="value">尚未选择电台</div>
        <div id="mMeta" class="small" style="margin:5px 0 12px">选择一个中国音乐电台开始播放</div>
        <audio id="mAudio" controls preload="none" style="width:100%;height:42px;margin-bottom:10px"></audio>
        <div class="row" style="margin-bottom:10px">
          <button class="btn ghost sm" onclick="changeStation(-1)">上一台</button>
          <button class="btn ghost sm" onclick="changeStation(1)">下一台</button>
          <button class="btn ghost sm" onclick="pushStationToPanel()">推送当前电台</button>
          <span id="mStatus" class="small">未播放</span>
        </div>
        <form onsubmit="searchStation(event)">
          <div class="row">
            <input id="mSearch" maxlength="40" autocomplete="off" placeholder="搜索电台或风格，例如 古典">
            <button class="btn" type="submit">搜索</button>
            <button class="btn ghost" type="button" onclick="loadStations()">换一批</button>
          </div>
        </form>
        <div id="mList" class="events" style="margin-top:12px;max-height:250px">
          <div class="empty">正在获取国内音乐电台…</div></div>
      </div>
    </section>

    <section class="card s5">
      <div class="hd"><h2>网易云音乐</h2></div>
      <div class="bd">
        <div class="field"><label>搜索歌曲、歌手或专辑</label>
          <form onsubmit="openNeteaseSearch(event)">
            <div class="row">
              <input id="nQuery" maxlength="60" autocomplete="off" placeholder="例如 月亮代表我的心">
              <button class="btn" type="submit">搜索</button>
            </div>
          </form>
        </div>
        <div class="field"><label>网易云搜索代理（自建）</label>
          <div class="row">
            <input id="nProxy" type="password" maxlength="180" autocomplete="new-password"
              placeholder="https://你的代理.example.com">
            <button class="btn ghost" type="button" onclick="saveNeteaseProxy()">保存代理</button>
            <button class="btn ghost" type="button" onclick="editNeteaseProxy()">修改</button>
            <button class="btn ghost" type="button" onclick="clearNeteaseProxy()">清除</button>
          </div>
          <div id="nProxyState" class="small" style="margin-top:6px">未配置代理</div>
          <div class="small" style="margin-top:4px">开源包不包含私人代理；需自行部署支持 /search 和 /lyric 的网易云 API，留空时搜索会打开官方网页。保存后地址会隐藏，仅保存在当前浏览器。</div>
        </div>
        <div class="field"><label>歌曲 ID 或链接</label>
          <form onsubmit="loadNeteasePlayer(event)">
            <div class="row">
              <input id="nSongId" maxlength="200" autocomplete="off" placeholder="例如 26608726">
              <button class="btn" type="submit">载入播放器</button>
            </div>
          </form>
        </div>
        <div id="nResults" class="events" style="max-height:170px;margin-bottom:10px">
          <div class="empty">快速搜索后在此选择歌曲</div></div>
        <div id="nPlayerPlaceholder" class="player-placeholder">
          <span class="note">♪</span><b>选择歌曲后载入播放器</b><small>网易云官方播放器会显示在这里</small>
        </div>
        <iframe id="nPlayer" title="网易云播放器" loading="lazy" allow="autoplay" hidden
          style="width:100%;height:96px;border:0;border-radius:12px;background:#111"></iframe>
        <div id="nStatus" class="small" style="margin-top:9px">未载入歌曲，播放由网易云官方播放器完成。</div>
      </div>
    </section>

    <section class="card">
      <div class="hd"><h2>歌词</h2><span id="lStatus" class="small">载入歌曲后自动获取</span></div>
      <div class="bd">
        <div class="grid">
          <div class="s6"><textarea id="lInput" style="min-height:190px"
            placeholder="载入歌曲后自动填入，也可手动粘贴歌词"></textarea></div>
          <div class="s6">
            <div id="lView" class="lyrics-columns" style="height:190px;overflow:auto;border:1px solid var(--cb);border-radius:12px;
              background:var(--sf);padding:14px 18px;line-height:2;font-size:14px">
              <div class="empty">载入歌曲后自动获取歌词</div>
            </div>
          </div>
        </div>
        <div class="row" style="margin-top:12px">
          <button class="btn sm" onclick="showLyrics()">显示歌词</button>
          <button class="btn sm" onclick="pushLyricsToPanel()">推送到墨水屏</button>
          <button class="btn ghost sm" onclick="changeLyricPage(-1)">歌词上一页</button>
          <button class="btn ghost sm" onclick="changeLyricPage(1)">歌词下一页</button>
          <button class="btn ghost sm" onclick="fetchLyricsAgain()">重新获取</button>
          <button class="btn ghost sm" onclick="adjustLyricsFont(-1)">A-</button>
          <button class="btn ghost sm" onclick="adjustLyricsFont(1)">A+</button>
          <button class="btn ghost sm" onclick="clearLyrics()">清空</button>
        </div>
      </div>
    </section>
  </div>

  <!-- ================= 设置 ================= -->
  <div class="grid" id="tab-settings" hidden>
    <section class="card s12">
      <div class="hd"><h2>全局刷新与心跳</h2><span id="monitorBadge" class="pill">30 分钟</span></div>
      <div class="bd">
        <form onsubmit="saveMonitorInterval(event)">
          <div class="row" style="align-items:flex-end">
            <div style="width:180px"><label>周期（秒，10–86400）</label>
              <input id="monitorSeconds" type="number" min="10" max="86400" value="1800"></div>
            <div style="width:150px"><label>常用档位</label>
              <select id="monitorPreset" onchange="setMonitorPreset(Number(this.value))">
                <option value="60">1 分钟</option>
                <option value="300">5 分钟</option>
                <option value="600">10 分钟</option>
                <option value="1800" selected>30 分钟</option>
                <option value="3600">1 小时</option>
                <option value="7200">2 小时</option>
                <option value="10800">3 小时</option>
                <option value="14400">4 小时</option>
                <option value="28800">8 小时</option>
                <option value="43200">12 小时</option>
                <option value="86400">24 小时</option>
              </select></div>
            <button class="btn" type="submit">应用</button>
          </div>
          <div class="small" style="margin-top:10px">
            统一控制 Wi-Fi 扫描、信道/RSSI、DNS/TCP 诊断、电池采样、MQTT 发布，
            以及天气、空气质量和 DeepSeek 余额（外部接口不低于 1 小时）。
            低功耗模式下，这也是休眠时定时唤醒并刷新的周期（建议 1 小时以上）。
            网页状态刷新单独保持 10–60 秒。
          </div>
        </form>
      </div>
    </section>

    <section class="card s12">
      <div class="hd"><h2>低功耗休眠</h2><span id="powerBadge" class="pill">—</span></div>
      <div class="bd">
        <form onsubmit="savePower(event)">
          <div class="row" style="align-items:flex-end">
            <div style="width:120px"><label>状态</label>
              <select id="powerEnabled">
                <option value="1">启用</option>
                <option value="0">关闭</option>
              </select></div>
            <div style="width:150px"><label>浅睡阈值（分钟）</label>
              <input id="powerLightMinutes" type="number" min="1" max="720" value="10"></div>
            <div style="width:150px"><label>深睡阈值（分钟）</label>
              <input id="powerDeepMinutes" type="number" min="2" max="2880" value="30"></div>
            <button class="btn" type="submit">应用</button>
          </div>
          <div class="small" style="margin-top:10px">
            无按键或网页操作 10 分钟后进入浅睡，30 分钟后进入深睡；
            休眠时按上面「全局刷新与心跳」的周期醒来拉取数据并刷新，完成后继续休眠。
            睡眠时按设备第 4 键（IO3）唤醒网页。
          </div>
        </form>
      </div>
    </section>

    <section class="card s6">
      <div class="hd"><h2>Wi-Fi 配置</h2></div>
      <div class="bd">
        <form onsubmit="saveNetwork(event)">
          <div class="field"><label>Wi-Fi 名称</label>
            <input id="ssidInput" maxlength="32" autocomplete="off" required placeholder="手动输入或从扫描结果选择"></div>
          <div class="field"><label>Wi-Fi 密码</label>
            <input id="passInput" type="password" maxlength="64" autocomplete="new-password" placeholder="开放网络可留空"></div>
          <button class="btn" type="submit">保存并重启</button>
        </form>
        <div class="kv" style="margin-top:16px">
          <div class="k">配置热点</div><div class="v" id="apInfo">—</div>
          <div class="k">热点密码</div><div class="v">yuanxi1234</div>
          <div class="k">当前地址</div><div class="v" id="hostInfo">—</div>
          <div class="k">mDNS</div><div class="v" id="mdnsInfo">—</div>
        </div>
      </div>
    </section>

    <section class="card s6">
      <div class="hd"><h2>账号与备份</h2></div>
      <div class="bd">
        <form onsubmit="saveAdmin(event)" style="margin-bottom:16px">
          <div class="field"><label>管理员用户名</label>
            <input id="adminUser" maxlength="16" autocomplete="username"></div>
          <div class="field"><label>新密码</label>
            <input id="adminPass" type="password" minlength="6" maxlength="32" autocomplete="new-password" placeholder="至少 6 位"></div>
          <div class="field"><label>确认新密码</label>
            <input id="adminConfirm" type="password" minlength="6" maxlength="32" autocomplete="new-password"></div>
          <button class="btn" type="submit">更新登录凭据</button>
        </form>
        <div class="row">
          <a class="btn ghost sm" href="/api/backup" download>下载配置备份</a>
          <input id="restoreFile" type="file" accept="application/json,.json" style="max-width:210px;font-size:12px;padding:8px">
          <button class="btn ghost sm" onclick="restoreBackup()">上传并恢复</button>
        </div>
        <div class="row" style="margin-top:16px">
          <button class="btn ghost sm" onclick="rebootDevice()">重启设备</button>
          <button class="btn danger sm" onclick="resetDevice()">清除配置</button>
        </div>
      </div>
    </section>

    <section class="card s12">
      <div class="hd"><h2>项目信息</h2><span class="pill">hyydf</span></div>
      <div class="bd">
        <div class="kv">
          <div class="k">软件研发</div><div class="v">会咬鸢的风 · hyydf</div>
          <div class="k">固件项目</div><div class="v">鸢息（Yuanxi）</div>
          <div class="k">硬件平台</div><div class="v">喵哎 MiaooAim ESP32-S3 · 4.2 英寸四色墨水屏</div>
          <div class="k">软件说明</div><div class="v">应用层、网页控制台、墨水屏页面和业务功能为独立研发实现；EPD 驱动、字库及图标等上游组件按各自许可证保留。</div>
        </div>
      </div>
    </section>

    <section class="card">
      <div class="hd"><h2>集成设置 · MQTT / UART</h2></div>
      <div class="bd">
        <form onsubmit="saveSettings(event)">
          <div class="grid">
            <div class="s12 field">
              <div class="checkline"><input id="mqttEnabled" type="checkbox">
                <label for="mqttEnabled">启用 MQTT 与 Home Assistant 自动发现</label></div>
            </div>
            <div class="s6 field"><label>MQTT Broker 地址</label>
              <input id="mqttHost" maxlength="64" placeholder="例如 192.168.1.100"></div>
            <div class="s6 field"><label>端口</label>
              <input id="mqttPort" type="number" min="1" max="65535" value="1883"></div>
            <div class="s6 field"><label>MQTT 用户名</label>
              <input id="mqttUser" maxlength="32" autocomplete="off"></div>
            <div class="s6 field"><label>MQTT 密码</label>
              <input id="mqttPassword" type="password" maxlength="48" autocomplete="new-password" placeholder="留空保持原密码"></div>
            <div class="s6 field"><label>状态主题前缀</label>
              <input id="mqttBase" maxlength="32"></div>
            <div class="s6 field"><label>HA Discovery 前缀</label>
              <input id="mqttDiscovery" maxlength="32" value="homeassistant"></div>
            <div class="s6 field"><label>UART 波特率</label>
              <select id="serialBaud">
                <option value="9600">9600</option><option value="19200">19200</option>
                <option value="38400">38400</option><option value="57600">57600</option>
                <option value="74880">74880</option><option value="115200">115200</option>
              </select></div>
            <div class="s6 field" style="display:flex;align-items:flex-end">
              <button class="btn" type="submit">保存集成设置</button></div>
          </div>
        </form>
        <div class="kv" style="margin-top:14px">
          <div class="k">MQTT 状态</div><div class="v" id="mqttDetail">—</div>
          <div class="k">状态主题</div><div class="v mono" id="mqttTopic">—</div>
          <div class="k">Telnet 串口桥</div><div class="v" id="serialDetail">—</div>
          <div class="k">UART1 引脚</div><div class="v mono">TX GPIO43 · RX GPIO44 · GND</div>
        </div>
      </div>
    </section>

    <section class="card s12">
      <div class="hd"><h2>固件 OTA 升级</h2><span class="pill">双 OTA 分区</span></div>
      <div class="bd">
        <div class="field"><label>选择 PlatformIO 生成的 firmware.bin</label>
          <input id="otaFile" type="file" accept=".bin,application/octet-stream"></div>
        <div class="row">
          <button class="btn" type="button" onclick="uploadOta()">上传并升级</button>
          <span id="otaStatus" class="small">只上传应用固件，不清除 Wi-Fi、屏幕设置和歌词缓存。</span>
        </div>
      </div>
    </section>
  </div>

  <div class="footer">鸢息（非官方修改版） · 软件研发：会咬鸢的风（hyydf） · 硬件平台：<a href="https://gitee.com/gxp666111/miaomiao" target="_blank" rel="noopener">喵哎 MiaooAim</a> · 天气与空气质量数据来自 Open-Meteo</div>
</div>
<div id="toast" class="toast"></div>
<script>
/* ===================== helpers ===================== */
const $ = id => document.getElementById(id);
const fmtAge = s => s < 60 ? s + ' 秒前' : s < 3600 ? Math.floor(s/60) + ' 分钟前' : Math.floor(s/3600) + ' 小时前';
let last = null;
let lastPreviewRefresh = -1;
let lastPreviewPage = -1;
let previewBusy = false;
let statusBusy = false;
let statusFailures = 0;
let recoveryReloadScheduled = false;
let eventsBusy = false;
let panelPageTimer = 0;
let panelPageSending = false;
let pendingPanelPage = -1;
let panelControlBusy = false;
let aiBusy = false;
let lastAiRevision = -1;
let deviceAuthHeader = '';
try {
  if(location.username || location.password){
    deviceAuthHeader = 'Basic ' + btoa(decodeURIComponent(location.username) + ':' +
      decodeURIComponent(location.password));
  }
} catch(e) {}

function fetchDevice(url, options){
  const opts = Object.assign({}, options || {});
  const headers = new Headers(opts.headers || {});
  if(deviceAuthHeader) headers.set('Authorization', deviceAuthHeader);
  opts.headers = headers;
  // Browsers reject Request construction when the resolved URL contains
  // embedded userinfo (http://user:pass@host/...). Keep the resolved URL clean
  // and authenticate through the Authorization header instead.
  const target = new URL(url, location.href);
  target.username = '';
  target.password = '';
  opts.credentials = 'same-origin';
  return fetch(target.href, opts);
}

function toast(msg){
  const t = $('toast'); t.textContent = msg; t.classList.add('show');
  clearTimeout(t._h); t._h = setTimeout(()=>t.classList.remove('show'), 2200);
}
async function getJson(url, opt){
  const options = Object.assign({cache:'no-store'}, opt||{});
  if(!options.signal && typeof AbortSignal !== 'undefined' && AbortSignal.timeout)
    options.signal = AbortSignal.timeout(8000);
  const r = await fetchDevice(url, options);
  if(!r.ok) throw new Error('HTTP ' + r.status);
  return r.json();
}
function post(url, params){
  return getJson(url, {method:'POST',
    headers:{'Content-Type':'application/x-www-form-urlencoded'},
    body:new URLSearchParams(params)});
}
function postJson(url, payload){
  return getJson(url, {method:'POST',
    headers:{'Content-Type':'application/json'},
    body:JSON.stringify(payload)});
}

/* ===================== weather theme + tabs ===================== */
const THEME_NAMES = {rain:'雨', snow:'雪', wind:'风', sunny:'晴', cloudy:'阴'};
const RAIN_CODES = [51,53,55,56,57,61,63,65,66,67,80,81,82,95,96,99];
const SNOW_CODES = [71,73,75,77,85,86];

function pickWeatherTheme(code, wind, gust){
  const c = Number(code);
  if(SNOW_CODES.includes(c)) return 'snow';
  if(RAIN_CODES.includes(c)) return 'rain';
  if(Number(wind || 0) >= 30 || Number(gust || 0) >= 45) return 'wind';
  if(c === 0 || c === 1) return 'sunny';
  return 'cloudy';
}

let fxRaf = 0, fxLast = 0, fxType = 'none', fxParticles = [], fxW = 0, fxH = 0, fxDpr = 1;
let fxDay = true, fxStarSprite = null;
const fxRainImage = $('rainSprite');
const fxSnowImages = [$('snowSprite0'), $('snowSprite1'), $('snowSprite2')];
const reduceMotion = window.matchMedia && window.matchMedia('(prefers-reduced-motion: reduce)').matches;

function applyWeatherTheme(name, isDay){
  const theme = THEME_NAMES[name] ? name : 'cloudy';
  const day = isDay !== false && isDay !== 0;
  document.body.dataset.theme = theme;
  document.body.dataset.night = (theme === 'sunny' && !day) ? '1' : '0';
  const txt = $('weatherThemeText');
  if(txt) txt.textContent = '天气主题 · ' + (theme === 'sunny' && !day ? '晴夜' : THEME_NAMES[theme]);
  initWeatherFx(theme, day);
}

const THEME_SCENES = ['rain','snow','wind','sunny','cloudy','night'];
const SCENE_LABELS = {rain:'雨天', snow:'雪天', wind:'大风', sunny:'晴天', cloudy:'阴天', night:'晴夜'};
let weatherMode = 'auto', manualModeUntil = 0;
const realNow = () => (window.performance && performance.timeOrigin && performance.now)
  ? performance.timeOrigin + performance.now()
  : Date.now();

function applyThemeMode(mode){
  if(mode === 'night') applyWeatherTheme('sunny', false);
  else applyWeatherTheme(mode, true);
}
function autoDaylight(){
  const computed = isDaylightNow();
  return computed === null ? weatherIsDayNow : computed;
}
function applyAutoTheme(){
  if(weatherCodeNow == null){ applyWeatherTheme('cloudy', true); return; }
  const theme = pickWeatherTheme(weatherCodeNow, weatherWindNow, weatherGustNow);
  applyWeatherTheme(theme, theme === 'sunny' ? autoDaylight() : true);
}
function setWeatherMode(mode, persist){
  if(mode !== 'auto' && !THEME_SCENES.includes(mode)) mode = 'auto';
  weatherMode = mode;
  const sel = $('weatherMode');
  if(sel) sel.value = mode;
  if(mode === 'auto'){
    manualModeUntil = 0;
    if(persist !== false){
      try{ localStorage.removeItem('yuanxi-weather-mode'); localStorage.removeItem('yuanxi-weather-mode-until'); }catch(e){}
    }
    if(sel) sel.title = '默认自动跟随天气；可手动固定场景';
    applyAutoTheme();
    if(persist !== false) toast('已恢复自动天气主题');
    return;
  }
  manualModeUntil = persist === false ? 0 : realNow() + 60 * 60 * 1000;
  if(persist !== false){
    try{
      localStorage.setItem('yuanxi-weather-mode', mode);
      localStorage.setItem('yuanxi-weather-mode-until', String(manualModeUntil));
    }catch(e){}
  }
  if(sel) sel.title = persist === false
    ? '演示预览场景，不保存'
    : '手动场景，约 60 分钟后自动恢复';
  applyThemeMode(mode);
  if(persist !== false) toast('已强制' + SCENE_LABELS[mode] + '，1 小时后自动恢复');
}
function restoreWeatherMode(){
  let mode = 'auto', until = 0;
  try{
    mode = localStorage.getItem('yuanxi-weather-mode') || 'auto';
    until = Number(localStorage.getItem('yuanxi-weather-mode-until') || 0);
  }catch(e){}
  const sel = $('weatherMode');
  if(mode !== 'auto' && THEME_SCENES.includes(mode) && until > realNow()){
    weatherMode = mode;
    manualModeUntil = until;
    if(sel){ sel.value = mode; sel.title = '手动场景，约 ' + Math.max(1, Math.ceil((until - realNow()) / 60000)) + ' 分钟后自动恢复'; }
    applyThemeMode(mode);
  }else{
    if(mode !== 'auto'){
      try{ localStorage.removeItem('yuanxi-weather-mode'); localStorage.removeItem('yuanxi-weather-mode-until'); }catch(e){}
    }
    weatherMode = 'auto';
    manualModeUntil = 0;
    if(sel){ sel.value = 'auto'; sel.title = '默认自动跟随天气；可手动固定场景'; }
  }
}
function checkManualExpiry(){
  if(weatherMode === 'auto') return;
  const sel = $('weatherMode');
  if(!manualModeUntil){
    if(sel) sel.title = '演示预览场景，不保存';
    return;
  }
  const left = manualModeUntil - realNow();
  if(left <= 0){
    setWeatherMode('auto');
    toast('手动场景已到期，恢复自动天气主题');
  }else if(sel){
    sel.title = '手动场景，约 ' + Math.max(1, Math.ceil(left / 60000)) + ' 分钟后自动恢复';
  }
}
setInterval(checkManualExpiry, 15 * 1000);

function fxResize(){
  const cv = $('fxCanvas'); if(!cv) return;
  fxDpr = Math.min(2, window.devicePixelRatio || 1);
  fxW = window.innerWidth; fxH = window.innerHeight;
  cv.width = Math.max(1, Math.round(fxW * fxDpr));
  cv.height = Math.max(1, Math.round(fxH * fxDpr));
  cv.getContext('2d').setTransform(fxDpr,0,0,fxDpr,0,0);
}
function fxSeed(type, day){
  fxParticles = [];
  if(type === 'rain'){
    const n = Math.round(Math.min(90, Math.max(45, fxW / 14)));
    for(let i=0;i<n;i++) fxParticles.push({
      x:Math.random()*fxW, y:Math.random()*fxH, len:12+Math.random()*16,
      speed:280+Math.random()*260, alpha:.38+Math.random()*.30,
      drift:-.62+Math.random()*.22
    });
  } else if(type === 'snow'){
    const n = Math.round(Math.min(85, Math.max(45, fxW / 15)));
    for(let i=0;i<n;i++){
      const crystal = Math.random() < .26;
      fxParticles.push({
        x:Math.random()*fxW, y:Math.random()*fxH, img:i % fxSnowImages.length,
        r:crystal ? 4.5+Math.random()*3.5 : 1.6+Math.random()*1.5,
        crystal, speed:crystal ? 13+Math.random()*14 : 18+Math.random()*24,
        alpha:crystal ? .58+Math.random()*.26 : .40+Math.random()*.28,
        drift:6+Math.random()*15, phase:Math.random()*Math.PI*2,
        rot:Math.random()*Math.PI*2, spin:(Math.random()-.5)*.7
      });
    }
  } else if(type === 'wind'){
    const n = Math.round(Math.min(24, Math.max(12, fxW / 54)));
    for(let i=0;i<n;i++) fxParticles.push({
      x:Math.random()*fxW, y:Math.random()*fxH, len:90+Math.random()*170,
      speed:150+Math.random()*190, alpha:.08+Math.random()*.10,
      bend:(Math.random()-.5)*28
    });
    for(let i=0;i<9;i++) fxParticles.push({
      leaf:true, x:Math.random()*fxW, y:Math.random()*fxH,
      r:2.6+Math.random()*2.6, speed:150+Math.random()*110,
      alpha:.16+Math.random()*.14, phase:Math.random()*Math.PI*2,
      rot:Math.random()*Math.PI*2, spin:(Math.random()-.5)*3
    });
  } else if(type === 'sunny'){
    if(day){
      for(let i=0;i<26;i++) fxParticles.push({
        x:Math.random()*fxW, y:Math.random()*fxH, r:1+Math.random()*2.2,
        speed:4+Math.random()*9, alpha:.14+Math.random()*.26,
        phase:Math.random()*Math.PI*2, twinkle:.4+Math.random()*1.3
      });
    }else{
      for(let i=0;i<150;i++){
        const kind = Math.random() < .10 ? 2 : (Math.random() < .42 ? 1 : 0);
        fxParticles.push({
          x:Math.random()*fxW, y:Math.random()*fxH,
          r:kind === 2 ? 4+Math.random()*4 : kind === 1 ? 1.1+Math.random()*1.4 : .45+Math.random()*.7,
          kind, speed:0, alpha:kind === 2 ? .55+Math.random()*.35 : .28+Math.random()*.45,
          phase:Math.random()*Math.PI*2, twinkle:.5+Math.random()*1.5
        });
      }
    }
  }
}
function starSprite(){
  if(fxStarSprite) return fxStarSprite;
  const c = document.createElement('canvas');
  c.width = c.height = 64;
  const g = c.getContext('2d');
  const rg = g.createRadialGradient(32,32,0,32,32,17);
  rg.addColorStop(0,'rgba(255,255,255,.95)');
  rg.addColorStop(.30,'rgba(236,246,255,.48)');
  rg.addColorStop(1,'rgba(210,232,255,0)');
  g.fillStyle = rg; g.fillRect(0,0,64,64);
  g.strokeStyle = 'rgba(255,255,255,.88)';
  g.lineWidth = 1.3; g.lineCap = 'round';
  g.beginPath(); g.moveTo(32,7); g.lineTo(32,57); g.moveTo(7,32); g.lineTo(57,32); g.stroke();
  g.globalAlpha = .52;
  g.beginPath(); g.moveTo(17,17); g.lineTo(47,47); g.moveTo(47,17); g.lineTo(17,47); g.stroke();
  g.globalAlpha = 1;
  fxStarSprite = c; return c;
}
function fxDraw(dt){
  const cv = $('fxCanvas'); if(!cv || fxType === 'none') return;
  const ctx = cv.getContext('2d');
  ctx.clearRect(0,0,fxW,fxH);
  if(fxType === 'rain'){
    if(!fxRainImage || !fxRainImage.complete || !fxRainImage.naturalWidth) return;
    for(const p of fxParticles){
      p.y += p.speed*dt; p.x += p.drift*p.speed*dt;
      if(p.y > fxH + 20){ p.y = -40 - Math.random()*120; p.x = Math.random()*fxW; }
      if(p.x < -70) p.x = fxW + 35;
      const h = p.len, w = h*.52;
      ctx.save();
      ctx.translate(p.x,p.y); ctx.rotate(-Math.atan2(p.drift,1));
      ctx.globalAlpha = p.alpha;
      ctx.drawImage(fxRainImage,-w/2,-h,w,h);
      ctx.restore();
    }
    ctx.globalAlpha = 1;
  } else if(fxType === 'snow'){
    if(!fxSnowImages.length || !fxSnowImages[0].complete || !fxSnowImages[0].naturalWidth) return;
    for(const p of fxParticles){
      p.y += p.speed*dt; p.phase += dt*(p.crystal ? .35 : .72);
      p.rot += (p.spin || 0)*dt;
      p.x += Math.sin(p.phase)*p.drift*dt;
      if(p.y > fxH + 24){ p.y = -30-Math.random()*50; p.x = Math.random()*fxW; }
      if(p.x < -28) p.x = fxW + 20; else if(p.x > fxW + 28) p.x = -20;
      const img = fxSnowImages[p.img] || fxSnowImages[0];
      const s = p.crystal ? p.r*3.4 : p.r*4.0;
      ctx.save(); ctx.translate(p.x,p.y); ctx.rotate(p.rot);
      ctx.globalAlpha = p.alpha;
      if(p.crystal){ ctx.shadowColor = 'rgba(78,132,188,.55)'; ctx.shadowBlur = 4; }
      ctx.drawImage(img,-s/2,-s/2,s,s);
      ctx.restore();
    }
    ctx.globalAlpha = 1;
  } else if(fxType === 'wind'){
    const now = performance.now();
    ctx.lineCap = 'round'; ctx.lineWidth = 1.2;
    for(const p of fxParticles){
      if(p.leaf){
        p.x += p.speed*dt;
        p.y += Math.sin(now*.0014+p.phase)*16*dt;
        p.rot += p.spin*dt;
        if(p.x > fxW + 30){ p.x = -30; p.y = Math.random()*fxH; }
        ctx.save(); ctx.translate(p.x,p.y); ctx.rotate(p.rot);
        ctx.fillStyle = `rgba(78,162,142,${p.alpha})`;
        ctx.beginPath(); ctx.ellipse(0,0,p.r*2.1,p.r*.72,0,0,Math.PI*2); ctx.fill();
        ctx.restore();
        continue;
      }
      p.x += p.speed*dt;
      if(p.x > fxW + p.len){ p.x = -p.len-Math.random()*fxW*.25; p.y = Math.random()*fxH; }
      ctx.strokeStyle = `rgba(118,214,194,${p.alpha})`;
      ctx.beginPath(); ctx.moveTo(p.x,p.y);
      ctx.quadraticCurveTo(p.x+p.len*.55, p.y+p.bend*.4, p.x+p.len, p.y+p.bend); ctx.stroke();
    }
  } else if(fxType === 'sunny'){
    const now = performance.now();
    if(fxDay){
      for(const p of fxParticles){
        p.y -= p.speed*dt;
        p.x += Math.sin(p.phase + p.y*.01)*2.2*dt;
        if(p.y < -6){ p.y = fxH + 6; p.x = Math.random()*fxW; }
        const a = Math.max(0, p.alpha*(.55+.45*Math.sin(now*.0007)));
        ctx.fillStyle = `rgba(255,214,130,${a})`;
        ctx.beginPath(); ctx.arc(p.x,p.y,p.r,0,Math.PI*2); ctx.fill();
      }
    }else{
      const sprite = starSprite();
      for(const p of fxParticles){
        const pulse = .58+.42*Math.sin(now*.0012*p.twinkle+p.phase);
        const a = Math.max(0, p.alpha*pulse);
        if(p.kind === 2){
          const s = p.r*3.0;
          ctx.save(); ctx.translate(p.x,p.y); ctx.rotate(p.phase*.08);
          ctx.globalAlpha = a; ctx.drawImage(sprite,-s/2,-s/2,s,s); ctx.restore();
        }else{
          ctx.fillStyle = `rgba(235,245,255,${a})`;
          ctx.beginPath(); ctx.arc(p.x,p.y,p.r,0,Math.PI*2); ctx.fill();
        }
      }
      ctx.globalAlpha = 1;
    }
  }
}
function fxLoop(ts){
  if(fxType === 'none' || document.hidden || reduceMotion){ fxRaf = 0; return; }
  const dt = fxLast ? Math.min(.05, (ts-fxLast)/1000) : .016;
  fxLast = ts;
  fxDraw(dt);
  fxRaf = requestAnimationFrame(fxLoop);
}
function initWeatherFx(type, day){
  fxType = reduceMotion ? 'none' : type;
  fxDay = day;
  if(fxRaf){ cancelAnimationFrame(fxRaf); fxRaf = 0; }
  const cv = $('fxCanvas');
  if(cv) cv.getContext('2d').clearRect(0,0,cv.width,cv.height);
  if(fxType === 'none') return;
  fxResize(); fxSeed(type, day); fxLast = 0;
  fxRaf = requestAnimationFrame(fxLoop);
}
document.addEventListener('visibilitychange', () => {
  if(!document.hidden && fxType !== 'none' && !reduceMotion && !fxRaf){
    fxLast = 0; fxRaf = requestAnimationFrame(fxLoop);
  }
});
window.addEventListener('resize', () => {
  if(fxType !== 'none'){ fxResize(); fxSeed(fxType, fxDay); }
});
applyWeatherTheme('cloudy', true);

function showTab(name){
  document.querySelectorAll('.tabs .tab').forEach(b => b.classList.toggle('active', b.dataset.tab === name));
  ['dash','weather','calendar','network','system','screen','ai','music','settings'].forEach(t => {
    const el = $('tab-' + t); if(el) el.hidden = (t !== name);
  });
  if(name === 'calendar') renderCalendar();
  if(name === 'network'){ drawLatencyChart(last); scanWifi(); }
  if(name === 'screen') refreshPanelPreview();
  if(name === 'ai') loadAiQuota();
  if(name === 'music' && !stations.length) loadStations();
}
function openNetworkTools(){ showTab('network'); }
async function refreshDashboard(){
  toast('正在刷新设备状态…');
  await Promise.allSettled([refreshStatus(), fetchWeather(), fetchPublicIp(), loadAiQuota()]);
  toast('状态已刷新');
}

/* ===================== status poll ===================== */
const PAGE_NAMES = ['总览','实时天气','今日概览','日历','网络状态','DNS / TCP','信号与信道',
  '附近 Wi-Fi','系统信息','公网信息','未来 7 天','音乐与点歌','歌词','DeepSeek 余额'];
const PAGE_GROUPS = [
  {name:'总览', pages:[0]},
  {name:'天气', pages:[1,2,10]},
  {name:'日历', pages:[3]},
  {name:'网络', pages:[4,5,6,7]},
  {name:'系统', pages:[8,9]},
  {name:'音乐', pages:[11,12]},
  {name:'AI', pages:[13]}
];

async function refreshStatus(){
  if(statusBusy) return;
  statusBusy = true;
  try {
    let s;
    try { s = await getJson('/api/status'); } catch(e){
      statusFailures++;
      $('modeText').textContent = '连接中断';
      $('modeDot').className = 'dot bad';
      if(statusFailures >= 3 && !recoveryReloadScheduled){
        recoveryReloadScheduled = true;
        $('modeText').textContent = '正在自动恢复连接…';
        setTimeout(()=>location.reload(), 1500);
      }
      return;
    }
  statusFailures = 0;
  const previousStatus = last;
  last = s;
  if(previousStatus && previousStatus.lyricPage !== s.lyricPage){
    currentLyricPage = s.lyricPage || 0;
    if($('lInput').value) showLyrics();
    $('lStatus').textContent = s.panelBusy
      ? `墨水屏刷新中：歌词 ${currentLyricPage+1}/${s.lyricPages || 1} 页`
      : `墨水屏歌词：${currentLyricPage+1}/${s.lyricPages || 1} 页`;
  }
  $('modeDot').className = 'dot ' + (s.connected ? 'ok' : 'bad');
  $('modeText').textContent = s.configMode ? '配网模式' : (s.connected ? '已连接' : '未联网');
  $('batteryPill').textContent = s.batteryValid
    ? `${s.batteryCharging ? '充电 ' : ''}${s.batteryPercent}% · ${(s.batteryVoltageMv / 1000).toFixed(2)}V`
    : '电量 —';
  if($('dQuickNote')){
    const panelText = s.panelBusy || s.panelPending ? '墨水屏刷新中' :
      (s.panelDetected ? '墨水屏就绪' : '墨水屏未连接');
    const quotaText = s.aiQuotaValid
      ? `DeepSeek ${Number(s.aiQuotaBalance || 0).toFixed(2)} ${s.aiQuotaCurrency || 'CNY'}`
      : 'DeepSeek 未获取';
    $('dQuickNote').textContent =
      `${panelText} · Wi-Fi ${s.connected ? (s.rssi || 0) + ' dBm' : '未连接'} · ${quotaText}`;
  }

  $('dSsid').textContent = s.ssid || '—';
  $('dIp').textContent = 'IP ' + (s.ip || '—');
  $('dRssi').textContent = s.connected ? (s.rssi || 0) + ' dBm' : '—';
  const pct = Math.max(0, Math.min(100, ((s.rssi || -100) + 95) * 100 / 60));
  $('dRssiBar').style.width = pct + '%';
  $('dChannel').textContent = '信道 ' + (s.channel || '—');
  $('dInternet').textContent = s.internetOk ? '在线' : '离线';
  $('dInternet').className = 'value ' + (s.internetOk ? 'good' : 'bad');
  $('dLatency').textContent = '延迟 ' + (s.latency >= 0 ? s.latency + ' ms' : '—');
  $('dUptime').textContent = '运行 ' + fmtUptime(s.uptime);
  const now = new Date();
  $('dClock').textContent = s.time ? new Date(s.time * 1000).toLocaleTimeString('zh-CN', {hour12:false}) : now.toLocaleTimeString('zh-CN', {hour12:false});

  $('dPanelBadge').textContent = s.panelDetected ? '已就绪' : '未连接';
  $('dPanelDriver').textContent = s.panelDriver || '—';
  const panelPage = Number.isFinite(s.panelRequestedPage) ? s.panelRequestedPage : s.panelPage;
  $('dPanelPage').textContent = (PAGE_NAMES[panelPage] || '—') + ' · ' + (panelPage+1) + '/' + s.panelPages
    + (s.panelPending || s.panelBusy ? ' · 刷新中' : '');
  $('dPanelRefresh').textContent = (s.panelRefreshes || 0) + ' 次';
  $('dHeap').textContent = ((s.heap || 0) / 1024).toFixed(0) + ' KB';
  $('dPsram').textContent = ((s.psram || 0) / 1024).toFixed(0) + ' KB';

  const heapPercent = usePercent(s.heapUsed, s.heapTotal);
  const psramPercent = usePercent(s.psramUsed, s.psramTotal);
  const sketchPercent = usePercent(s.sketchUsed, s.sketchTotal);
  const quality = wifiQuality(s.rssi || -100);
  $('sysChip').textContent = s.chipModel || '未知';
  $('sysChipRev').textContent = 'revision ' + (s.chipRevision ?? '—');
  $('sysCpu').textContent = (s.chipCores || '—') + ' 核 · ' + (s.cpuMhz || '—') + ' MHz';
  $('sysReset').textContent = s.resetReason || '—';
  $('sysFw').textContent = s.firmwareVersion || '—';
  $('sysBuild').textContent = s.buildDate || '—';
  $('sysSdk').textContent = s.sdkVersion || '—';
  $('sysHeap').textContent = fmtBytes(s.heapUsed) + ' / ' + fmtBytes(s.heapTotal) +
    '（空闲 ' + fmtBytes(s.heap) + '）';
  $('sysMaxBlock').textContent = fmtBytes(s.maxAllocHeap);
  $('sysPsram').textContent = fmtBytes(s.psramUsed) + ' / ' + fmtBytes(s.psramTotal) +
    '（空闲 ' + fmtBytes(s.psram) + '）';
  $('sysHeapBar').style.width = heapPercent.toFixed(1) + '%';
  $('sysPsramBar').style.width = psramPercent.toFixed(1) + '%';
  $('sysMemBadge').textContent = 'Heap ' + heapPercent.toFixed(0) + '% · PSRAM ' + psramPercent.toFixed(0) + '%';
  $('sysSketch').textContent = fmtBytes(s.sketchUsed) + ' / ' + fmtBytes(s.sketchTotal) +
    '（剩余 ' + fmtBytes(s.sketchFree) + '）';
  $('sysFlashMode').textContent = s.flashMode || '—';
  $('sysFlashSpeed').textContent = (s.flashSpeedMhz || '—') + ' MHz';
  $('sysSketchBar').style.width = sketchPercent.toFixed(1) + '%';
  const temp = Number(s.chipTemperature);
  $('sysTemp').textContent = Number.isFinite(temp) && temp > -100 ? temp.toFixed(1) + ' °C' : '不可用';
  $('sysTempBadge').textContent = Number.isFinite(temp) && temp > -100 ? '内部传感器' : '无传感器';
  $('sysUptime').textContent = fmtUptime(s.uptime);
  $('sysBattery').textContent = s.batteryValid
    ? s.batteryPercent + '% · ' + (s.batteryVoltageMv / 1000).toFixed(2) + ' V' : '未检测';
  $('sysDisplayStack').textContent = fmtBytes(s.displayTaskStackFree);
  $('sysNetworkStack').textContent = fmtBytes(s.networkTaskStackFree);
  $('sysButtonStack').textContent = fmtBytes(s.buttonTaskStackFree);
  $('sysSsid').textContent = s.ssid || '未连接';
  $('sysSsid').title = s.ssid || '未连接';
  $('sysRssi').textContent = s.connected ? (s.rssi || 0) + ' dBm' : '—';
  $('sysQuality').textContent = s.connected ? quality : '未连接';
  $('sysQuality').className = 'pill ' + (!s.connected ? 'bad' :
    quality === '优秀' || quality === '良好' ? 'ok' : quality === '一般' ? 'warn' : 'bad');
  $('sysChannel').textContent = s.connected ? 'CH ' + (s.channel || '—') : '—';
  $('sysTxPower').textContent = s.connected ? (s.txPower || 0) + ' dBm' : '—';
  $('sysBssid').textContent = s.bssid || '—';
  $('sysMac').textContent = s.wifiMac || '—';
  $('sysScan').textContent = s.scanInProgress
    ? '正在扫描…'
    : (s.scanRevision ? (s.scanCount + ' 个网络 · ' + Math.round(s.scanAgeSeconds || 0) + ' 秒前 · ' + fmtPeriod(s.monitorSeconds || 1800) + '周期') : '等待首次扫描');
  $('sysIp').textContent = s.ip || '—';
  $('sysGateway').textContent = s.gateway || '—';
  $('sysSubnet').textContent = s.subnet || '—';
  $('sysDns').textContent = s.dns || '—';
  $('sysLatency').textContent = (s.latency >= 0 ? s.latency : '—') + ' / ' +
    (s.gatewayLatency >= 0 ? s.gatewayLatency : '—') + ' ms';
  $('sysNetBadge').textContent = s.internetOk ? '互联网在线' : '互联网离线';
  $('sysNetBadge').className = 'pill ' + (s.internetOk ? 'ok' : 'bad');
  $('sysDriver').textContent = s.panelDriver || '—';
  $('sysPanelPage').textContent = (PAGE_NAMES[s.panelPage] || '—') + ' · ' + ((s.panelPage || 0) + 1) + '/' + s.panelPages;
  $('sysRefreshCount').textContent = (s.panelRefreshes || 0) + ' 次';
  $('sysRefreshMs').textContent = s.panelRefreshMs ? (s.panelRefreshMs / 1000).toFixed(1) + ' 秒' : '—';
  $('sysBusy').textContent = s.panelBusyHealthy ? '正常' : '定时回退';
  $('sysPanelBadge').textContent = s.panelDetected ? '已连接' : '未连接';
  $('sysPanelBadge').className = 'pill ' + (s.panelDetected ? 'ok' : 'bad');
  $('sysChecks').textContent = (s.checksSuccess || 0) + ' 成功 · ' + (s.checksFail || 0) + ' 失败';
  $('sysHeartbeat').textContent = (s.sampleRevision || 0) + ' 次 · ' +
    Math.round(s.sampleAgeSeconds || 0) + ' 秒前 · ' + fmtPeriod(s.heartbeatIntervalSeconds || 1800) + '周期';
  $('sysGatewayState').textContent = s.gatewayOk ? '在线' : '离线';
  $('sysReconnect').textContent = (s.wifiRecoveryAttempts || 0) + ' 次';
  $('sysPanelEpoch').textContent = (s.panelRequestEpoch || 0) + ' / ' + (s.panelCompletedEpoch || 0);
  $('sysButtons').textContent = (s.buttonPresses || 0) + ' 次 · 丢弃 ' + (s.buttonDropped || 0);
  $('sysButtonPins').textContent = '0x' + Number(s.buttonPinMask || 0).toString(16).padStart(2, '0').toUpperCase();
  $('sysButtonPolarity').textContent = '0x' + Number(s.buttonActiveLowMask || 0).toString(16).padStart(2, '0').toUpperCase();
  $('sysButtonQueue').textContent = (s.buttonQueueDepth || 0) + ' 个待处理';
  $('sysHealthBadge').textContent = s.internetOk && s.gatewayOk ? '正常' : '异常';
  $('sysHealthBadge').className = 'pill ' + (s.internetOk && s.gatewayOk ? 'ok' : 'warn');

  if($('monitorSeconds') && document.activeElement !== $('monitorSeconds')){
    $('monitorSeconds').value = s.monitorSeconds || 1800;
    $('monitorBadge').textContent = fmtPeriod(s.monitorSeconds || 1800);
    if($('monitorPreset')) $('monitorPreset').value = String(s.monitorSeconds || 1800);
  }
  syncPower(s);
  $('apInfo').textContent = s.apSsid || '—';
  $('hostInfo').textContent = s.ip || '—';
  $('mdnsInfo').textContent = s.mdns || '—';
  $('adminUser').value = s.adminUser || '';
  $('mqttDetail').textContent = s.mqttEnabled
    ? (s.mqttConnected ? '已连接 ' + (s.mqttHost || '') : '未连接 · ' + (s.mqttState || ''))
    : '未启用';
  $('mqttTopic').textContent = (s.mqttBase || '—') + '/state';
  $('serialDetail').textContent = s.serialState || '—';
  if($('scanState')){
    $('scanState').textContent = s.scanInProgress
      ? '正在自动扫描…'
      : (s.scanRevision ? `缓存 ${s.scanCount} 个网络 · ${Math.max(0, Math.round(s.scanAgeSeconds || 0))} 秒前` : '等待首次扫描');
  }
  if($('toolResult')){
    if(!s.diagnosticValid){
      $('toolResult').innerHTML = '正在等待首轮自动 DNS / TCP 诊断…';
    }else{
      const target = `${esc(s.diagnosticHost || 'www.baidu.com')}:${s.diagnosticPort || 80}`;
      const dns = s.diagnosticDnsOk
        ? `<span class="good">成功 ${s.diagnosticDnsMs || 0} ms</span> → ${esc(s.diagnosticIp || '—')}`
        : '<span class="bad">解析失败</span>';
      const tcp = s.diagnosticTcpOk
        ? `<span class="good">已连接 ${s.diagnosticLatency || 0} ms</span>`
        : '<span class="bad">无法连接</span>';
      $('toolResult').innerHTML =
        `<div><b>目标</b> ${target}</div>` +
        `<div style="margin-top:5px"><b>DNS 服务器</b> ${esc(s.diagnosticDnsServer || '—')} · ${dns}</div>` +
        `<div style="margin-top:5px"><b>TCP 80</b> ${tcp}</div>` +
        `<div class="small" style="margin-top:7px">设备每 ${fmtPeriod(s.monitorSeconds || 1800)}自动采样 · ${Math.max(0, Math.round(s.diagnosticAgeSeconds || 0))} 秒前</div>`;
    }
  }
  if(s.weatherError){
    $('wSource').textContent = '设备天气：' + s.weatherError;
    $('wSource').className = 'pill warn';
  } else {
    $('wSource').textContent = 'Open-Meteo';
    $('wSource').className = 'pill';
  }

  if(!$('pSource').dataset.init){
    $('pSource').value = s.panelLocationAuto ? 'auto' : 'manual';
    $('pCityInput').value = s.panelCity || '';
    $('pLat').value = Number(s.panelLat || 39.9042).toFixed(4);
    $('pLon').value = Number(s.panelLon || 116.4074).toFixed(4);
    $('pSeconds').value = s.panelPageSeconds || 3600;
    $('pAutoRotate').checked = !!s.panelAutoRotate;
    $('pSource').dataset.init = '1';
    syncPanelForm();
  }
  buildPageButtons(panelPage);
  if(showTabActive('screen') &&
     (!previousStatus || previousStatus.panelRefreshes !== s.panelRefreshes ||
      previousStatus.panelPage !== s.panelPage || lastPreviewPage < 0)){
    refreshPanelPreview();
  }
  if(showTabActive('ai') && s.aiQuotaRevision !== lastAiRevision)
    loadAiQuota();

    if(s.weatherValid) fetchWeather();
    if(s.weatherValid && !weatherThemeFromBrowser && Number(s.weatherCode) >= 0){
      weatherCodeNow = Number(s.weatherCode);
      weatherWindNow = Number(s.weatherWind || 0);
      weatherGustNow = Number(s.weatherGust || 0);
      weatherIsDayNow = !!s.weatherIsDay;
      if(weatherMode === 'auto')
        applyWeatherTheme(pickWeatherTheme(s.weatherCode, s.weatherWind, s.weatherGust), s.weatherIsDay);
    }
    if(s.publicValid) fetchPublicIp();
    if(showTabActive('network')){
      drawLatencyChart(s);
      if(!s.scanInProgress && s.scanRevision !== lastScanRevision) scanWifi();
    }
  } finally {
    statusBusy = false;
  }
}

function fmtBytes(bytes){
  const n = Number(bytes || 0);
  if(n >= 1024 * 1024) return (n / 1024 / 1024).toFixed(2) + ' MB';
  return Math.round(n / 1024) + ' KB';
}
function usePercent(used, total){
  const t = Number(total || 0);
  return t > 0 ? Math.max(0, Math.min(100, Number(used || 0) * 100 / t)) : 0;
}
function wifiQuality(rssi){
  return rssi > -60 ? '优秀' : rssi > -70 ? '良好' : rssi > -80 ? '一般' : '较弱';
}
function showTabActive(name){
  const el = $('tab-' + name); return el && !el.hidden;
}
function fmtUptime(sec){
  sec = sec || 0;
  const d = Math.floor(sec/86400), h = Math.floor((sec%86400)/3600), m = Math.floor((sec%3600)/60);
  return d > 0 ? d + ' 天 ' + h + ' 小时' : h + ' 小时 ' + m + ' 分';
}

/* ===================== events ===================== */
async function loadEvents(){
  if(eventsBusy) return;
  eventsBusy = true;
  try{
    const list = await getJson('/api/events');
    const html = list.length ? list.map(e =>
      `<div class="ev-item"><time>${fmtAgo(e.ago)}</time><span>${esc(e.text)}</span></div>`).join('')
      : '<div class="empty">暂无事件</div>';
    $('events').innerHTML = html;
    $('dEvents').innerHTML = html;
  }catch(e){
    console.warn('events', e);
  }finally{
    eventsBusy = false;
  }
}
const fmtAgo = s => s < 60 ? s + 's' : s < 3600 ? Math.floor(s/60) + 'm' : Math.floor(s/3600) + 'h';
const esc = s => String(s == null ? '' : s).replace(/[&<>"']/g, c =>
  ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));

/* ===================== weather ===================== */
let currentLat = 39.9042, currentLon = 116.4074, currentCity = '北京';
let weatherBusy = false, airBusy = false, publicIpBusy = false;
let weatherFetchedAt = 0, airFetchedAt = 0, publicIpFetchedAt = 0;
let weatherThemeFromBrowser = false;
let weatherCodeNow = null, weatherWindNow = 0, weatherGustNow = 0;
let weatherSunrise = 0, weatherSunset = 0;
let weatherIsDayNow = true;

function locationTimeMs(iso, offsetSec){
  if(!iso) return 0;
  const normalized = /(?:Z|[+-]\d{2}:?\d{2})$/.test(iso) ? iso : iso + 'Z';
  const t = Date.parse(normalized);
  return Number.isFinite(t) ? t - (Number(offsetSec) || 0) * 1000 : 0;
}
function isDaylightNow(){
  if(!weatherSunrise || !weatherSunset || weatherSunset <= weatherSunrise) return null;
  const now = Date.now();
  if(now < weatherSunrise - 6*3600*1000 || now > weatherSunset + 12*3600*1000) return null;
  return now >= weatherSunrise && now < weatherSunset;
}
function updateDayNightTheme(){
  if(weatherMode !== 'auto' || weatherCodeNow == null) return;
  if(pickWeatherTheme(weatherCodeNow, weatherWindNow, weatherGustNow) !== 'sunny') return;
  const day = isDaylightNow();
  if(day === null) return;
  if(document.body.dataset.theme === 'sunny' && document.body.dataset.night === (day ? '0' : '1')) return;
  applyWeatherTheme('sunny', day);
}
setInterval(updateDayNightTheme, 30*1000);

const WMO = {
  0:['晴','☀️'],1:['少云','🌤️'],2:['多云','⛅'],3:['阴','☁️'],45:['雾','🌫️'],48:['霜雾','🌫️'],
  51:['毛毛雨','🌦️'],53:['小雨','🌦️'],55:['中雨','🌧️'],56:['冻毛毛雨','🌧️'],57:['冻雨','🌧️'],
  61:['小雨','🌦️'],63:['中雨','🌧️'],65:['大雨','🌧️'],66:['冻雨','🌨️'],67:['强冻雨','🌨️'],
  71:['小雪','🌨️'],73:['中雪','❄️'],75:['大雪','❄️'],77:['米雪','❄️'],
  80:['阵雨','🌦️'],81:['强阵雨','🌧️'],82:['暴雨','⛈️'],
  85:['阵雪','🌨️'],86:['强阵雪','❄️'],95:['雷阵雨','⛈️'],96:['雷雨冰雹','⛈️'],99:['强雷雨冰雹','⛈️']
};
const wmod = c => WMO[c] || ['未知','🌡️'];

async function fetchWeather(){
  if(weatherBusy || Date.now() - weatherFetchedAt < 60 * 60 * 1000) return;
  weatherBusy = true;
  weatherFetchedAt = Date.now();
  try{
    const u = `https://api.open-meteo.com/v1/forecast?latitude=${currentLat}&longitude=${currentLon}`
      + '&current=temperature_2m,relative_humidity_2m,apparent_temperature,is_day,weather_code,wind_speed_10m,wind_gusts_10m'
      + '&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max,'
      + 'sunrise,sunset,daylight_duration,uv_index_max&timezone=auto&forecast_days=7';
    const d = await (await fetch(u, {cache:'no-store'})).json();
    const c = d.current, day = d.daily;
    if(!c){ weatherThemeFromBrowser = false; return; }
    weatherCodeNow = Number(c.weather_code);
    weatherWindNow = Number(c.wind_speed_10m || 0);
    weatherGustNow = Number(c.wind_gusts_10m || 0);
    weatherIsDayNow = !!c.is_day;
    const utcOffset = Number(d.utc_offset_seconds || 0);
    weatherSunrise = locationTimeMs(day.sunrise && day.sunrise[0], utcOffset);
    weatherSunset = locationTimeMs(day.sunset && day.sunset[0], utcOffset);
    if(weatherMode === 'auto')
      applyWeatherTheme(pickWeatherTheme(c.weather_code, c.wind_speed_10m, c.wind_gusts_10m), c.is_day);
    weatherThemeFromBrowser = true;
    const [desc, icon] = wmod(c.weather_code);
    $('wIcon').textContent = icon;
    $('wTemp').textContent = Math.round(c.temperature_2m);
    $('wDesc').textContent = desc;
    $('wCity').textContent = currentCity;
    $('wTime').textContent = '观测 ' + (c.time || '').slice(11,16);
    $('wFeels').textContent = Math.round(c.apparent_temperature) + ' °C';
    $('wHumidity').textContent = Math.round(c.relative_humidity_2m) + ' %';
    $('wWind').textContent = Math.round(c.wind_speed_10m) + ' / ' + Math.round(c.wind_gusts_10m || 0) + ' km/h';
    $('wRange').textContent = Math.round(day.temperature_2m_min[0]) + ' / ' + Math.round(day.temperature_2m_max[0]) + ' °C';

    $('eSunrise').textContent = (day.sunrise[0] || '').slice(11,16);
    $('eSunset').textContent = (day.sunset[0] || '').slice(11,16);
    const dl = Math.round((day.daylight_duration[0] || 0)/60);
    $('eDaylight').textContent = Math.floor(dl/60) + 'h' + String(dl%60).padStart(2,'0') + 'm';
    $('eUv').textContent = day.uv_index_max[0] != null ? Number(day.uv_index_max[0]).toFixed(1) : '—';
    $('eRain').textContent = (day.precipitation_probability_max[0] ?? '—') + '%';

    $('forecast').innerHTML = day.time.map((t, i) => {
      const [dn, di] = wmod(day.weather_code[i]);
      const dt = new Date(t + 'T12:00:00');
      const wd = ['周日','周一','周二','周三','周四','周五','周六'][dt.getDay()];
      return `<div class="fc-day ${i===0?'today':''}">
        <div class="fc-name">${i===0?'今天':wd}</div>
        <div class="fc-date">${t.slice(5).replace('-','/')}</div>
        <div class="fc-icon">${di}</div>
        <div class="fc-temp"><b>${Math.round(day.temperature_2m_max[i])}°</b><span>${Math.round(day.temperature_2m_min[i])}°</span></div>
        <div class="fc-rain">${day.precipitation_probability_max[i] ?? 0}%</div>
      </div>`;
    }).join('');

    const advice = [];
    if((day.precipitation_probability_max[0] || 0) >= 50) advice.push('☂️ 记得带伞');
    if((day.uv_index_max[0] || 0) >= 6) advice.push('🧴 注意防晒');
    if(Math.round(c.temperature_2m) <= 5) advice.push('🧣 注意保暖');
    if(Math.round(c.wind_speed_10m) >= 30) advice.push('💨 大风天气');
    $('wAdvice').innerHTML = advice.map(a => `<span class="chip">${a}</span>`).join('');
  }catch(e){ console.warn('weather', e); weatherThemeFromBrowser = false; }
  finally{ weatherBusy = false; }
}

async function fetchAir(){
  if(airBusy || Date.now() - airFetchedAt < 60 * 60 * 1000) return;
  airBusy = true;
  airFetchedAt = Date.now();
  try{
    const u = `https://air-quality-api.open-meteo.com/v1/air-quality?latitude=${currentLat}&longitude=${currentLon}`
      + '&current=us_aqi,pm10,pm2_5,ozone&timezone=auto';
    const d = await (await fetch(u, {cache:'no-store'})).json();
    const c = d.current; if(!c) return;
    const aqi = Math.round(c.us_aqi);
    $('aAqi').textContent = aqi;
    $('aPm25').textContent = Math.round(c.pm2_5);
    $('aPm10').textContent = Math.round(c.pm10);
    $('aO3').textContent = Math.round(c.ozone);
    const level = aqi <= 50 ? '优' : aqi <= 100 ? '良' : aqi <= 150 ? '轻度污染' : aqi <= 200 ? '中度污染' : aqi <= 300 ? '重度污染' : '严重污染';
    $('eAqi').textContent = level;
    $('aqiLevel').textContent = '空气质量指数 ' + aqi + ' · ' + level;
  }catch(e){ console.warn('air', e); }
  finally{ airBusy = false; }
}

async function fetchPublicIp(){
  if(publicIpBusy || Date.now() - publicIpFetchedAt < 60 * 1000) return;
  publicIpBusy = true;
  publicIpFetchedAt = Date.now();
  try{
    const d = await getJson('/api/public-ip');
    if(!d.valid) return;
    $('pIp').textContent = d.ip || '—';
    $('pIsp').textContent = d.isp || '—';
    $('pCity').textContent = d.city || '—';
    $('pCoords').textContent = Number(d.lat).toFixed(4) + ', ' + Number(d.lon).toFixed(4);
    $('pNote').textContent = 'IP 定位结果由设备获取，' + (d.countryCode || '');
  }catch(e){}
  finally{ publicIpBusy = false; }
}

async function locateByIp(push){
  toast('正在通过 IP 定位…');
  await post('/api/panel', {source:'auto', city: $('pCityInput').value || 'IP定位',
    lat: currentLat, lon: currentLon, pageSeconds: $('pSeconds').value || 3600,
    autoRotate: $('pAutoRotate').checked ? 'on' : ''});
  $('pSource').value = 'auto'; syncPanelForm();
  setTimeout(async () => {
    const d = await getJson('/api/public-ip');
    if(d.valid){ currentLat = d.lat; currentLon = d.lon; currentCity = d.city || 'IP定位';
      weatherFetchedAt = 0; airFetchedAt = 0;
      fetchWeather(); fetchAir(); toast('已定位到 ' + currentCity); }
    else toast('定位失败，请稍后再试');
  }, 2500);
}

async function searchCity(ev){
  ev.preventDefault();
  const q = $('cityInput').value.trim();
  if(!q) return;
  toast('搜索城市…');
  try{
    const r = await (await fetch('https://geocoding-api.open-meteo.com/v1/search?name='
      + encodeURIComponent(q) + '&count=1&language=zh&format=json')).json();
    if(!r.results || !r.results.length){ toast('未找到该城市'); return; }
    const g = r.results[0];
    currentLat = g.latitude; currentLon = g.longitude;
    currentCity = g.name + (g.admin1 ? ' ' + g.admin1 : '');
    weatherFetchedAt = 0; airFetchedAt = 0;
    fetchWeather(); fetchAir();
    toast('已切换到 ' + g.name);
  }catch(e){ toast('城市搜索失败'); }
}

async function pushLocationToPanel(){
  await post('/api/panel', {source:'manual', city: currentCity.slice(0,10),
    lat: currentLat, lon: currentLon, pageSeconds: $('pSeconds').value || 3600,
    autoRotate: $('pAutoRotate').checked ? 'on' : ''});
  $('pSource').value = 'manual';
  $('pCityInput').value = currentCity.slice(0,10);
  $('pLat').value = currentLat.toFixed(4);
  $('pLon').value = currentLon.toFixed(4);
  syncPanelForm();
  toast('已同步到墨水屏');
}

/* ===================== calendar ===================== */
const SOLAR_TERMS = [[1,6,'小寒'],[1,20,'大寒'],[2,4,'立春'],[2,19,'雨水'],[3,6,'惊蛰'],[3,21,'春分'],
  [4,5,'清明'],[4,20,'谷雨'],[5,6,'立夏'],[5,21,'小满'],[6,6,'芒种'],[6,21,'夏至'],[7,7,'小暑'],
  [7,23,'大暑'],[8,8,'立秋'],[8,23,'处暑'],[9,8,'白露'],[9,23,'秋分'],[10,8,'寒露'],[10,23,'霜降'],
  [11,7,'立冬'],[11,22,'小雪'],[12,7,'大雪'],[12,22,'冬至']];

// Compact lunar table (1900-2100) identical to the firmware's.
const LUNAR_INFO = [0x04bd8,0x04ae0,0x0a570,0x054d5,0x0d260,0x0d950,0x16554,0x056a0,0x09ad0,0x055d2];
const LUNAR_MONTH = ['正月','二月','三月','四月','五月','六月','七月','八月','九月','十月','冬月','腊月'];
const LUNAR_DAY = ['初一','初二','初三','初四','初五','初六','初七','初八','初九','初十',
  '十一','十二','十三','十四','十五','十六','十七','十八','十九','二十',
  '廿一','廿二','廿三','廿四','廿五','廿六','廿七','廿八','廿九','三十'];
const FESTIVALS = {'1-1':'元旦','5-1':'劳动节','5-4':'青年节','6-1':'儿童节','7-1':'建党节',
  '8-1':'建军节','9-10':'教师节','10-1':'国庆节','3-8':'妇女节','12-25':'圣诞节'};
const LUNAR_FEST = {'1-1':'春节','1-15':'元宵节','5-5':'端午节','7-7':'七夕','8-15':'中秋节',
  '9-9':'重阳节','12-8':'腊八节','12-23':'小年'};

let calYear = new Date().getFullYear(), calMonth = new Date().getMonth();

function lunarOf(y, m, d){
  // Days from 1900-01-31 using the same proleptic formula as the firmware.
  const days = (Y,M,D) => {
    let yy = Y, mm = M;
    if(mm <= 2){ yy -= 1; mm += 12; }
    const era = Math.floor((yy >= 0 ? yy : yy - 399) / 400);
    const yoe = yy - era * 400;
    const doy = Math.floor((153 * (mm - 3) + 2) / 5) + D - 1;
    const doe = yoe * 365 + Math.floor(yoe/4) - Math.floor(yoe/100) + doy;
    return era * 146097 + doe - 719468;
  };
  let offset = days(y, m, d) - days(1900, 1, 31);
  if(offset < 0) return null;
  const leapMonthOf = yr => LUNAR_INFO[yr-1900] & 0xf;
  const leapDaysOf = yr => leapMonthOf(yr) ? ((LUNAR_INFO[yr-1900] & 0x10000) ? 30 : 29) : 0;
  const monthDaysOf = (yr, mo) => (LUNAR_INFO[yr-1900] & (0x10000 >> mo)) ? 30 : 29;
  const yearDaysOf = yr => {
    let sum = 348;
    for(let i = 0x8000; i > 0x8; i >>= 1) if(LUNAR_INFO[yr-1900] & i) sum++;
    return sum + leapDaysOf(yr);
  };
  let ly = 1900;
  while(ly < 2101 && offset >= yearDaysOf(ly)){ offset -= yearDaysOf(ly); ly++; }
  const leap = leapMonthOf(ly);
  let lm = 1, isLeap = false;
  while(lm <= 12){
    let md;
    if(leap > 0 && lm === leap + 1 && !isLeap){ isLeap = true; md = leapDaysOf(ly); lm--; }
    else md = monthDaysOf(ly, lm);
    if(offset < md) break;
    offset -= md; lm++;
    if(isLeap) isLeap = false;
  }
  return {month: lm, day: offset + 1, leap: isLeap};
}

function solarTermOf(y, m, d){
  for(const [tm, td, name] of SOLAR_TERMS){
    if(tm === m && td === d) return name;
  }
  return '';
}

function renderCalendar(){
  const today = new Date();
  const first = new Date(calYear, calMonth, 1);
  const lastDay = new Date(calYear, calMonth + 1, 0).getDate();
  $('calTitle').textContent = calYear + ' 年 ' + (calMonth + 1) + ' 月';

  const l = lunarOf(today.getFullYear(), today.getMonth()+1, today.getDate());
  const lunarText = l ? (l.leap ? '闰' : '') + LUNAR_MONTH[l.month-1] + LUNAR_DAY[l.day-1] : '';
  const term = solarTermOf(today.getFullYear(), today.getMonth()+1, today.getDate());
  const fest = FESTIVALS[(today.getMonth()+1) + '-' + today.getDate()] || '';
  $('calToday').innerHTML = `<b>${today.getFullYear()} 年 ${today.getMonth()+1} 月 ${today.getDate()} 日</b>
    <span class="small">${['周日','周一','周二','周三','周四','周五','周六'][today.getDay()]}
    · 农历 ${lunarText} ${term ? '· ' + term : ''} ${fest ? '· ' + fest : ''}</span>`;
  $('calSummary').textContent = term ? '今天是节气：' + term : '农历、节气与传统节日已载入';

  const startWd = first.getDay();
  let html = '';
  for(let i = 0; i < startWd; i++) html += '<div class="cal-day empty"></div>';
  for(let d = 1; d <= lastDay; d++){
    const dt = new Date(calYear, calMonth, d);
    const wd = dt.getDay();
    const lm = lunarOf(calYear, calMonth + 1, d);
    const lunarDay = lm ? (lm.day === 1 ? (lm.leap?'闰':'') + LUNAR_MONTH[lm.month-1] : LUNAR_DAY[lm.day-1]) : '';
    const st = solarTermOf(calYear, calMonth + 1, d);
    const lf = lm && !lm.leap ? LUNAR_FEST[lm.month + '-' + lm.day] : '';
    const sf = FESTIVALS[(calMonth+1) + '-' + d];
    const ev = lf || sf || st || '';
    let cls = 'cal-day';
    if(dt.toDateString() === today.toDateString()) cls += ' today';
    if(lf || sf === '国庆节' || sf === '元旦' || sf === '劳动节' || sf === '春节') cls += ' is-holiday';
    else if(st) cls += ' is-term';
    else if(lf) cls += ' is-festival';
    html += `<div class="${cls}">
      <div class="dn">${d}</div>
      <div class="lunar">${lunarDay}</div>
      <div class="ev">${esc(ev)}</div>
    </div>`;
  }
  $('calDays').innerHTML = html;

  $('calDetail').innerHTML = `
    <div class="k">公历</div><div class="v">${today.getFullYear()}-${String(today.getMonth()+1).padStart(2,'0')}-${String(today.getDate()).padStart(2,'0')}</div>
    <div class="k">星期</div><div class="v">${['周日','周一','周二','周三','周四','周五','周六'][today.getDay()]}</div>
    <div class="k">农历</div><div class="v">${lunarText || '—'}</div>
    <div class="k">节气</div><div class="v">${term || '—'}</div>
    <div class="k">节日</div><div class="v">${fest || '—'}</div>`;
}
function shiftMonth(delta){ calMonth += delta; if(calMonth < 0){ calMonth = 11; calYear--; } else if(calMonth > 11){ calMonth = 0; calYear++; } renderCalendar(); }
function calGoToday(){ const t = new Date(); calYear = t.getFullYear(); calMonth = t.getMonth(); renderCalendar(); }

// Firmware-authoritative calendar endpoint. This replaces the earlier
// browser-only implementation that accidentally shipped only ten lunar years.
async function renderCalendar(){
  const title = $('calTitle');
  if(title) title.textContent = calYear + ' 年 ' + (calMonth + 1) + ' 月';
  $('calDays').innerHTML = '<div class="empty">正在读取固件日历…</div>';
  try {
    const data = await getJson('/api/calendar?year=' + calYear + '&month=' + (calMonth + 1));
    const today = new Date();
    const isCurrentMonth = today.getFullYear() === calYear && today.getMonth() === calMonth;
    const todayItem = isCurrentMonth ? data.items[today.getDate() - 1] : null;

    if(todayItem){
      const lunar = (todayItem.leap ? '闰' : '') + todayItem.lunarMonth + todayItem.lunarDay;
      const labels = [todayItem.weekday, '农历 ' + lunar,
        todayItem.solarTerm, todayItem.festival,
        todayItem.statutory ? (todayItem.workday ? '调休补班 · ' : '法定假日 · ') + todayItem.statutory : '']
        .filter(Boolean);
      $('calToday').innerHTML = `<b>${calYear} 年 ${calMonth+1} 月 ${today.getDate()} 日</b>
        <span class="small">${esc(labels.join(' · '))}</span>`;
    } else {
      $('calToday').innerHTML = `<b>${calYear} 年 ${calMonth+1} 月</b>
        <span class="small">当前浏览月份 · 点击“今天”返回</span>`;
    }
    $('calSummary').textContent = data.holidayDataAvailable
      ? '农历、24 节气、法定假日与调休补班由设备统一计算'
      : '该年份超出内置法定假日表范围（2004–2026），仍显示农历和节气';

    let html = '';
    for(let i = 0; i < data.firstWeekday; i++) html += '<div class="cal-day empty"></div>';
    data.items.forEach(item => {
      const lunarText = item.lunarDay === '初一'
        ? (item.leap ? '闰' : '') + item.lunarMonth : item.lunarDay;
      const event = item.statutory
        ? (item.workday ? '补班 · ' : '') + item.statutory
        : (item.festival || item.solarTerm || '');
      let cls = 'cal-day';
      if(isCurrentMonth && item.day === today.getDate()) cls += ' today';
      if(item.holiday) cls += ' is-holiday';
      else if(item.workday) cls += ' is-makeup';
      else if(item.solarTerm) cls += ' is-term';
      else if(item.festival) cls += ' is-festival';
      const titleText = [
        `${calYear}-${String(calMonth+1).padStart(2,'0')}-${String(item.day).padStart(2,'0')}`,
        `${item.leap ? '闰' : ''}${item.lunarMonth}${item.lunarDay}`,
        item.solarTerm ? '节气：' + item.solarTerm : '',
        item.festival ? '节日：' + item.festival : '',
        item.statutory ? (item.workday ? '调休补班：' : '法定假日：') + item.statutory : ''
      ].filter(Boolean).join('\n');
      html += `<div class="${cls}" title="${esc(titleText)}">
        <div class="dn">${item.day}</div><div class="lunar">${esc(lunarText)}</div>
        <div class="ev">${esc(event)}</div></div>`;
    });
    $('calDays').innerHTML = html;

    const detail = todayItem || data.items[0] || {};
    $('calDetail').innerHTML = `
      <div class="k">公历</div><div class="v">${calYear}-${String(calMonth+1).padStart(2,'0')}-${String(detail.day || 1).padStart(2,'0')}</div>
      <div class="k">星期</div><div class="v">${esc(detail.weekday || '—')}</div>
      <div class="k">农历</div><div class="v">${esc((detail.leap ? '闰' : '') + (detail.lunarMonth || '') + (detail.lunarDay || '')) || '—'}</div>
      <div class="k">节气</div><div class="v">${esc(detail.solarTerm || '—')}</div>
      <div class="k">传统节日</div><div class="v">${esc(detail.festival || '—')}</div>
      <div class="k">法定/调休</div><div class="v">${esc(detail.statutory ? (detail.workday ? '调休补班 · ' : '法定假日 · ') + detail.statutory : '—')}</div>`;
    const monthEvents = data.items.flatMap(item => {
      const entries = [];
      if(item.statutory) entries.push({
        day:item.day,
        text:(item.workday ? '补班 · ' : '假日 · ') + item.statutory,
        kind:item.workday ? 'warn' : 'bad'
      });
      if(item.festival) entries.push({day:item.day,text:'节日 · ' + item.festival,kind:'good'});
      if(item.solarTerm) entries.push({day:item.day,text:'节气 · ' + item.solarTerm,kind:'good'});
      return entries;
    });
    $('calMonthEvents').innerHTML = monthEvents.length
      ? monthEvents.map(e => `<span class="chip ${e.kind}">${e.day} 日 · ${esc(e.text)}</span>`).join('')
      : '<span class="chip">本月没有节日、节气或调休记录</span>';
    const stats = {
      terms:data.items.filter(item => item.solarTerm).length,
      festivals:data.items.filter(item => item.festival).length,
      holidays:data.items.filter(item => item.holiday).length,
      makeup:data.items.filter(item => item.workday).length
    };
    $('calStats').innerHTML = `
      <div class="cal-stat"><b>${stats.terms}</b><span>节气</span></div>
      <div class="cal-stat"><b>${stats.festivals}</b><span>传统节日</span></div>
      <div class="cal-stat"><b>${stats.holidays}</b><span>法定假日</span></div>
      <div class="cal-stat"><b>${stats.makeup}</b><span>调休补班</span></div>`;
    const next = data.items.find(item => {
      const hasEvent = item.statutory || item.festival || item.solarTerm;
      return hasEvent && (!isCurrentMonth || item.day >= today.getDate());
    });
    $('calNext').textContent = next
      ? `接下来：${next.day} 日 · ${next.solarTerm || next.festival || next.statutory}`
      : '本月后续没有节日、节气或调休记录';
  } catch(e) {
    $('calDays').innerHTML = '<div class="empty">日历读取失败：' + esc(e.message) + '</div>';
  }
}

/* ===================== network ===================== */
let scanBusy = false;
let lastScanRevision = -1;
async function scanWifi(){
  if(scanBusy) return;
  scanBusy = true;
  $('scanState').textContent = '扫描中…';
  try{
    const nets = await getJson('/api/scan');
    lastScanRevision = last ? last.scanRevision : lastScanRevision;
    $('scanState').textContent = nets.length + ' 个网络';
    $('networks').innerHTML = nets.length ? nets.sort((a,b)=>b.rssi-a.rssi).map(n => `
      <tr><td><div class="net-name">${esc(n.ssid || '(隐藏)')}</div>
      <div class="sub">${esc(n.bssid)}</div></td>
      <td>${n.rssi} dBm</td><td>${n.channel}</td>
      <td>${n.open ? '<span class="warn">开放</span>' : '加密'}</td>
      <td><button class="btn ghost sm" onclick="useNet('${esc(n.ssid).replace(/'/g,'')}')">使用</button></td></tr>`).join('')
      : '<tr><td colspan="5" class="empty">未发现网络</td></tr>';
    drawChannelBars(nets);
  }catch(e){ $('scanState').textContent = '扫描失败：' + e.message; }
  finally{ scanBusy = false; }
}
function fmtPeriod(sec){
  const s = Math.max(1, Number(sec) || 0);
  if(s >= 3600 && s % 3600 === 0) return (s / 3600) + ' 小时';
  if(s >= 60 && s % 60 === 0) return (s / 60) + ' 分钟';
  return s + ' 秒';
}
// Sampling and page refresh are deliberately decoupled: a battery build can
// sample every 30 minutes while an open dashboard still updates once a minute.
function pollIntervalSeconds(){
  const sampled = Math.max(10, Number(last?.monitorSeconds || 1800));
  return Math.max(10, Math.min(60, sampled));
}
function setMonitorPreset(seconds){
  $('monitorSeconds').value = seconds;
  const sel = $('monitorPreset');
  if(sel) sel.value = String(seconds);
}
async function saveMonitorInterval(ev){
  ev.preventDefault();
  const seconds = Number($('monitorSeconds').value || 10);
  if(seconds < 10 || seconds > 86400){
    toast('全局刷新周期必须在 10–86400 秒之间（最长 24 小时）');
    return;
  }
  try{
    const r = await post('/api/monitor', {seconds});
    $('monitorSeconds').value = r.monitorSeconds;
    $('monitorBadge').textContent = fmtPeriod(r.monitorSeconds);
    setMonitorPreset(Number(r.monitorSeconds));
    clearTimeout(pollingTimer);
    pollingTimer = setTimeout(pollMonitorData, pollIntervalSeconds() * 1000);
    toast('全局刷新周期已应用');
  }catch(e){
    toast('保存全局刷新周期失败：' + e.message);
  }
}
function useNet(ssid){ $('ssidInput').value = ssid; showTab('settings'); toast('已填入 SSID'); }
function syncPower(s){
  if(!$('powerEnabled')) return;
  if(document.activeElement !== $('powerLightMinutes'))
    $('powerLightMinutes').value = Math.max(1, Math.round((s.powerLightIdleSeconds || 600) / 60));
  if(document.activeElement !== $('powerDeepMinutes'))
    $('powerDeepMinutes').value = Math.max(2, Math.round((s.powerDeepIdleSeconds || 1800) / 60));
  $('powerEnabled').value = s.powerEnabled ? '1' : '0';
  $('powerBadge').textContent = s.powerEnabled
    ? ((s.powerStage || '常在线') + ' · ' + fmtPeriod(s.powerIntervalSeconds || 10800) + '刷新')
    : '关闭';
}
async function savePower(ev){
  ev.preventDefault();
  const enabled = $('powerEnabled').value === '1';
  const lightIdleMinutes = Number($('powerLightMinutes').value || 10);
  const deepIdleMinutes = Number($('powerDeepMinutes').value || 30);
  if(lightIdleMinutes < 1 || lightIdleMinutes > 720 ||
     deepIdleMinutes < 2 || deepIdleMinutes > 2880){
    toast('浅睡 1–720 分钟，深睡 2–2880 分钟');
    return;
  }
  if(deepIdleMinutes <= lightIdleMinutes){
    toast('深睡阈值必须大于浅睡阈值');
    return;
  }
  try{
    const r = await post('/api/power', {enabled: enabled ? '1' : '0',
      lightIdleSeconds: lightIdleMinutes * 60, deepIdleSeconds: deepIdleMinutes * 60});
    $('powerBadge').textContent = r.enabled
      ? ('常在线 · ' + fmtPeriod(r.intervalSeconds) + '刷新')
      : '关闭';
    if($('monitorSeconds')) $('monitorSeconds').value = r.monitorSeconds;
    if($('monitorBadge')) $('monitorBadge').textContent = fmtPeriod(r.monitorSeconds);
    toast(enabled ? '低功耗已启用' : '低功耗已关闭');
  }catch(e){
    toast('保存低功耗设置失败：' + e.message);
  }
}
function drawChannelBars(nets){
  const counts = {};
  nets.forEach(n => { counts[n.channel] = (counts[n.channel] || 0) + 1; });
  const max = Math.max(1, ...Object.values(counts));
  let html = '';
  for(let ch = 1; ch <= 13; ch++){
    const c = counts[ch] || 0;
    html += `<div class="chan"><div class="bar" style="height:${c ? 12 + 88*c/max : 3}%"></div>
      <div class="cn">${ch}</div><div class="cc">${c}</div></div>`;
  }
  $('channelBars').innerHTML = html;
}
async function runTool(ev){
  ev.preventDefault();
  const host = $('toolHost').value.trim(), port = $('toolPort').value || 80;
  $('toolResult').textContent = '测试中…';
  try{
    const r = await getJson('/api/tool?host=' + encodeURIComponent(host) + '&port=' + encodeURIComponent(port));
    $('toolResult').innerHTML = `DNS ${r.dnsOk ? '<span class="good">成功</span> (' + r.dnsMs + ' ms) → ' + esc(r.ip) : '<span class="bad">失败</span>'}
      <br>TCP ${r.tcpOk ? '<span class="good">已连接</span> ' + r.latency + ' ms' : '<span class="bad">无法连接</span>'}`;
  }catch(e){ $('toolResult').innerHTML = '<span class="bad">测试失败</span>'; }
}

function drawLatencyChart(s){
  const cv = $('latencyChart'); if(!cv || !s) return;
  const dpr = window.devicePixelRatio || 1;
  const w = cv.clientWidth, h = cv.clientHeight;
  cv.width = w * dpr; cv.height = h * dpr;
  const ctx = cv.getContext('2d'); ctx.scale(dpr, dpr); ctx.clearRect(0, 0, w, h);
  const lat = s.latencyHistory || [], gw = s.gatewayHistory || [];
  const all = lat.concat(gw).filter(v => v >= 0);
  const max = Math.max(50, ...all) * 1.15;
  const pad = {l: 34, r: 8, t: 10, b: 20};
  const css = getComputedStyle(document.body);
  const ac = css.getPropertyValue('--ac').trim() || '#4C8DFF';
  const a2 = css.getPropertyValue('--a2').trim() || '#7FD1FF';
  ctx.strokeStyle = css.getPropertyValue('--sb').trim(); ctx.lineWidth = 1;
  ctx.font = '10px system-ui';
  ctx.fillStyle = css.getPropertyValue('--t2').trim();
  for(let i = 0; i <= 4; i++){
    const y = pad.t + (h - pad.t - pad.b) * i / 4;
    ctx.beginPath(); ctx.moveTo(pad.l, y); ctx.lineTo(w - pad.r, y); ctx.stroke();
    ctx.fillText(Math.round(max * (1 - i/4)) + 'ms', 2, y + 3);
  }
  const draw = (arr, color) => {
    ctx.strokeStyle = color; ctx.lineWidth = 2; ctx.beginPath();
    let started = false;
    arr.forEach((v, i) => {
      if(v < 0) { started = false; return; }
      const x = pad.l + (w - pad.l - pad.r) * (arr.length > 1 ? i/(arr.length-1) : 0);
      const y = pad.t + (h - pad.t - pad.b) * (1 - v/max);
      if(!started){ ctx.moveTo(x, y); started = true; } else ctx.lineTo(x, y);
    });
    ctx.stroke();
  };
  draw(gw, a2); draw(lat, ac);
}

/* ===================== screen ===================== */
async function refreshPanelPreview(){
  if(previewBusy || !$('scrCanvas')) return;
  previewBusy = true;
  const controller = new AbortController();
  const timeout = setTimeout(() => controller.abort(), 7000);
  try{
    const r = await fetchDevice('/api/panel/frame', {cache:'no-store', signal:controller.signal});
    if(!r.ok) throw new Error('HTTP ' + r.status);
    const framePage = Number(r.headers.get('X-Yuanxi-Page'));
    const frameRevision = Number(r.headers.get('X-Yuanxi-Refreshes'));
    const bytes = new Uint8Array(await r.arrayBuffer());
    if(bytes.length < 24 || String.fromCharCode(...bytes.slice(0,4)) !== 'NSR1')
      throw new Error('bad frame');
    const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
    const w = view.getUint16(4, true);
    const h = view.getUint16(6, true);
    const encodedLength = view.getUint32(16, true);
    if(w !== 400 || h !== 300 || bytes.length < 24 + encodedLength)
      throw new Error('bad frame size');

    const canvas = $('scrCanvas');
    canvas.width = w; canvas.height = h;
    const ctx = canvas.getContext('2d', {alpha:false});
    const image = ctx.createImageData(w, h);
    const palette = [[246,244,236],[24,25,24],[191,52,43],[218,154,12]];
    let pixel = 0;
    for(let i=0; i<encodedLength && pixel<w*h; i++){
      const packet = bytes[24+i];
      const run = (packet & 63) + 1;
      const rgb = palette[packet >> 6];
      for(let n=0; n<run && pixel<w*h; n++, pixel++){
        const p = pixel * 4;
        image.data[p] = rgb[0]; image.data[p+1] = rgb[1];
        image.data[p+2] = rgb[2]; image.data[p+3] = 255;
      }
    }
    ctx.imageSmoothingEnabled = false;
    ctx.putImageData(image, 0, 0);
    lastPreviewRefresh = last ? last.panelRefreshes : -1;
    lastPreviewPage = last ? last.panelPage : -1;
    $('scrBadge').textContent = Number.isFinite(framePage)
      ? `${PAGE_NAMES[framePage] || '当前页'} · 第 ${frameRevision || 0} 次刷新`
      : '设备显存';
  }catch(e){
    $('scrBadge').textContent = '帧读取失败';
  }finally{
    clearTimeout(timeout);
    previewBusy = false;
  }
}
function buildPageButtons(current){
  const grid = $('pageGrid'); if(!grid) return;
  if(grid.dataset.ready !== '1'){
    grid.innerHTML = PAGE_GROUPS.map(group => `
      <section class="page-group">
        <div class="page-group-head">
          <span class="page-group-title">${group.name}</span>
          <span class="page-group-meta">${group.pages.length} 页 · 组内切换</span>
        </div>
        <div class="page-grid">${group.pages.map(i =>
          `<button class="page-btn" data-p="${i}" onclick="switchPage(${i})">${PAGE_NAMES[i]}</button>`
        ).join('')}</div>
      </section>`).join('');
    grid.dataset.ready = '1';
  }
  grid.querySelectorAll('.page-btn').forEach(b =>
    b.classList.toggle('active', Number(b.dataset.p) === current));
}
function switchPage(i){
  toast('正在刷新墨水屏…');
  $('scrBadge').textContent = '已选择 ' + PAGE_NAMES[i] + '，等待合并请求…';
  pendingPanelPage = i;
  clearTimeout(panelPageTimer);
  panelPageTimer = setTimeout(flushPanelPage, 450);
}
async function flushPanelPage(){
  if(panelPageSending || pendingPanelPage < 0) return;
  const page = pendingPanelPage;
  pendingPanelPage = -1;
  panelPageSending = true;
  try{
    await post('/api/page', {page});
    toast('已提交：' + PAGE_NAMES[page]);
    $('scrBadge').textContent = '墨水屏正在刷新 ' + PAGE_NAMES[page];
  }
  catch(e){ toast('切换失败'); }
  finally{
    panelPageSending = false;
    if(pendingPanelPage >= 0) setTimeout(flushPanelPage, 150);
  }
}
async function refreshPanel(){
  if(panelControlBusy) return toast('屏幕正在执行另一个操作');
  panelControlBusy = true;
  toast('正在刷新…');
  try{
    await post('/api/refresh', {});
    toast('刷新请求已排队');
  }catch(e){
    toast('刷新失败');
  }finally{
    panelControlBusy = false;
  }
}
async function panelTest(pattern){
  if(panelControlBusy) return toast('屏幕正在执行另一个操作');
  panelControlBusy = true;
  const names = {1:'全白',2:'全黑',3:'全红',4:'四色测试',5:'全黄'};
  toast('正在刷写' + names[pattern]);
  try{
    await post('/api/panel/test', {pattern});
    toast(names[pattern] + '测试已排队');
  }catch(e){
    toast('测试请求失败');
  }finally{
    panelControlBusy = false;
  }
}

function renderAiQuota(data){
  const cfg = data.config || {};
  const state = data.state || {};
  $('aiEnabled').checked = !!cfg.enabled;
  $('aiBase').value = cfg.apiBase || 'https://api.deepseek.com';
  $('aiKey').value = '';
  $('aiKey').placeholder = cfg.hasKey
    ? '已保存 Key；留空表示不修改'
    : '填写 DeepSeek API Key';

  const currency = state.currency || 'CNY';
  const money = value => Number(value || 0).toFixed(2) + ' ' + currency;
  $('aiBalance').textContent = state.valid ? money(state.totalBalance) : '—';
  $('aiGranted').textContent = state.valid ? money(state.grantedBalance) : '—';
  $('aiToppedUp').textContent = state.valid ? money(state.toppedUpBalance) : '—';
  $('aiUpdated').textContent = state.updatedAt || '—';
  $('aiStatusDetail').textContent = state.busy ? '正在刷新'
    : !cfg.enabled ? '未启用'
    : state.valid ? (state.available ? '余额可用' : '余额不足')
    : (state.error || '尚未获取');
  $('aiCompositionBar').style.width = state.valid && state.totalBalance > 0
    ? Math.max(0, Math.min(100, state.toppedUpBalance * 100 / state.totalBalance)).toFixed(1) + '%'
    : '0%';
  const grantedShare = state.valid && state.totalBalance > 0
    ? Math.max(0, Math.min(100, state.grantedBalance * 100 / state.totalBalance)) : 0;
  const topUpShare = state.valid && state.totalBalance > 0
    ? Math.max(0, Math.min(100, state.toppedUpBalance * 100 / state.totalBalance)) : 0;
  $('aiGrantedShare').textContent = state.valid ? grantedShare.toFixed(0) + '%' : '—';
  $('aiTopUpShare').textContent = state.valid ? topUpShare.toFixed(0) + '%' : '—';
  $('aiBadge').textContent = state.busy ? '刷新中'
    : !cfg.enabled ? '未启用'
    : state.valid ? (state.available ? '账户可用' : '余额不足')
    : '未获取';
  $('aiBadge').className = 'pill ' + (
    !cfg.enabled ? '' : state.valid && state.available ? 'ok' :
    state.error ? 'warn' : ''
  );
  $('aiError').textContent = state.error || '';
  lastAiRevision = Number(state.revision || 0);
}

async function loadAiQuota(){
  if(aiBusy) return;
  aiBusy = true;
  try{
    renderAiQuota(await getJson('/api/ai/quota'));
  }catch(e){
    $('aiBadge').textContent = '读取失败';
    $('aiError').textContent = e.message;
  }finally{
    aiBusy = false;
  }
}

async function saveAiQuota(ev){
  ev.preventDefault();
  const params = {
    apiBase:$('aiBase').value.trim(),
    apiKey:$('aiKey').value.trim()
  };
  if($('aiEnabled').checked) params.enabled = '1';
  try{
    renderAiQuota(await post('/api/ai/config', params));
    toast('DeepSeek 额度设置已保存');
  }catch(e){
    toast('保存失败：' + e.message);
  }
}

async function refreshAiQuota(){
  try{
    await post('/api/ai/refresh', {});
    $('aiBadge').textContent = '刷新请求已排队';
    toast('正在查询 DeepSeek 余额');
  }catch(e){
    toast('余额刷新失败');
  }
}

async function clearAiKey(){
  if(!confirm('确定清除设备中保存的 DeepSeek API Key？')) return;
  const params = {
    apiBase:$('aiBase').value.trim() || 'https://api.deepseek.com',
    apiKey:'',
    clearKey:'1'
  };
  if($('aiEnabled').checked) params.enabled = '1';
  try{
    renderAiQuota(await post('/api/ai/config', params));
    toast('DeepSeek API Key 已清除');
  }catch(e){
    toast('清除失败：' + e.message);
  }
}

async function openAiQuotaPage(){
  try{
    await post('/api/page', {page:13});
    toast('DeepSeek 余额页已提交到墨水屏');
  }catch(e){
    toast('切换页面失败');
  }
}

function syncPanelForm(){
  const auto = $('pSource').value === 'auto';
  $('pCityInput').disabled = auto;
  $('pLat').disabled = auto;
  $('pLon').disabled = auto;
}
function setDwell(seconds){
  $('pSeconds').value = seconds;
  toast(`每页停留已设为 ${seconds >= 3600 ? seconds/3600 + ' 小时' : seconds/60 + ' 分钟'}`);
}
async function savePanelSettings(ev){
  ev.preventDefault();
  const src = $('pSource').value;
  const params = {
    source: src,
    city: $('pCityInput').value.trim(),
    lat: $('pLat').value || 39.9042,
    lon: $('pLon').value || 116.4074,
    pageSeconds: $('pSeconds').value || 3600
  };
  if($('pAutoRotate').checked) params.autoRotate = 'on';
  try{ await post('/api/panel', params); toast('屏幕设置已保存'); }
  catch(e){ toast('保存失败'); }
}

/* ===================== music ===================== */
let stations = [], stationIndex = 0;
const FALLBACK_STATIONS = [
  {name:'怀集音乐之声',url_resolved:'https://lhttp.qingting.fm/live/4804/64k.mp3',tags:'music',bitrate:64},
  {name:'两广之声音乐台',url_resolved:'https://lhttp.qtfm.cn/live/20500149/64k.mp3',tags:'music,oldies',bitrate:64},
  {name:'经典音乐台',url_resolved:'https://lhttp-hw.qtfm.cn/live/5022107/64k.mp3',tags:'classical',bitrate:64}
];
async function loadStations(query){
  stations = FALLBACK_STATIONS.slice();
  stationIndex = 0;
  renderStations();
  $('mStatus').textContent = '备用电台已就绪，正在更新在线目录…';
  try{
    const q = query ? encodeURIComponent(query) : '';
    const u = `https://de1.api.radio-browser.info/json/stations/search?countrycode=CN&limit=30`
      + (q ? `&name=${q}` : `&order=clickcount&reverse=true`) + '&hidebroken=true';
    const r = await (await fetch(u, {cache:'no-store', signal:AbortSignal.timeout(8000)})).json();
    stations = r.filter(s => s.url_resolved);
    stationIndex = 0;
    renderStations();
  }catch(e){
    stations = FALLBACK_STATIONS.slice();
    stationIndex = 0;
    renderStations();
    $('mStatus').textContent = '在线目录不可用，使用内置备用电台';
  }
}
function renderStations(){
  $('mList').innerHTML = stations.length ? stations.map((s, i) =>
    `<button class="page-btn" style="text-align:left" onclick="playStation(${i})">
      <b>${esc(s.name)}</b><div class="sub">${esc(s.tags || s.country || '')}</div></button>`).join('')
    : '<div class="empty">没有找到电台</div>';
  if(stations.length) playStation(0, true);
}
function playStation(i, silent){
  if(!stations.length) return;
  stationIndex = (i + stations.length) % stations.length;
  const s = stations[stationIndex];
  $('mAudio').src = s.url_resolved;
  $('mTitle').textContent = s.name;
  $('mMeta').textContent = (s.tags || '') + (s.bitrate ? ' · ' + s.bitrate + ' kbps' : '');
  $('mStatus').textContent = silent ? '已选择' : '播放中';
}
function changeStation(d){ playStation(stationIndex + d); }
function searchStation(ev){ ev.preventDefault(); loadStations($('mSearch').value.trim()); }
async function pushStationToPanel(){
  if(!stations.length) return toast('请先选择电台');
  const s = stations[stationIndex];
  try{
    await post('/api/media', {title:s.name || '音乐电台', artist:s.tags || 'Radio Browser',
      lyrics:'当前内容正在浏览器中播放\n歌词页可在网易云点歌后推送'});
    toast('当前电台已推送到墨水屏');
  }catch(e){ toast('推送失败'); }
}

let neteaseApiBase = '';
let currentNeteaseSong = {id:'', title:'', artists:''};
let currentLyricPage = 0;
let lyricsRequestSeq = 0;
let lyricsSongId = '';
let lyricsPushedToPanel = false;
let lyricsPushedSongId = '';
let lyricNavigationBusy = false;
let pendingLyricDelta = 0;
let neteaseSearchSeq = 0;
const LYRICS_PER_PAGE = 20;
const LYRICS_PER_COLUMN = 10;

function loadNeteaseProxy(){
  try{ neteaseApiBase = (localStorage.getItem('yuanxi-netease-proxy') || '').replace(/\/+$/, ''); }catch(e){}
  const el = $('nProxy'), state = $('nProxyState');
  if(el){ el.value = ''; el.type = 'password'; }
  if(state) state.textContent = neteaseApiBase ? '已保存代理（已隐藏）' : '未配置代理';
}
function saveNeteaseProxy(){
  const el = $('nProxy'), state = $('nProxyState');
  const value = (el ? el.value : '').trim().replace(/\/+$/, '');
  if(!value){ toast('请输入代理地址，或点击清除'); return; }
  if(!/^https?:\/\//i.test(value)){
    toast('代理地址需以 http:// 或 https:// 开头');
    return;
  }
  neteaseApiBase = value;
  try{ localStorage.setItem('yuanxi-netease-proxy', value); }catch(e){}
  if(el){ el.value = ''; el.type = 'password'; }
  if(state) state.textContent = '已保存代理（已隐藏）';
  toast('网易云代理已保存，地址已隐藏');
}
function editNeteaseProxy(){
  const el = $('nProxy'), state = $('nProxyState');
  if(!el) return;
  el.type = 'text';
  el.value = neteaseApiBase;
  if(state) state.textContent = neteaseApiBase ? '编辑中，仅本机显示' : '未配置代理';
  el.focus();
}
function clearNeteaseProxy(){
  neteaseApiBase = '';
  try{ localStorage.removeItem('yuanxi-netease-proxy'); }catch(e){}
  const el = $('nProxy'), state = $('nProxyState');
  if(el){ el.value = ''; el.type = 'password'; }
  if(state) state.textContent = '未配置代理';
  toast('网易云代理已清除');
}
function parseNeteaseSongId(value){
  const text = String(value || '').trim();
  const linked = text.match(/(?:[?&]id=|\/song\/)(\d+)/);
  const direct = text.match(/^\s*(\d+)\s*$/);
  return linked ? linked[1] : (direct ? direct[1] : '');
}
function normalizeLyricsText(payload){
  let text = String(payload || '').trim();
  if(!text) return '';
  if(text[0] === '{' || text[0] === '['){
    try{
      const data = JSON.parse(text);
      text = data.lyric || data.lrc?.lyric || data.data?.lyric || data.result?.lyric || data.result?.lrc?.lyric || '';
    }catch(e){}
  }
  return text.replace(/\r/g,'')
    .replace(/^\s*\[(?:ti|ar|al|by|offset|re|ve|length):[^\]]*\]\s*$/gim,'')
    .replace(/\[(?:\d{1,3}):\d{2}(?:[.:]\d{1,3})?\]/g,'')
    .split('\n').map(line => line.trim()).filter((line, i, all) => line || (i > 0 && all[i-1]))
    .join('\n').trim();
}
function renderNeteaseResults(songs){
  const box = $('nResults');
  box.innerHTML = songs.length ? '' : '<div class="empty">没有找到歌曲</div>';
  songs.forEach(song => {
    const artists = (song.artists || []).map(a => a.name).filter(Boolean).join(' / ');
    const button = document.createElement('button');
    button.className = 'page-btn';
    button.type = 'button';
    button.style.textAlign = 'left';
    button.dataset.songId = String(song.id || '');
    if(currentNeteaseSong.id === String(song.id || '')) button.classList.add('active');
    button.innerHTML = `<b>${esc(song.name || '未命名歌曲')}</b><div class="sub">${esc(
      [artists, song.album?.name, 'ID ' + song.id].filter(Boolean).join(' · '))}</div>`;
    button.onclick = () => selectNeteaseSong(song);
    box.appendChild(button);
  });
}
async function openNeteaseSearch(ev){
  ev.preventDefault();
  const q = $('nQuery').value.trim();
  if(!q) return;
  if(!neteaseApiBase){
    $('nResults').innerHTML = '<div class="empty">未配置网易云搜索代理，已打开官方搜索页</div>';
    $('nStatus').textContent = '请先在“网易云搜索代理”中填写自建代理地址';
    window.open('https://music.163.com/#/search/m/?s=' + encodeURIComponent(q), '_blank');
    return;
  }
  const requestSeq = ++neteaseSearchSeq;
  $('nResults').innerHTML = '<div class="empty">正在快速搜索…</div>';
  try{
    const url = neteaseApiBase + '/search?keywords=' + encodeURIComponent(q);
    const r = await fetch(url, {cache:'no-store', signal:AbortSignal.timeout(8000)});
    if(!r.ok) throw new Error('HTTP ' + r.status);
    const d = await r.json();
    if(requestSeq !== neteaseSearchSeq) return;
    const songs = d.result?.songs || d.songs || [];
    renderNeteaseResults(songs);
    $('nStatus').textContent = songs.length ? '快速搜索完成，点击歌曲载入官方播放器' : '没有搜索结果';
  }catch(e){
    if(requestSeq !== neteaseSearchSeq) return;
    $('nResults').innerHTML = '<div class="empty">快速搜索服务不可用，已打开网易云官方页面</div>';
    window.open('https://music.163.com/#/search/m/?s=' + encodeURIComponent(q), '_blank');
  }
}
function selectNeteaseSong(song){
  currentNeteaseSong = {
    id:String(song.id || ''),
    title:song.name || '',
    artists:(song.artists || []).map(a => a.name).filter(Boolean).join(' / ')
  };
  $('nSongId').value = currentNeteaseSong.id;
  document.querySelectorAll('#nResults .page-btn').forEach(button =>
    button.classList.toggle('active', button.dataset.songId === currentNeteaseSong.id));
  loadNeteasePlayer();
}
function loadNeteasePlayer(ev){
  if(ev) ev.preventDefault();
  const id = parseNeteaseSongId($('nSongId').value);
  if(!id){ toast('请输入歌曲 ID 或网易云歌曲链接'); return; }
  if(currentNeteaseSong.id !== id){
    currentNeteaseSong = {id, title:'网易云歌曲 ' + id, artists:''};
  }
  $('nPlayer').src = 'https://music.163.com/outchain/player?type=2&id=' + id + '&auto=1&height=66';
  $('nPlayer').hidden = false;
  $('nPlayerPlaceholder').hidden = true;
  $('nStatus').textContent = '已载入歌曲 ' + id + '，播放由网易云官方播放器完成。';
  fetchLyrics(id);
}
async function fetchLyrics(id){
  const requestSeq = ++lyricsRequestSeq;
  lyricsSongId = '';
  lyricsPushedToPanel = false;
  lyricsPushedSongId = '';
  $('lInput').value = '';
  $('lView').innerHTML = '<div class="empty">正在获取歌词…</div>';
  $('lStatus').textContent = '获取歌词中…';
  const candidates = [];
  if(neteaseApiBase) candidates.push(neteaseApiBase + '/lyric?id=' + encodeURIComponent(id));
  candidates.push('https://api.injahow.cn/meting/?server=netease&type=lrc&id=' + encodeURIComponent(id) + '&r=' + Date.now());
  for(const url of candidates){
    try{
      const r = await fetch(url, {cache:'no-store', signal:AbortSignal.timeout(10000)});
      if(!r.ok) continue;
      const lyric = normalizeLyricsText(await r.text());
      if(lyric.length < 4) continue;
      if(requestSeq !== lyricsRequestSeq ||
         currentNeteaseSong.id !== String(id)) return;
      currentLyricPage = 0;
      lyricsSongId = String(id);
      $('lInput').value = lyric;
      showLyrics();
      $('lStatus').textContent = '歌词已载入，可推送到墨水屏';
      return;
    }catch(e){}
  }
  if(requestSeq === lyricsRequestSeq)
    $('lStatus').textContent = '歌词自动获取失败，可手动粘贴';
}
function showLyrics(){
  const value = normalizeLyricsText($('lInput').value);
  $('lInput').value = value;
  const lines = value ? value.split('\n') : [];
  if(!lines.length){
    $('lView').innerHTML = '<div class="empty">暂无歌词</div>';
    return;
  }
  const pages = Math.max(1, Math.ceil(lines.length / LYRICS_PER_PAGE));
  currentLyricPage = Math.max(0, Math.min(pages - 1, currentLyricPage));
  const pageLines = lines.slice(currentLyricPage * LYRICS_PER_PAGE,
                                (currentLyricPage + 1) * LYRICS_PER_PAGE);
  const left = pageLines.slice(0, LYRICS_PER_COLUMN);
  const right = pageLines.slice(LYRICS_PER_COLUMN, LYRICS_PER_PAGE);
  const column = items => items.map(l => `<div>${esc(l)}</div>`).join('');
  $('lView').innerHTML =
    `<div class="lyrics-column">${column(left)}</div>` +
    `<div class="lyrics-column">${column(right)}</div>`;
}
function fetchLyricsAgain(){ const id = parseNeteaseSongId($('nSongId').value); if(id) fetchLyrics(id); else toast('请先载入歌曲'); }
function clearLyrics(){
  lyricsRequestSeq++;
  lyricsSongId = '';
  lyricsPushedToPanel = false;
  lyricsPushedSongId = '';
  $('lInput').value = '';
  $('lView').innerHTML = '<div class="empty">暂无歌词</div>';
  $('lStatus').textContent = '歌词已清空';
}
function truncateUtf8(text, maxBytes){
  const encoder = new TextEncoder();
  let out = '', used = 0;
  for(const ch of String(text || '')){
    const size = encoder.encode(ch).length;
    if(used + size > maxBytes) break;
    out += ch;
    used += size;
  }
  return out;
}
async function pushLyricsToPanel(){
  const lyrics = truncateUtf8(normalizeLyricsText($('lInput').value), 4000);
  if(!lyrics){ toast('没有可推送的歌词'); return; }
  if(currentNeteaseSong.id && lyricsSongId &&
     lyricsSongId !== currentNeteaseSong.id){
    toast('歌词与当前歌曲不匹配，请重新获取');
    $('lStatus').textContent = '歌词与当前歌曲不匹配，请重新获取';
    return;
  }
  const title = truncateUtf8(currentNeteaseSong.title || $('nStatus').textContent || '网页音乐', 90);
  const artist = truncateUtf8(currentNeteaseSong.artists || '网页点歌 · 浏览器播放', 90);
  $('lStatus').textContent = '正在推送到墨水屏…';
  try{
    const r = await postJson('/api/media',
      {title, artist, lyrics, page:currentLyricPage});
    currentLyricPage = r.lyricPage || 0;
    lyricsPushedToPanel = true;
    lyricsPushedSongId = currentNeteaseSong.id;
    showLyrics();
    $('lStatus').textContent =
      `已推送：歌词 ${currentLyricPage+1}/${r.lyricPages} 页`;
    toast(`歌词第 ${currentLyricPage+1} 页已推送`);
  }catch(e){ $('lStatus').textContent = '推送失败：' + e.message; }
}
async function changeLyricPage(delta){
  const value = normalizeLyricsText($('lInput').value);
  const lines = value ? value.split('\n') : [];
  const pages = Math.max(1, Math.ceil(lines.length / LYRICS_PER_PAGE));
  const target = Math.max(0, Math.min(pages - 1, currentLyricPage + delta));
  if(target === currentLyricPage){
    $('lStatus').textContent = delta > 0 ? '已经是歌词最后一页' : '已经是歌词第一页';
    return;
  }
  currentLyricPage = target;
  showLyrics();
  const panelHasTheseLyrics = lyricsPushedToPanel &&
    (!currentNeteaseSong.id || lyricsPushedSongId === currentNeteaseSong.id);
  if(!panelHasTheseLyrics){
    $('lStatus').textContent =
      `网页预览：歌词 ${currentLyricPage+1}/${pages} 页；推送后墨水屏显示此页`;
    return;
  }
  if(lyricNavigationBusy){ pendingLyricDelta += delta; return; }
  lyricNavigationBusy = true;
  try{
    const r = await post('/api/media/page', {delta});
    currentLyricPage = r.lyricPage || currentLyricPage;
    showLyrics();
    $('lStatus').textContent = r.changed
      ? `墨水屏歌词：${currentLyricPage+1}/${r.lyricPages} 页`
      : (delta > 0 ? '已经是歌词最后一页' : '已经是歌词第一页');
  }catch(e){
    toast('切换失败');
  }finally{
    lyricNavigationBusy = false;
    if(pendingLyricDelta){
      const nextDelta = pendingLyricDelta;
      pendingLyricDelta = 0;
      changeLyricPage(nextDelta);
    }
  }
}
let lyricsSize = 14;
function adjustLyricsFont(d){ lyricsSize = Math.max(11, Math.min(24, lyricsSize + d)); $('lView').style.fontSize = lyricsSize + 'px'; }

/* ===================== settings ===================== */
async function saveNetwork(ev){
  ev.preventDefault();
  const ssid = $('ssidInput').value.trim(), password = $('passInput').value;
  if(!ssid){ toast('请输入网络名称'); return; }
  toast('正在连接 ' + ssid + '…');
  try{
    const r = await post('/api/config', {ssid, password});
    if(r.joined){ toast('已连接 ' + ssid + '，设备重启中'); }
    else { toast('连接失败（状态 ' + (r.status ?? '?') + '），请检查密码或信号'); }
  }catch(e){ toast('保存失败：' + e.message); }
}
async function saveSettings(ev){
  ev.preventDefault();
  const params = {
    mqttHost: $('mqttHost').value.trim(),
    mqttPort: $('mqttPort').value || 1883,
    mqttUser: $('mqttUser').value,
    mqttPassword: $('mqttPassword').value || '__KEEP__',
    mqttBase: $('mqttBase').value,
    mqttDiscovery: $('mqttDiscovery').value,
    serialBaud: $('serialBaud').value
  };
  if($('mqttEnabled').checked) params.mqttEnabled = 'on';
  try{ await post('/api/settings', params); toast('集成设置已保存'); }
  catch(e){ toast('保存失败'); }
}
async function saveAdmin(ev){
  ev.preventDefault();
  const user = $('adminUser').value.trim();
  const pass = $('adminPass').value, confirm = $('adminConfirm').value;
  if(pass.length < 6){ toast('密码至少 6 位'); return; }
  if(pass !== confirm){ toast('两次密码不一致'); return; }
  try{ await post('/api/admin', {user, password: pass, confirm}); toast('登录凭据已更新'); }
  catch(e){ toast('更新失败'); }
}
async function uploadOta(){
  const file = $('otaFile').files[0];
  if(!file){ toast('请先选择 firmware.bin'); return; }
  if(!file.name.toLowerCase().endsWith('.bin')){ toast('只允许 .bin 固件'); return; }
  if(!confirm('开始上传并升级固件？升级完成后设备会自动重启。')) return;
  $('otaStatus').textContent = '正在上传 ' + file.name + '…请勿断电';
  try{
    const r = await fetchDevice('/api/ota', {method:'POST', body:file,
      headers:{'Content-Type':'application/octet-stream'}});
    const text = await r.text();
    if(!r.ok) throw new Error(text || ('HTTP ' + r.status));
    $('otaStatus').textContent = '升级写入成功，设备正在重启';
    toast('OTA 升级成功');
  }catch(e){
    $('otaStatus').textContent = 'OTA 失败：' + e.message;
    toast('OTA 升级失败');
  }
}
async function restoreBackup(){
  const f = $('restoreFile').files[0];
  if(!f){ toast('请先选择备份文件'); return; }
  const text = await f.text();
  try{
    await getJson('/api/restore', {method:'POST', headers:{'Content-Type':'application/json'}, body:text});
    toast('已恢复，设备正在重启');
  }catch(e){ toast('恢复失败'); }
}
async function rebootDevice(){
  if(!confirm('确定重启设备？')) return;
  try{ await post('/api/reboot', {}); }catch(e){}
  toast('正在重启');
}
async function resetDevice(){
  if(!confirm('确定清除全部配置？此操作不可撤销。')) return;
  try{ await post('/api/reset', {}); }catch(e){}
  toast('配置已清除，设备正在重启');
}

/* ===================== boot ===================== */
let pollingTimer = 0;
async function pollMonitorData(){
  clearTimeout(pollingTimer);
  await Promise.allSettled([refreshStatus(), loadEvents()]);
  pollingTimer = setTimeout(pollMonitorData, pollIntervalSeconds() * 1000);
}
restoreWeatherMode();
loadNeteaseProxy();
pollMonitorData();
setTimeout(() => { fetchWeather(); fetchAir(); }, 400);
setInterval(() => { fetchWeather(); fetchAir(); }, 60 * 60 * 1000);
window.addEventListener('resize', () => drawLatencyChart(last));
</script>
</body>
</html>
)rawliteral";
