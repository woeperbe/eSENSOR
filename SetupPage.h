/*
 * SetupPage.h
 * One page setup screen for eSensor32.
 *
 * Served on /config. Saves through the existing /setup handler, so every
 * field name below is one that handler already understands.
 * The page is streamed section by section, so it never needs more than a
 * few KB of heap at a time.
 */
#ifndef SETUPPAGE_H
#define SETUPPAGE_H

#include "UiTheme.h"

/******************************************************************************************************
** STATIC PARTS (flash only) **************************************************************************
*******************************************************************************************************
*/
static const char SETUP_CSS[] PROGMEM = R"SETUPCSS(
body{padding-bottom:90px}
.shell{max-width:1000px;margin:0 auto;padding:0 20px;display:grid;grid-template-columns:200px minmax(0,1fr);gap:40px}
nav{position:sticky;top:var(--hh);align-self:start;padding:28px 0;display:flex;flex-direction:column}
nav a{padding:6px 12px;border-left:3px solid var(--line);text-decoration:none;color:var(--mut);font-size:15px}
nav a:hover{color:var(--ink)}
nav a.on{border-color:var(--on);color:var(--ink);font-weight:600}
nav a.mod::after{content:"";display:inline-block;width:7px;height:7px;border-radius:50%;background:var(--amb);margin-left:7px;vertical-align:1px}
.js #f section{display:none}
.js #f section.cur{display:block}
#f{min-width:0;padding-bottom:40px}
section{padding-top:32px;scroll-margin-top:calc(var(--hh) + 12px)}
.row{display:grid;grid-template-columns:minmax(0,1fr) minmax(150px,280px);gap:6px 24px;align-items:center;padding:12px 0;border-bottom:1px solid var(--line);transition:opacity .15s}
.row.inl{grid-template-columns:minmax(0,1fr) auto}
.row.dim{opacity:.5}
.lab{display:block}
.lab b{display:block;font-weight:600}
.lab small{display:block;color:var(--mut);font-size:13.5px;line-height:1.35;margin-top:1px}
.row.sub .lab{padding-left:16px;margin-left:4px;border-left:2px solid var(--line)}
.ctl{display:flex;align-items:center;gap:8px;justify-content:flex-end;min-width:0}
.ctl>*{min-width:0}
.u{color:var(--mut);font-size:14px;white-space:nowrap;display:inline-block;min-width:24px}
input[type=text],input[type=number],input[type=password],select,textarea{font:inherit;width:100%;padding:9px 10px;border:1px solid var(--line);border-radius:6px;background:var(--surf);color:inherit}
input[type=number]{max-width:130px}
input.mono{font-family:ui-monospace,SFMono-Regular,Menlo,Consolas,monospace;font-size:14px}
textarea{min-height:84px;resize:vertical}
.sw{position:relative;display:inline-block;width:46px;height:26px;flex:none}
.sw input{position:absolute;inset:0;width:100%;height:100%;margin:0;opacity:0;cursor:pointer;z-index:1}
.sw i{position:absolute;inset:0;border-radius:13px;background:var(--line);transition:background .15s}
.sw i::after{content:"";position:absolute;top:3px;left:3px;width:20px;height:20px;border-radius:50%;background:#fff;box-shadow:0 1px 2px rgba(0,0,0,.35);transition:transform .15s}
.sw input:checked+i{background:var(--on)}
.sw input:checked+i::after{transform:translateX(20px)}
.sw input:focus-visible+i{outline:2px solid var(--focus);outline-offset:2px}
.seg{display:inline-flex;border:1px solid var(--line);border-radius:6px;overflow:hidden;background:var(--surf)}
.seg label{position:relative;display:block}
.seg input{position:absolute;inset:0;width:100%;height:100%;margin:0;opacity:0;cursor:pointer}
.seg span{display:block;padding:7px 14px;font-size:14px;font-weight:600;color:var(--mut)}
.seg input:checked+span{background:var(--pick);color:#fff}
.seg input:focus-visible+span{outline:2px solid var(--focus);outline-offset:-2px}
.btn.eye{padding:8px 10px;font-weight:500}
.blk{padding:14px 0;border-bottom:1px solid var(--line)}
.blk b{font-weight:600}
.blk small{display:block;color:var(--mut);font-size:13.5px;margin-top:1px}
.cc{text-align:right;color:var(--mut);font-size:13px;margin-top:4px}
.legend{display:flex;flex-wrap:wrap;gap:6px 18px;align-items:center;font-size:13.5px;color:var(--mut);padding:14px 0 6px}
.legend .btn{padding:5px 10px;font-size:13px}
.legend .gap{flex:1}
.day{display:grid;grid-template-columns:repeat(12,1fr);gap:10px 2px;padding:6px 0 18px;border-bottom:1px solid var(--line)}
@media(min-width:700px){.day{grid-template-columns:repeat(24,1fr)}}
.hr{display:flex;flex-direction:column;align-items:stretch;gap:2px}
.hr label{position:relative;display:grid;place-items:center;height:26px;cursor:pointer}
.hr input{position:absolute;inset:0;width:100%;height:100%;margin:0;opacity:0;cursor:pointer}
.hr em{font-style:normal;font-size:11px;color:var(--mut);text-align:center;font-variant-numeric:tabular-nums;margin-top:2px}
.dot{display:block;width:12px;height:12px;border-radius:50%;border:2px solid var(--line);transition:background .1s}
.hr input:focus-visible+.dot{outline:2px solid var(--focus);outline-offset:2px}
.hr input:checked+.h2,i.h2{background:var(--on);border-color:var(--on);box-shadow:0 0 0 3px color-mix(in srgb,var(--on) 25%,transparent)}
.hr input:checked+.h1,i.h1{background:var(--amb);border-color:var(--amb)}
.hr input:checked+.h0,i.h0{background:var(--mut);border-color:var(--mut)}
i.dot{display:inline-block;vertical-align:-2px;margin-right:6px}
.pal{display:grid;grid-template-columns:repeat(auto-fill,minmax(130px,1fr));gap:18px 14px;padding:16px 0;align-items:start}
.pal label{display:flex;flex-direction:column;gap:6px;font-size:13.5px;color:var(--mut)}
input[type=color]{width:100%;height:42px;padding:2px;border:1px solid var(--line);border-radius:6px;background:var(--surf);cursor:pointer}
#bar{position:fixed;left:0;right:0;bottom:0;z-index:20;background:var(--board);color:#eaf3ee;display:flex;flex-wrap:wrap;align-items:center;justify-content:center;gap:12px 14px;padding:12px 20px calc(12px + env(safe-area-inset-bottom));transform:translateY(120%);transition:transform .2s}
#bar.show{transform:none}
#bar .msg{display:flex;align-items:center;gap:8px;font-weight:600}
#bar .msg::before{content:"";width:10px;height:10px;border-radius:50%;background:var(--amb)}
#bar .btn{background:none;color:inherit;border-color:rgba(255,255,255,.4)}
#bar .btn.pri{background:var(--on);border-color:var(--on);color:#fff}
#toast{position:fixed;top:calc(var(--hh) + 10px);left:50%;transform:translate(-50%,-160%);background:var(--ink);color:var(--bg);padding:10px 16px;border-radius:8px;z-index:30;opacity:0;visibility:hidden;transition:transform .2s,opacity .2s,visibility .2s;font-weight:600;max-width:90vw}
#toast.show{transform:translate(-50%,0);opacity:1;visibility:visible}
#toast.err{background:var(--on);color:#fff}
#wait{position:fixed;inset:0;background:var(--bg);display:none;place-items:center;text-align:center;z-index:40;padding:24px}
#wait.show{display:grid}
#mapbox{padding:12px 0 16px;border-bottom:1px solid var(--line)}
.mapq{display:flex;gap:8px;margin-bottom:10px}
#map{height:min(60vh,420px);border:1px solid var(--line);border-radius:6px;background:var(--surf)}
.mapc{color:var(--mut);font-size:13.5px;margin-top:6px;min-height:1.3em}
@media(max-width:860px){
.shell{display:block;padding:0}
nav{flex-direction:row;overflow-x:auto;padding:0 10px;background:var(--bg);border-bottom:1px solid var(--line);z-index:10;scrollbar-width:none}
nav a{border-left:0;border-bottom:3px solid transparent;white-space:nowrap;padding:13px 10px}
nav a.on{border-bottom-color:var(--on)}
#f{padding:0 16px 40px}
section{scroll-margin-top:calc(var(--hh) + 52px)}
}
@media(max-width:560px){
.row{grid-template-columns:1fr}
.row.inl{grid-template-columns:minmax(0,1fr) auto}
.ctl{justify-content:flex-start}
input[type=number]{max-width:none}
}
)SETUPCSS";

static const char SETUP_NAV[] PROGMEM = R"SETUPNAV(
<nav id="nav" aria-label="Setup sections">
<a href="#device">Device</a>
<a href="#sensor">Sensor</a>
<a href="#display">Display</a>
<a href="#sched">Brightness</a>
<a href="#place">Time &amp; place</a>
<a href="#sql">SQL Logging</a>
<a href="#backup">Backup</a>
<a href="#push">Notifications</a>
<a href="#infopage">Info page</a>
<a href="#system">Updates &amp; restart</a>
</nav>
)SETUPNAV";

static const char SETUP_TAIL[] PROGMEM = R"SETUPTAIL(
<div id="bar" role="region" aria-label="Unsaved changes">
<span class="msg" id="cnt" aria-live="polite">0 changes not saved</span>
<button type="button" class="btn" id="discard">Discard</button>
<button type="submit" form="f" class="btn pri">Save changes</button>
</div>
<div id="toast" role="status"></div>
<div id="wait"><div><h2>Restarting the sensor</h2><p class="lead">This page reloads when the sensor is back.</p></div></div>
<noscript><style>#bar{transform:none}</style></noscript>
)SETUPTAIL";

/* Served as /setup.js and kept in the browser cache. */
static const char SETUP_JS[] PROGMEM = R"SETUPJS(
(function(){
var $=function(s,r){return(r||document).querySelector(s)},$$=function(s,r){return Array.prototype.slice.call((r||document).querySelectorAll(s))};
var f=$('#f'),bar=$('#bar'),cnt=$('#cnt'),tl=$('#toast'),base={},busy=false,tt;
var H={'Content-Type':'application/x-www-form-urlencoded'};
function snap(){var m={};new FormData(f).forEach(function(v,k){m[k]=v});return m}
var links=$$('#nav a'),secs=$$('#f section');
function diffs(){var c=snap(),k,o=[];for(k in c)if(c[k]!==base[k])o.push(k);return o}
function changed(){return diffs().length}
function marks(d){var m={};d.forEach(function(k){var e=f.elements[k];if(e&&!e.closest&&e.length)e=e[0];var s=e&&e.closest&&e.closest('section');if(s)m[s.id]=1});
links.forEach(function(a){a.classList.toggle('mod',!!m[a.getAttribute('href').slice(1)])})}
function deps(){
$$('[data-if]').forEach(function(r){var c=$('input[type=checkbox][name="'+r.getAttribute('data-if')+'"]',f);r.classList.toggle('dim',!!c&&!c.checked)});
$$('[data-ifnot]').forEach(function(r){var c=$('input[type=checkbox][name="'+r.getAttribute('data-ifnot')+'"]',f);r.classList.toggle('dim',!!c&&c.checked)})}
function update(){var d=diffs(),n=d.length;marks(d);bar.classList.toggle('show',n>0);cnt.textContent=n+(n==1?' change':' changes')+' not saved';deps()}
function toast(t,err){tl.textContent=t;tl.className='show'+(err?' err':'');clearTimeout(tt);tt=setTimeout(function(){tl.className=''},err?5000:2200)}
function save(){
if(busy)return Promise.resolve(false);busy=true;
return fetch('/setup?ajax=1',{method:'POST',headers:H,body:new URLSearchParams(new FormData(f)).toString()})
.then(function(r){if(!r.ok)throw 0;base=snap();update();toast('Saved');busy=false;return true})
.catch(function(){busy=false;toast('Could not save. Check that the sensor is reachable.',1);return false})}
f.addEventListener('input',update);f.addEventListener('change',update);
f.addEventListener('submit',function(e){e.preventDefault();save()});
$('#discard').addEventListener('click',function(){f.reset();update()});
document.addEventListener('keydown',function(e){if((e.ctrlKey||e.metaKey)&&e.key=='s'){e.preventDefault();if(changed())save()}});
window.addEventListener('beforeunload',function(e){if(changed()){e.preventDefault();e.returnValue=''}});
$$('.eye').forEach(function(b){b.addEventListener('click',function(){var i=b.previousElementSibling,h=i.type=='password';i.type=h?'text':'password';b.textContent=h?'Hide':'Show'})});
var P={bright:function(){return 2},dim:function(h){return(h>=22||h<6)?1:2},off:function(h){return h<6?0:2}};
$$('[data-p]').forEach(function(b){b.addEventListener('click',function(){
var fn=P[b.getAttribute('data-p')],h,r;
for(h=0;h<24;h++){r=$('input[name=H'+h+'][value="'+fn(h)+'"]',f);if(r)r.checked=true}
update()})});
var pt=$('#pushtest');
if(pt)pt.addEventListener('click',function(){
function go(){pt.disabled=true;toast('Sending\u2026');
fetch('/pushtest',{cache:'no-store'}).then(function(r){return r.text().then(function(t){return{ok:r.ok,t:t}})})
.then(function(x){pt.disabled=false;toast(x.ok?'Test notification sent':'Not sent: '+x.t,!x.ok)})
.catch(function(){pt.disabled=false;toast('Could not reach the sensor.',1)})}
if(changed())save().then(function(ok){if(ok)go()});else go()});
function poll(){fetch('/tmp',{cache:'no-store'}).then(function(r){if(r.ok)location.reload();else setTimeout(poll,2000)}).catch(function(){setTimeout(poll,2000)})}
$('#restart').addEventListener('click',function(){
if(!confirm('Restart the sensor now? The display goes dark for about 15 seconds.'))return;
function go(){$('#wait').classList.add('show');fetch('/setup?ajax=1',{method:'POST',headers:H,body:'reboot=1'}).catch(function(){});setTimeout(poll,9000)}
if(changed())save().then(function(ok){if(ok)go()});else go()});
/* one section at a time: the menu picks it, the address keeps it (#sched etc.) */
function show(id,top){var c=document.getElementById(id);if(secs.indexOf(c)<0)c=secs[0];
secs.forEach(function(x){x.classList.toggle('cur',x===c)});
links.forEach(function(a){var on=a.getAttribute('href')=='#'+c.id;a.classList.toggle('on',on);
if(on)a.setAttribute('aria-current','page');else a.removeAttribute('aria-current');
if(on&&a.scrollIntoView&&getComputedStyle(a.parentNode).flexDirection=='row')a.scrollIntoView({inline:'center',block:'nearest'})});
if(top)window.scrollTo(0,0)}
links.forEach(function(a){a.addEventListener('click',function(e){e.preventDefault();var id=a.getAttribute('href').slice(1);
if(history.replaceState)history.replaceState(null,'','#'+id);show(id,true)})});
window.addEventListener('hashchange',function(){show(location.hash.slice(1),true)});
show(location.hash.slice(1),false);
/* map picker for latitude and longitude: Leaflet and OpenStreetMap, loaded only when the map is opened */
/* #longitude is the field shown as Latitude (north-south) and #latitude the one shown as Longitude. */
var mb=$('#mapbtn');
if(mb){var box=$('#mapbox'),lat=$('#longitude'),lon=$('#latitude'),mc=$('#mapc'),mq=$('#mapq'),map=null,pin=null;
function num(e){var v=parseFloat(String(e.value).replace(',','.'));return isFinite(v)?v:null}
function say(t){mc.textContent=t}
function setLL(ll){lat.value=ll.lat.toFixed(6);lon.value=ll.lng.toFixed(6);update();say('Latitude '+lat.value+', longitude '+lon.value)}
function place(ll){if(pin)pin.setLatLng(ll);else{pin=L.marker(ll,{draggable:true,keyboard:false}).addTo(map);pin.on('dragend',function(){setLL(pin.getLatLng())})}}
/* centre on the coordinates in the two fields; false when they are empty or 0, 0 */
function centre(){var a=num(lat),o=num(lon);if(a===null||o===null||(a===0&&o===0))return false;
place([a,o]);map.setView([a,o],Math.max(map.getZoom()||0,16));return true}
function init(){map=L.map('map').setView([50.5,4.47],8);
var has=centre();
L.tileLayer('https://tile.openstreetmap.org/{z}/{x}/{y}.png',{maxZoom:19,attribution:'&copy; OpenStreetMap contributors'}).addTo(map);
map.on('click',function(e){place(e.latlng);setLL(e.latlng)});
say(has?'The pin shows the saved place. Click the map to move it.':'Click the map where the sensor is.')}
function load(cb){if(window.L)return cb();
var c=document.createElement('link');c.rel='stylesheet';c.href='https://unpkg.com/leaflet@1.9.4/dist/leaflet.css';document.head.appendChild(c);
var s=document.createElement('script');s.src='https://unpkg.com/leaflet@1.9.4/dist/leaflet.js';s.onload=cb;
s.onerror=function(){say('Could not load the map. This computer needs internet access for it.')};document.head.appendChild(s)}
mb.addEventListener('click',function(){var open=box.hidden;box.hidden=!open;mb.textContent=open?'Hide map':'Show map';mb.setAttribute('aria-expanded',open);
if(open)load(function(){if(!map)init();else{map.invalidateSize();centre()}})});
function edited(){var a=num(lat),o=num(lon);if(map&&a!==null&&o!==null){place([a,o]);map.panTo([a,o])}}
lat.addEventListener('change',edited);lon.addEventListener('change',edited);
function find(){var t=mq.value.trim();if(!t||!map)return;say('Searching…');
fetch('https://nominatim.openstreetmap.org/search?format=json&limit=1&q='+encodeURIComponent(t)).then(function(r){return r.json()})
.then(function(d){if(!d.length){say('Nothing found for “'+t+'”.');return}
map.setView([+d[0].lat,+d[0].lon],15);say(d[0].display_name+'. Now click the exact spot.')})
.catch(function(){say('Search did not work. Zoom in on the map instead.')})}
$('#mapgo').addEventListener('click',find);
mq.addEventListener('keydown',function(e){if(e.key==='Enter'){e.preventDefault();find()}})}
base=snap();update();
})();
)SETUPJS";

/******************************************************************************************************
** HTML BUILDING BLOCKS *******************************************************************************
*******************************************************************************************************
*/
static void SOpen(const char* id, const char* title, const char* lead)
{
	webString += F("<section id=\"");
	webString += id;
	webString += F("\"><div class=\"sh\"><h2>");
	webString += title;
	webString += F("</h2>");
	if (lead && *lead) {
		webString += F("<p class=\"lead\">");
		webString += lead;
		webString += F("</p>");
	}
	webString += F("</div>");
}

static void SClose(void)
{
	webString += F("</section>");
	SFlush();
}

static void SGroup(const char* title)
{
	webString += F("<div class=\"sh g\"><h3>");
	webString += title;
	webString += F("</h3></div>");
}

/* dep: name of a switch this row depends on. Prefix with ! to dim the row when that switch is ON. */
static void SRow(const char* label, const char* hint, const char* forid, const char* dep, bool inl)
{
	webString += F("<div class=\"row");
	if (inl) webString += F(" inl");
	if (dep) webString += F(" sub");
	webString += '"';
	if (dep) {
		bool neg = (dep[0] == '!');
		webString += neg ? F(" data-ifnot=\"") : F(" data-if=\"");
		webString += (neg ? dep + 1 : dep);
		webString += '"';
	}
	webString += F("><label class=\"lab\"");
	if (forid) {
		webString += F(" for=\"");
		webString += forid;
		webString += '"';
	}
	webString += F("><b>");
	webString += label;
	webString += F("</b>");
	if (hint && *hint) {
		webString += F("<small>");
		webString += hint;
		webString += F("</small>");
	}
	webString += F("</label><div class=\"ctl\">");
}

static void SEnd(void)
{
	webString += F("</div></div>");
}

static void RSwitch(const char* label, const char* hint, const char* name, int v, const char* dep = nullptr)
{
	SRow(label, hint, name, dep, true);
	webString += F("<input type=\"hidden\" name=\"");
	webString += name;
	webString += F("\" value=\"0\"><span class=\"sw\"><input type=\"checkbox\" id=\"");
	webString += name;
	webString += F("\" name=\"");
	webString += name;
	webString += F("\" value=\"1\"");
	if (v) webString += F(" checked");
	webString += F("><i></i></span>");
	SEnd();
}

static void RSeg(const char* label, const char* hint, const char* name, int v, const char* on, const char* off, const char* dep = nullptr)
{
	SRow(label, hint, nullptr, dep, true);
	webString += F("<span class=\"seg\" role=\"radiogroup\" aria-label=\"");
	webString += label;
	webString += F("\"><label><input type=\"radio\" name=\"");
	webString += name;
	webString += F("\" value=\"1\"");
	if (v) webString += F(" checked");
	webString += F("><span>");
	webString += on;
	webString += F("</span></label><label><input type=\"radio\" name=\"");
	webString += name;
	webString += F("\" value=\"0\"");
	if (!v) webString += F(" checked");
	webString += F("><span>");
	webString += off;
	webString += F("</span></label></span>");
	SEnd();
}

/* kind: 0 text, 1 monospace (URLs, keys), 2 password, 3 decimal */
static void RText(const char* label, const char* hint, const char* name, const char* val, int maxlen, int kind = 0, const char* dep = nullptr)
{
	SRow(label, hint, name, dep, false);
	webString += F("<input type=\"");
	webString += (kind == 2) ? F("password") : F("text");
	webString += F("\" id=\"");
	webString += name;
	webString += F("\" name=\"");
	webString += name;
	webString += F("\" maxlength=\"");
	webString += String(maxlen);
	webString += F("\" value=\"");
	webString += SEsc(val);
	webString += F("\" autocomplete=\"off\" spellcheck=\"false\"");
	if (kind == 1 || kind == 2) webString += F(" class=\"mono\"");
	if (kind == 3) webString += F(" inputmode=\"decimal\"");
	webString += '>';
	if (kind == 2) webString += F("<button type=\"button\" class=\"btn eye\">Show</button>");
	SEnd();
}

static void RNum(const char* label, const char* hint, const char* name, const String& val, const char* mn, const char* mx, const char* step, const char* unit, const char* dep = nullptr)
{
	SRow(label, hint, name, dep, false);
	webString += F("<input type=\"number\" id=\"");
	webString += name;
	webString += F("\" name=\"");
	webString += name;
	webString += F("\" value=\"");
	webString += val;
	webString += F("\" min=\"");
	webString += mn;
	webString += F("\" max=\"");
	webString += mx;
	webString += F("\" step=\"");
	webString += step;
	webString += F("\">");
	webString += F("<span class=\"u\">");
	if (unit) webString += unit;
	webString += F("</span>");
	SEnd();
}

static void RSelOpen(const char* label, const char* hint, const char* name, const char* dep = nullptr)
{
	SRow(label, hint, name, dep, false);
	webString += F("<select id=\"");
	webString += name;
	webString += F("\" name=\"");
	webString += name;
	webString += F("\">");
}

static void SOpt(int value, const char* text, bool selected)
{
	webString += F("<option value=\"");
	webString += String(value);
	webString += '"';
	if (selected) webString += F(" selected");
	webString += '>';
	webString += text;
	webString += F("</option>");
}

static void RSelClose(void)
{
	webString += F("</select>");
	SEnd();
}

static void RSelNum(const char* label, const char* hint, const char* name, int v, int a, int b, const char* dep = nullptr)
{
	RSelOpen(label, hint, name, dep);
	for (int j = a; j <= b; j++) SOpt(j, String(j).c_str(), j == v);
	RSelClose();
}

/******************************************************************************************************
** SETUP PAGE *****************************************************************************************
*******************************************************************************************************
*/
static void SendSetupPage(void)
{
	char buf[16];

	UiBeginReply();

	/* ---- head, header, navigation ---- */
	webString += F("<!doctype html><html lang=\"en\"><head><meta charset=\"utf-8\">"
		"<meta name=\"viewport\" content=\"width=device-width,initial-scale=1,viewport-fit=cover\">"
		"<meta name=\"color-scheme\" content=\"light dark\">"
		"<script>document.documentElement.className+=' js'</script>"
		"<link rel=\"icon\" href=\"http://logo.woeper.be/oxo.png\"><title>");
	webString += SEsc(EEP.description);
	webString += F(" setup</title><link rel=\"stylesheet\" href=\"/setup.css?v=");
	webString += uiRev;
	webString += F("\"></head><body><header class=\"top\"><div class=\"brand\"><b>");
	webString += SEsc(EEP.description);
	webString += F("</b><span>Setup for ");
	webString += UI_PRODUCT;
	webString += ' ';
	webString += String(MAJOR_VERSION) + "." + String(MINOR_VERSION) + "." + String(PATCH_VERSION);
	webString += F("</span></div><a class=\"ghost\" href=\"/status\">Status</a>"
		"<a class=\"ghost\" href=\"/\">Menu</a></header><div class=\"shell\">");
	webString += SETUP_NAV;
	webString += F("<form id=\"f\" method=\"post\" action=\"/setup\" autocomplete=\"off\">");

	/* ---- Device ---- */
	SOpen("device", "Device", "The name and language of this sensor, and what it does at startup.");
	RText("Device name", "Shown at the top of every page.", "title", EEP.description, 40);
	RSelOpen("Language", "Day and month names on the info page.", "language");
	SOpt(1, "English", EEP.language == 1);
	SOpt(3, "French", EEP.language == 3);
	SOpt(2, "Dutch", EEP.language == 2);
	RSelClose();
	RSwitch("Dynamic mDNS records", "Applies after a restart.", "usedynamicmdns", EEP.usedynamicmdns);
	RSwitch("Forget Wi-Fi on next restart", "The sensor then opens its own setup network so you can choose a new one.", "resetwifi", EEP.resetwifi);
	SClose();

	/* ---- Sensor ---- */
	SOpen("sensor", "eSensor32", "How this sensor behaves on your network, and how its readings are corrected.");
	SGroup("This eSensor32 behavior");
	RSwitch("Active outside sensor", nullptr, "activesensor", EEP.activesensor);
	RSwitch("Blink the LED on web requests", nullptr, "access", EEP.blink);
	RNum("Secure connections port", "Applies after a restart.", "secureport", String(EEP.secureport), "0", "65535", "1", "");
	SGroup("Sensor Corrections");
	RNum("Temperature", "Added to the reading. Use a negative number to subtract.", "tmpcor", String(EEP.cor_tmp, 1), "-20", "20", "0.1", "\xC2\xB0""C");
	if (sensortype == SENSOR_AM2302) RNum("Humidity", "Added to the reading.", "humcor", String(EEP.cor_hum, 1), "-50", "50", "0.1", "%");
	SGroup("Humidity");
	RSwitch("Get humidity from another sensor", nullptr, "enablehum", EEP.enablehum);
	RText("Sensor address", "Name or IP address.", "humserver", EEP.humserver, 40, 1, "enablehum");
	RSwitch("Show humidity on the display", nullptr, "showhum", EEP.showhum);
	SClose();

	/* ---- Display ---- */
	SOpen("display", "Display", "Brightness levels used by the schedule below.");
	RSelNum("Bright level", "0 is dimmest, 9 is brightest.", "lumhigh", EEP.lumhigh, 0, 9);
	RSelNum("Dim level", "0 is dimmest, 9 is brightest.", "lumlow", EEP.lumlow, 0, 9);
	RSelNum("Adjustment", "Shifts both levels up or down.", "lumadjust", EEP.lumadjust, -5, 5);
	SClose();

	/* ---- Brightness schedule ---- */
	SOpen("sched", "Brightness schedule", "Pick bright, dim or off for each hour of the day.");
	RSwitch("Follow sunrise and sunset", "Use sunrise and sunset to switch between bright and dim.", "usesunstatus", EEP.usesunstatus);
	webString += F("<div class=\"legend\"><span><i class=\"dot h2\"></i>Bright</span><span><i class=\"dot h1\"></i>Dim</span><span><i class=\"dot h0\"></i>Off</span><span class=\"gap\"></span>"
		"<button type=\"button\" class=\"btn\" data-p=\"bright\">Bright all day</button>"
		"<button type=\"button\" class=\"btn\" data-p=\"dim\">Dim 22:00 to 06:00</button>"
		"<button type=\"button\" class=\"btn\" data-p=\"off\">Off 00:00 to 06:00</button></div>"
		"<div class=\"day\">");
	for (int h = 0; h < 24; h++) {
		webString += F("<div class=\"hr\">");
		for (int lv = 2; lv >= 0; lv--) {
			webString += F("<label><input type=\"radio\" name=\"H");
			webString += String(h);
			webString += F("\" value=\"");
			webString += String(lv);
			webString += '"';
			if (EEP.schedule[h] == lv) webString += F(" checked");
			webString += F(" aria-label=\"");
			sprintf(buf, "%02d:00 ", h);
			webString += buf;
			webString += (lv == 2) ? F("bright") : (lv == 1) ? F("dim") : F("off");
			webString += F("\"><span class=\"dot h");
			webString += String(lv);
			webString += F("\"></span></label>");
		}
		sprintf(buf, "%02d", h);
		webString += F("<em>");
		webString += buf;
		webString += F("</em></div>");
	}
	webString += F("</div>");
	SClose();


	/* ---- Time & place ---- */
	SOpen("place", "Time & place", "Used to keep the time and to calculate sunrise and sunset.");
	RText("Time server", "NTP server name.", "ntp", EEP.ntpserver, 40, 1);
	RText("Time zone", "Standard time zone string, for example CET-1CEST,M3.5.0,M10.5.0/3.", "tz", EEP.timezone, 40, 1);
	/* In the sketch EEP.longitude holds the north-south value (the true latitude) and EEP.latitude the east-west one,
	   and the sunrise calculation relies on that. The saved settings and backups keep those names, so only the
	   labels are corrected here: the field called "longitude" is shown as Latitude and the other as Longitude. */
	RText("Latitude", "Decimal degrees, north is positive. For example 51.128 in Belgium.", "longitude", String(EEP.longitude, 6).c_str(), 20, 3);
	RText("Longitude", "Decimal degrees, east is positive. For example 2.696 in Belgium.", "latitude", String(EEP.latitude, 6).c_str(), 20, 3);
	SRow("Pick on a map", "Click the map or drag the pin to fill in latitude and longitude. The map needs internet access.", nullptr, nullptr, true);
	webString += F("<button type=\"button\" class=\"btn\" id=\"mapbtn\" aria-expanded=\"false\" aria-controls=\"mapbox\">Show map</button>");
	SEnd();
	/* The search field has no name, so it is never sent to /setup. */
	webString += F("<div id=\"mapbox\" hidden><div class=\"mapq\"><input type=\"text\" id=\"mapq\" placeholder=\"Search a town or address\" "
		"aria-label=\"Search a place\" autocomplete=\"off\"><button type=\"button\" class=\"btn\" id=\"mapgo\">Find</button></div>"
		"<div id=\"map\"></div><div class=\"mapc\" id=\"mapc\" aria-live=\"polite\"></div></div>");
	RSelNum("GMT offset", "Hours.", "gmt", EEP.gmt, 0, 12);
	SClose();

	/* ---- SQL logging ---- */
	SOpen("sql", "SQL Logging", "Send readings to an SQL server, and keep the minimum and maximum over 24 hours.");
	SGroup("SQL server");
	RSwitch("Write readings to SQL", nullptr, "sqlactive", EEP.sqlactive);
	RText("Server", nullptr, "sqlserver", EEP.sqlserver, 40, 1, "sqlactive");
	RText("Table", nullptr, "sqltable", EEP.sqltable, 40, 1, "sqlactive");
	RText("User", nullptr, "sqluser", EEP.sqluser, 40, 1, "sqlactive");
	RText("Password", nullptr, "sqlpswd", EEP.sqlpswd, 40, 2, "sqlactive");
	SGroup("Minimum and maximum");
	RSwitch("Track minimum and maximum over 24 hours", "Today's minimum and maximum start again every day at 23:59. "
		"With SQL on, a daily summary is written every hour.", "minmaxenable", EEP.minmaxenable);
	RSwitch("Save minimum and maximum to SQL", "Adds the min and max columns to every reading.", "saveminmaxsql", EEP.saveminmaxsql, "sqlactive");
	RText("Daily summary table", "Columns time, min, max, average, count, with a unique key on time.", "sqltableM", EEP.sqltableM, 40, 1, "sqlactive");
	SClose();

	/* ---- Backup ---- */
	SOpen("backup", "Backup", "Keep a copy of your settings in the cloud, or in a file on your computer.");
	SGroup("Cloud backup (FTP)");
	RText("Server", nullptr, "ftpserver", EEP.ftpserver, 40, 1);
	RText("User", nullptr, "ftpuser", EEP.ftpuser, 40, 1);
	RText("Password", nullptr, "ftppswd", EEP.ftppswd, 40, 2);
	SRow("Back up and restore", "Local file or cloud copy.", nullptr, nullptr, false);
	webString += F("<a class=\"btn\" href=\"/maintenance\">Open backup page</a>");
	SEnd();
	SClose();

	/* ---- Notifications (Pushover) ---- */
	SOpen("push", "Notifications", "Send a Pushover message to your phone when the temperature goes above or below a limit.");
	RSwitch("Send notifications", nullptr, "pushenable", EEP.pushenable);
	SGroup("Limits");
	RSwitch("Notify above", nullptr, "pushhighon", EEP.pushhighon, "pushenable");
	RNum("High limit", nullptr, "pushhigh", String(EEP.pushhigh, 1), "-50", "120", "0.1", "\xC2\xB0""C", "pushhighon");
	RSwitch("Notify below", nullptr, "pushlowon", EEP.pushlowon, "pushenable");
	RNum("Low limit", nullptr, "pushlow", String(EEP.pushlow, 1), "-50", "120", "0.1", "\xC2\xB0""C", "pushlowon");
	SGroup("How often");
	RSelOpen("Repeat while beyond the limit", "A new message after this time if the temperature is still beyond the limit.", "pushrepeat", "pushenable");
	{
		static const uint16_t REP[] = { 0, 15, 30, 60, 120, 240, 720, 1440 };
		static const char* const REPT[] = { "Only once", "Every 15 minutes", "Every 30 minutes", "Every hour", "Every 2 hours",
			"Every 4 hours", "Every 12 hours", "Once a day" };
		for (int i = 0; i < 8; i++) SOpt(REP[i], REPT[i], EEP.pushrepeat == REP[i]);
	}
	RSelClose();
	RSwitch("Notify when back to normal", "When the temperature is 0.5 \xC2\xB0""C back inside the limit.", "pushrecover", EEP.pushrecover, "pushenable");
	SGroup("Pushover account");
	RText("User key", "From your Pushover dashboard.", "pushuser", EEP.pushuser, 40, 2);
	RText("Application token", "The API token of your Pushover application.", "pushtoken", EEP.pushtoken, 40, 2);
	RText("Sound", "Leave empty for your default sound. For example pushover, siren or incoming.", "pushsound", EEP.pushsound, 20, 1);
	SRow("Send a test", "Unsaved changes are saved first. The message is sent over a secure connection.", nullptr, nullptr, true);
	webString += F("<button type=\"button\" class=\"btn\" id=\"pushtest\">Send test</button>");
	SEnd();
	SClose();

	/* ---- Info page ---- */
	SOpen("infopage", "Info page", "What the temperature page shows, and in which colours.");
	RSwitch("Show times", "The current time, and when the minimum and maximum happened.", "showtimeinhtml", EEP.showtimeinhtml);
	RSwitch("Sunrise and sunset times", nullptr, "showsuntime", EEP.showsuntime);
	RSeg("Minimum and maximum", "Only used while 24 hour tracking is off. With tracking on, both are shown.", "showabsminmax", EEP.showabsminmax, "All time", "Today", "!minmaxenable");
	webString += F("<div class=\"pal\">");
	static const char* const PAL[6] = { "", "Sunrise and sunset", "Temperature now", "Minimum", "Maximum", "Humidity" };
	for (int c = 1; c < 6; c++) {
		webString += F("<label><input type=\"color\" name=\"hcolor");
		webString += String(c);
		webString += F("\" value=\"");
		webString += SEsc(EEP.htmlcolors[c]);
		webString += F("\"><span>");
		webString += PAL[c];
		webString += F("</span></label>");
	}
	webString += F("</div>");
	SClose();

	/* ---- Updates & restart ---- */
	SOpen("system", "Updates & restart", nullptr);
	RSwitch("Install firmware updates automatically", nullptr, "updateenable", EEP.updateenable);
	RSwitch("Check for an update now", "One time only.", "forceupdate", EEP.forceupdate);
	SRow("Restart the sensor", "Unsaved changes are saved first.", nullptr, nullptr, true);
	webString += F("<button type=\"button\" class=\"btn\" id=\"restart\">Restart</button>");
	SEnd();
	webString += F("<p class=\"foot\">Firmware ");
	webString += String(MAJOR_VERSION) + "." + String(MINOR_VERSION) + "." + String(PATCH_VERSION);
	webString += F(", built ");
	webString += F(__DATE__);
	webString += F("</p>");
	SClose();
	webString += F("</form></div>");
	webString += SETUP_TAIL;
	webString += F("<script src=\"/setup.js?v=");
	webString += uiRev;
	webString += F("\"></script></body></html>");
	SFlush(true);
	server.sendContent("");
}

/******************************************************************************************************
** STATIC FILES (cached by the browser) ***************************************************************
*******************************************************************************************************
* Call once in setup(), after the web server is created. Registers /ui.css, /setup.css, /setup.js and
* /favicon.ico, and computes the ?v= token from the content so a changed style is never served stale.
*/
static void UiRegisterAssets(void)
{
	uint32_t crc = 0;
	crc = esp_crc32_le(crc, (const uint8_t*)UI_BASE_CSS, strlen(UI_BASE_CSS));
	crc = esp_crc32_le(crc, (const uint8_t*)UI_PAGE_CSS, strlen(UI_PAGE_CSS));
	crc = esp_crc32_le(crc, (const uint8_t*)SETUP_CSS, strlen(SETUP_CSS));
	crc = esp_crc32_le(crc, (const uint8_t*)SETUP_JS, strlen(SETUP_JS));
	snprintf(uiRev, sizeof(uiRev), "%08lx", (unsigned long)crc);

	server.on("/ui.css", HTTP_GET, []() { UiSendStatic("text/css", UI_BASE_CSS, UI_PAGE_CSS); });
	server.on("/setup.css", HTTP_GET, []() { UiSendStatic("text/css", UI_BASE_CSS, SETUP_CSS); });
	server.on("/setup.js", HTTP_GET, []() { UiSendStatic("application/javascript", SETUP_JS); });
	server.on("/favicon.ico", HTTP_GET, []() {
		UiNoDelay();
		server.sendHeader(F("Cache-Control"), F("public, max-age=604800"));
		server.send(204);
	});
}

#endif
