/*
 * InfoPages.h
 * Main page (/), status (/status) and temperatures (/nice) in the same
 * look and feel as the setup page. Needs UiTheme.h.
 */
#ifndef INFOPAGES_H
#define INFOPAGES_H

#include "UiTheme.h"
#include <esp_ota_ops.h>
#include <esp_partition.h>

/* These are defined further down in eSensor32.ino, after this file is included. */
static void BuildDateTimeString(time_t dtime, bool shortmode);
static String GetLiveTime(void);
static void HexDumpEEP(void);

/******************************************************************************************************
** SHARED PIECES **************************************************************************************
*******************************************************************************************************
*/

/* One range line: where the current temperature sits between a minimum and a maximum.
   ab = the all time range (element ids armin / armax / apos), otherwise today's (rmin / rmax / vpos). */
static void UiRange(const char* label, bool ab)
{
	float mn = ab ? EEP.abstemp_min : EEP.temp_min;
	float mx = ab ? EEP.abstemp_max : EEP.temp_max;

	if (!(mx > mn)) return;
	float p = (temp - mn) / (mx - mn);
	if (p < 0) p = 0;
	if (p > 1) p = 1;
	webString += F("<div class=\"range\" style=\"--c:");
	webString += UiColor(EEP.htmlcolors[2]);
	webString += F("\" role=\"img\" aria-label=\"Current temperature between the minimum and the maximum\">");
	if (*label) {
		webString += F("<b>");
		webString += label;
		webString += F("</b>");
	}
	webString += ab ? F("<span id=\"armin\">") : F("<span id=\"rmin\">");
	webString += String(mn, 1);
	webString += ab ? F("&deg;</span><div class=\"track\"><i id=\"apos\" style=\"left:") : F("&deg;</span><div class=\"track\"><i id=\"vpos\" style=\"left:");
	webString += String(p * 100, 0);
	webString += ab ? F("%\"></i></div><span id=\"armax\">") : F("%\"></i></div><span id=\"rmax\">");
	webString += String(mx, 1);
	webString += F("&deg;</span></div>");
}

/* Big current temperature, with range lines. With 24 hour tracking on there are two, as in eClock32:
   today's minimum and maximum, and the all time ones. Otherwise the one chosen on the setup page. */
static void UiHero(const char* caption)
{
	webString += F("<section class=\"hero\"><div class=\"big\"><span class=\"tc\" style=\"--tc:");
	webString += UiColor(EEP.htmlcolors[2]);
	webString += F("\"><span id=\"vnow\">");
	webString += String(temp, 1);
	webString += F("</span><small>&deg;C</small></span></div><div class=\"cap\">");
	webString += caption;
	webString += F("</div>");
	if (EEP.minmaxenable) {
		UiRange("Today", false);
		UiRange("All time", true);
	}
	else UiRange("", ShowAbsMinMax());
	webString += F("</section>");
}


/* One reading. colorIndex picks the colour you chose on the setup page for this value. */
/* vid / sid: element ids, so the page script can update the value and the sub line in place. */
static void UiReading(const char* label, const String& value, const char* unit, int colorIndex, const char* sub = nullptr,
	const char* vid = nullptr, const char* sid = nullptr)
{
	webString += F("<div class=\"rd\" style=\"--c:");
	webString += UiColor(EEP.htmlcolors[colorIndex]);
	webString += F("\"><div class=\"k\"><i></i>");
	webString += label;
	webString += F("</div><div class=\"v\"><span");
	if (vid) {
		webString += F(" id=\"");
		webString += vid;
		webString += '"';
	}
	webString += '>';
	webString += value;
	webString += F("</span>");
	webString += F("<small>");
	webString += unit;
	webString += F("</small></div>");
	if (sub && *sub) {
		webString += F("<div class=\"s\"");
		if (sid) {
			webString += F(" id=\"");
			webString += sid;
			webString += '"';
		}
		webString += '>';
		webString += sub;
		webString += F("</div>");
	}
	webString += F("</div>");
}

static void UiGroup(const char* title)
{
	webString += F("<div class=\"sh g\"><h3>");
	webString += title;
	webString += F("</h3></div>");
}

/* The minimum and maximum rows. ab = all time values (ids vamin, samin, ...), otherwise today's (vmin, smin, ...). */
static void UiMinMax(bool ab)
{
	String sub;

	if (EEP.showtimeinhtml) {
		BuildDateTimeString(ab ? EEP.absmin_time : EEP.min_time, true);
		sub = nowTime;
	}
	UiReading("Minimum", String(ab ? EEP.abstemp_min : EEP.temp_min, 1), "&deg;C", 3, sub.c_str(), ab ? "vamin" : "vmin", ab ? "samin" : "smin");
	sub = "";
	if (EEP.showtimeinhtml) {
		BuildDateTimeString(ab ? EEP.absmax_time : EEP.max_time, true);
		sub = nowTime;
	}
	UiReading("Maximum", String(ab ? EEP.abstemp_max : EEP.temp_max, 1), "&deg;C", 4, sub.c_str(), ab ? "vamax" : "vmax", ab ? "samax" : "smax");
}

static void UiKV(const char* label, const String& value)
{
	webString += F("<div class=\"kv\"><span>");
	webString += label;
	webString += F("</span><b>");
	webString += SEsc(value.c_str());
	webString += F("</b></div>");
}

static void UiPill(const char* text, int level)
{
	webString += F("<span class=\"pill");
	webString += (level == 2) ? F(" ok") : (level == 1) ? F("") : F(" n");
	webString += F("\">");
	webString += text;
	webString += F("</span>");
}

/* Small chart of the last 24 hours (main page under the displays, temperature page under the hero),
   drawn by /hist.js from /hist. */
static void UiChart(void)
{
	bool hh = (sensortype == SENSOR_AM2302) || EEP.enablehum;
	webString += F("<section class=\"chartbox\"><div class=\"chhead\"><b>Last 24 hours</b><span id=\"chtip\" data-d=\"\"></span></div>"
		"<div id=\"chart\" data-h=\"");
	webString += hh ? '1' : '0';
	webString += F("\"></div>");
	if (hh) webString += F("<div class=\"chleg\"><span><i></i>Temperature</span><span><i class=\"h\"></i>Humidity</span></div>");
	webString += F("</section><script src=\"/hist.js?v=");
	webString += histRev;
	webString += F("\" defer></script>");
}

/******************************************************************************************************
** TEMPERATURES (/nice) *******************************************************************************
*******************************************************************************************************
*/
static void SendTemperaturePage(void)
{
	char cap[96];

	UiPageStart(EEP.description, 10);			// 10 = reload interval when JavaScript is off; with JavaScript the values update in place
	UiTopBar(EEP.description, "Temperatures", "<a class=\"ghost\" href=\"/status\">Status</a>", true);

	strcpy(cap, "Now");
	if (EEP.showtimeinhtml) {
		BuildDateTimeString(now(), true);
		snprintf(cap, sizeof(cap), "Now, <span id=\"vtime\">%s</span>", nowTime);
	}
	UiHero(cap);
	UiChart();

	/* minimum and maximum: today and all time with 24 hour tracking, otherwise the one chosen in Setup */
	if (EEP.minmaxenable) {
		UiGroup("Today");
		UiMinMax(false);
		UiGroup("All time");
		UiMinMax(true);
	}
	else UiMinMax(ShowAbsMinMax());
	if (sensortype != SENSOR_DALLAS) {
		if (EEP.minmaxenable) UiGroup("Humidity");
		UiReading("Humidity", String(hum, 1), "%", 5, nullptr, "vhum");
	}

	if (EEP.showsuntime) {
		UiGroup("Sun");
		UiReading("Sunrise", String(sunrisetime), "", 1);
		UiReading("Sunset", String(sunsettime), "", 1);
	}
	UiPageEnd();
}

/******************************************************************************************************
** STATUS (/status) ***********************************************************************************
*******************************************************************************************************
*/
static void SendStatusPage(void)
{
	String w;

	UiPageStart(EEP.description, 0);
	UiTopBar(EEP.description, "Status", nullptr, true);

	int signal = abs(WiFi.RSSI());
	String quality;
	if (signal < 67) quality = "Amazing";
	else if (signal < 70) quality = "Very good";
	else if (signal < 80) quality = "Good";
	else if (signal > 80) quality = "Bad";
	else quality = "Not Good";
	bool wifiok = (signal < 80);
	bool synced = (timeStatus() == timeSet);

	webString += F("<div class=\"pills\">");
	UiPill(synced ? "Time synced" : (timeStatus() == timeNeedsSync ? "Time needs sync" : "Time not set"), synced ? 2 : 1);
	w = "Wi-Fi " + quality;
	UiPill(w.c_str(), wifiok ? 2 : 1);
	w = "Up " + GetLiveTime();
	UiPill(w.c_str(), 0);
	webString += F("</div>");

	UiGroup("Firmware");
	UiKV("Firmware version", String(MAJOR_VERSION) + "." + String(MINOR_VERSION) + "." + String(PATCH_VERSION));
	BuildDateTimeString(EEP.lastupdate, true);
	UiKV("Last update", nowTime);
	UiKV("Auto update", EEP.updateenable ? "Enabled" : "Disabled");
	/* Sizes are read once at boot: ESP.getSketchSize() hashes the whole firmware and takes a long time. */
	UiKV("Total sketch space", String(sketchSpace / 1024) + " Kb");
	UiKV("Used sketch size", String(sketchUsed / 1024) + " Kb");
	UiKV("Free sketch size", String((sketchSpace - sketchUsed) / 1024) + " Kb");
	float used = sketchSpace ? (float)sketchUsed * 100.0f / (float)sketchSpace : 0;
	UiKV("Used sketch space", String(used, 2) + "%");
	UiKV("Settings in EEPROM", String(sizeof(EEP)) + " bytes");
	{
		/* which update slot the firmware runs from, and where the next update goes (they swap at every update) */
		const esp_partition_t* run = esp_ota_get_running_partition();
		const esp_partition_t* nxt = esp_ota_get_next_update_partition(NULL);
		char b[64];
		snprintf(b, sizeof(b), "OTA_%d at 0x%06lX, %lu KB", run->subtype - ESP_PARTITION_SUBTYPE_APP_OTA_0,
			(unsigned long)run->address, (unsigned long)(run->size / 1024));
		UiKV("Running from", b);
		if (nxt) snprintf(b, sizeof(b), "OTA_%d at 0x%06lX, %lu KB", nxt->subtype - ESP_PARTITION_SUBTYPE_APP_OTA_0,
			(unsigned long)nxt->address, (unsigned long)(nxt->size / 1024));
		else strcpy(b, "none (no update slot)");
		UiKV("Next update goes to", b);
	}
	SFlush();

	UiGroup("Hardware");
	UiKV("CPU frequency", String(ESP.getCpuFreqMHz()) + " MHz");
	UiKV("SDK version", String(ESP.getSdkVersion()));
	w = "0x" + String(chipId, HEX);
	w.toUpperCase();
	w.replace("X", "x");
	UiKV("ESP32 chip ID", w);
	UiKV("Free heap", String(freeheap) + " bytes");
	{
		/* fragmentation: how much of the free heap is NOT in the largest free block */
		uint32_t fh = ESP.getFreeHeap();
		uint32_t mb = ESP.getMaxAllocHeap();
		uint32_t frag = (fh > 0 && mb <= fh) ? 100 - (uint32_t)((uint64_t)mb * 100 / fh) : 0;
		UiKV("Heap fragmentation", String(frag) + "% (largest free block " + String(mb) + " bytes)");
	}
	UiKV("Temperature sensor", (sensortype == SENSOR_DALLAS) ? "DS18B20 (Dallas)" : "AM2302 (Asair)");
	if (sensortype == SENSOR_DALLAS) {
		w = "0x";
		for (int t = 0; t < 8; t++) w += String(((Thermometer[t] < 16) ? "0" : "") + String(Thermometer[t], HEX));
		w.toUpperCase();
		w.replace("X", "x");
		UiKV("Sensor serial number", w);
	}
	SFlush();

	UiGroup("Runtime Information");
	BuildDateTimeString(BootTime, true);
	UiKV("Booted", nowTime);
	UiKV("Up time", GetLiveTime());
	UiKV("Debug mode", debug ? "On" : "Off");
	UiKV("Last notification", EEP.pushenable ? String(pushLast) : String("Notifications are off"));
	UiKV("Last cloud backup", String(cloudLast));
	SFlush();

	UiGroup("Network Information");
	UiKV("Network name", WiFi.SSID());
	UiKV("Signal", quality + " (-" + String(signal) + " dB)");
	UiKV("Reconnects", String(reconnections));
	UiKV("Last Wi-Fi error", "(" + String((int)lastwifierror) + ") " + String(lastwifiresetreason));
	UiKV("IP address", WiFi.localIP().toString());
	UiKV("Gateway", WiFi.gatewayIP().toString());
	UiKV("Subnet mask", WiFi.subnetMask().toString());
	UiKV("DNS 1", WiFi.dnsIP(0).toString());
	UiKV("DNS 2", WiFi.dnsIP(1).toString());
	UiKV("Hostname", String(WiFi.getHostname()));
	UiKV("MAC address", WiFi.macAddress());
	UiKV("Secure port", String(EEP.secureport));

	UiPageEnd();
}

/******************************************************************************************************
** LIVE VALUES (/live) ********************************************************************************
*******************************************************************************************************
* A few hundred bytes of JSON. The main and temperature pages fetch it every 10 seconds and update
* their numbers in place, instead of reloading the whole page.
*/
static void SendLiveJson(void)
{
	char buf[640];							/* about 360 bytes with every time shown; room to spare */
	char tnow[40] = "", tmin[40] = "", tmax[40] = "", tamin[40] = "", tamax[40] = "";
	float mn = EEP.temp_min, mx = EEP.temp_max, amn = EEP.abstemp_min, amx = EEP.abstemp_max;
	float p = 0, ap = 0;

	if (mx > mn) p = constrain((temp - mn) / (mx - mn), 0.0f, 1.0f);
	if (amx > amn) ap = constrain((temp - amn) / (amx - amn), 0.0f, 1.0f);
	if (EEP.showtimeinhtml) {
		BuildDateTimeString(now(), true);			strlcpy(tnow, nowTime, sizeof(tnow));
		BuildDateTimeString(EEP.min_time, true);	strlcpy(tmin, nowTime, sizeof(tmin));
		BuildDateTimeString(EEP.max_time, true);	strlcpy(tmax, nowTime, sizeof(tmax));
		BuildDateTimeString(EEP.absmin_time, true);	strlcpy(tamin, nowTime, sizeof(tamin));
		BuildDateTimeString(EEP.absmax_time, true);	strlcpy(tamax, nowTime, sizeof(tamax));
	}
	int rssi = (WiFi.status() == WL_CONNECTED) ? WiFi.RSSI() : 0;	/* 0 = unknown */
	/* mn/mx = today, amn/amx = all time, sa = 1 when the LED displays show the all time range */
	snprintf(buf, sizeof(buf),
		"{\"t\":\"%.1f\",\"mn\":\"%.1f\",\"mx\":\"%.1f\",\"h\":\"%.1f\",\"h0\":\"%.0f\",\"p\":%.0f,"
		"\"amn\":\"%.1f\",\"amx\":\"%.1f\",\"ap\":%.0f,\"sa\":%d,"
		"\"now\":\"%s\",\"mnt\":\"%s\",\"mxt\":\"%s\",\"amnt\":\"%s\",\"amxt\":\"%s\",\"r\":%d}",
		temp, mn, mx, hum, hum, p * 100, amn, amx, ap * 100, ShowAbsMinMax() ? 1 : 0,
		tnow, tmin, tmax, tamin, tamax, rssi);
	UiNoDelay();
	server.sendHeader(F("Cache-Control"), F("no-store"));
	server.send(200, "application/json", buf);
}

/******************************************************************************************************
** MAIN PAGE (/) **************************************************************************************
*******************************************************************************************************
*/
static void UiAction(const char* title, const char* hint, const char* href, const char* confirmText = nullptr)
{
	webString += F("<a class=\"act\" href=\"");
	webString += href;
	webString += '"';
	if (confirmText) {
		webString += F(" data-confirm=\"");
		webString += confirmText;
		webString += '"';
	}
	webString += F("><span><b>");
	webString += title;
	webString += F("</b><small>");
	webString += hint;
	webString += F("</small></span><i class=\"go\"></i></a>");
}

/* Wi-Fi icon (dot + 4 arcs = 5 levels), the same as in eSolarEdge. Lit by setWifi() in UI_JS. */
static const char WIFI_ICON_SVG[] PROGMEM = "<svg viewBox=\"0 0 24 20\" fill=\"none\" stroke=\"currentColor\" stroke-width=\"2.2\" stroke-linecap=\"round\" aria-hidden=\"true\">"
	"<circle class=\"b\" data-l=\"1\" cx=\"12\" cy=\"18.5\" r=\"1.7\"/>"
	"<path class=\"b\" data-l=\"2\" d=\"M9.17 15.67A4.0 4.0 0 0 1 14.83 15.67\"/>"
	"<path class=\"b\" data-l=\"3\" d=\"M6.70 13.20A7.5 7.5 0 0 1 17.30 13.20\"/>"
	"<path class=\"b\" data-l=\"4\" d=\"M4.22 10.72A11.0 11.0 0 0 1 19.78 10.72\"/>"
	"<path class=\"b\" data-l=\"5\" d=\"M1.75 8.25A14.5 14.5 0 0 1 22.25 8.25\"/></svg>";

/* Script that draws the two LED displays of the sensor (main page only). */
static const char LED_JS[] PROGMEM = R"LEDJS(
(function(){
var L=document.getElementById('led');if(!L)return;
/* segment bits as in the TM1637 and MAX7219 libraries: a=1 b=2 c=4 d=8 e=16 f=32 g=64 dp=128 */
var D=[0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F],MINUS=0x40,DEG=0x63,DEGNEG=0x6B,HUM=0x5C,DP=0x80;
var P=['M10 6l4-4h28l4 4-4 4H14z','M50 8l4 4v32l-4 4-4-4V12z','M50 52l4 4v32l-4 4-4-4V56z','M10 94l4-4h28l4 4-4 4H14z',
'M6 52l4 4v32l-4 4-4-4V56z','M6 8l4 4v32l-4 4-4-4V12z','M10 50l4-4h28l4 4-4 4H14z'];
function svg(m){var w=m.length*66-10,h='<svg viewBox="-4 -2 '+(w+14)+' 104" aria-hidden="true"><g transform="skewX(-5) translate(6 0)">';
for(var i=0;i<m.length;i++){h+='<g transform="translate('+(i*66)+' 0)">';
for(var k=0;k<7;k++)h+='<path class="s'+(m[i]&(1<<k)?' on':'')+'" d="'+P[k]+'"/>';
h+='<circle class="s'+(m[i]&DP?' on':'')+'" cx="60" cy="94" r="4.5"/></g>'}
return h+'</g></svg>'}
/* top display: TM1637 showNumberDecEx(value*10, dots, no leading zero, 3 digits) + symbol in the 4th */
function top(v,sym){var n=Math.round(v*10),neg=n<0,a=Math.abs(n),d=[0,0,0],i,g;
if(n===0)d[2]=D[0];else for(i=2;i>=0;i--){g=a%10;d[i]=(g===0&&a===0)?0:D[g];if(g===0&&a===0&&neg){d[i]=MINUS;neg=false}a=Math.floor(a/10)}
if(sym!==HUM){if(v<0&&v>-1){d[1]=D[0];d[0]=MINUS}if(v>0&&v<1)d[1]=D[0]}
d[1]|=DP;d.push(sym);return d}
/* lower display halves: MAX7219 setChar, right aligned, the dot goes on the digit before it */
function half(v){var s=(+v).toFixed(1),r=[],dot=false,i,c;
for(i=s.length-1;i>=0&&r.length<4;i--){c=s[i];if(c==='.'){dot=true;continue}
r.push((c==='-'?MINUS:D[+c])|(dot?DP:0));dot=false}
while(r.length<4)r.push(0);return r.reverse()}
var st={t:+L.dataset.t,mn:+L.dataset.mn,mx:+L.dataset.mx,h:+L.dataset.h},sh=L.dataset.sh==='1',showH=false;
function draw(){
document.getElementById('ledt').innerHTML=svg(showH?top(st.h,HUM):top(st.t,st.t<-10?DEGNEG:DEG));
document.getElementById('ledmn').innerHTML=svg(half(st.mn));
document.getElementById('ledmx').innerHTML=svg(half(st.mx));
L.setAttribute('aria-label','Now '+st.t.toFixed(1)+' degrees, minimum '+st.mn.toFixed(1)+', maximum '+st.mx.toFixed(1))}
window.ledUpdate=function(d){var a=L.dataset.ab==='1';st={t:parseFloat(d.t),mn:parseFloat(a?d.amn:d.mn),mx:parseFloat(a?d.amx:d.mx),h:parseFloat(d.h)};draw()};
if(sh)setInterval(function(){showH=!showH;draw()},5000);
draw();
})();
)LEDJS";

/* The sensor's displays: current temperature on top, minimum and maximum below. */
static void UiLedDisplays(void)
{
	bool hasHum = (sensortype != SENSOR_DALLAS) || EEP.enablehum;

	webString += F("<section class=\"leds\" id=\"led\" role=\"img\" aria-label=\"Temperatures\" data-t=\"");
	webString += String(temp, 1);
	/* With 24 hour tracking on, the page displays show the all time range.
	   With tracking off they show the range chosen in Setup. */
	bool ab = EEP.minmaxenable || EEP.showabsminmax;
	webString += F("\" data-ab=\"");
	webString += ab ? '1' : '0';
	webString += F("\" data-mn=\"");
	webString += String(ab ? EEP.abstemp_min : EEP.temp_min, 1);
	webString += F("\" data-mx=\"");
	webString += String(ab ? EEP.abstemp_max : EEP.temp_max, 1);
	webString += F("\" data-h=\"");
	webString += String(hum, 1);
	webString += F("\" data-sh=\"");
	webString += (EEP.showhum && hasHum) ? '1' : '0';
	/* only the displays: no captions under them (the page title and the chart below explain them) */
	webString += F("\"><div class=\"ledtop\"><div class=\"ledp\" id=\"ledt\"></div></div>"
		"<div class=\"ledbot\"><div><div class=\"ledp\" id=\"ledmn\"></div></div><div><div class=\"ledp\" id=\"ledmx\"></div></div></div>");
	webString += F("<noscript><p class=\"ledcap\">");
	webString += String(temp, 1);
	webString += F(" &deg;C now, minimum ");
	webString += String(ab ? EEP.abstemp_min : EEP.temp_min, 1);
	webString += F(" &deg;C, maximum ");
	webString += String(ab ? EEP.abstemp_max : EEP.temp_max, 1);
	webString += F(" &deg;C</p></noscript></section><script>");
	webString += LED_JS;
	webString += F("</script>");
}


static void SendMainPage(void)
{
	char ver[32];

	snprintf(ver, sizeof(ver), "%s %d.%d.%d", UI_PRODUCT, MAJOR_VERSION, MINOR_VERSION, PATCH_VERSION);
	String sub = ver;
	sub += F("<span id=\"wifi\" role=\"img\" aria-label=\"Wi-Fi\" title=\"Wi-Fi\" data-rssi=\"");
	sub += (WiFi.status() == WL_CONNECTED) ? String(WiFi.RSSI()) : String("");
	sub += F("\">");
	sub += WIFI_ICON_SVG;
	sub += F("</span>");
	UiPageStart(EEP.description, 0);
	UiTopBar(EEP.description, sub.c_str(), nullptr, false);

	UiLedDisplays();
	UiChart();

	UiAction("Setup", "Sensor, display, schedule, time, SQL logging and backup", "/config");
	UiAction("Temperatures", "Current, minimum and maximum readings", "/nice?mode=1");
	UiAction("Status", "Hardware, network, memory and up time", "/status");
	UiGroup("Maintenance");
	UiAction("Reset minimum and maximum", "Start today's and the all time minimum and maximum over from now", "/reset", "Reset today's and the all time minimum and maximum?");
	UiAction("Backup and restore", "Save your settings to a file or to the cloud", "/maintenance");
	UiAction("Settings hex dump", "The raw settings stored in EEPROM", "/hexdump");

	webString += F("<p class=\"foot\">Reachable at ");
	webString += WiFi.localIP().toString();
	webString += F("</p>");
	UiPageEnd();
}

/******************************************************************************************************
** MAINTENANCE, BACKUP, RESTORE, HEX DUMP AND RESULT PAGES ********************************************
*******************************************************************************************************
*/
static void SendMaintenancePage(void)
{
	UiPageStart(EEP.description, 0);
	UiTopBar(EEP.description, "Backup and restore", nullptr, true);
	UiGroup("Local file");
	UiAction("Download a backup", "Save every setting to a file on this computer", "/backup");
	UiAction("Restore from a file", "Load a backup file and apply it to the sensor", "/restore");
	UiGroup("Cloud copy");
	UiAction("Back up to the cloud", "Send your settings to the FTP server set in Setup", "/cloudbackup");
	UiAction("Restore from the cloud", "Replace the current settings with the cloud copy", "/cloudrestore",
		"Replace the current settings with the cloud copy?");
	UiGroup("Files");
	UiAction("LittleFS files", "List, export and import the files in LittleFS (the chart history)", "/fs");
	UiGroup("Diagnostics");
	UiAction("Settings hex dump", "The raw settings stored in EEPROM", "/hexdump");
	UiPageEnd();
}

static void SendBackupPage(void)
{
	UiPageStart(EEP.description, 0);
	UiTopBar(EEP.description, "Download a backup", "<a class=\"ghost\" href=\"/maintenance\">Back</a>", true);
	webString += F("<div class=\"panel\"><p>Saves every setting of this sensor to one text file. "
		"Load it back later with Restore from a file.</p>"
		"<form method=\"post\" action=\"\" enctype=\"multipart/form-data\">"
		"<input type=\"submit\" name=\"SAVE\" value=\"Download backup\" class=\"btn pri\"></form></div>");
	UiPageEnd();
}

static void SendRestorePage(void)
{
	UiPageStart(EEP.description, 0);
	UiTopBar(EEP.description, "Restore from a file", "<a class=\"ghost\" href=\"/maintenance\">Back</a>", true);
	webString += F("<div class=\"panel\"><p>Choose a backup file made with Download a backup. "
		"Its settings are written to the sensor as soon as the file is uploaded.</p>"
		"<form method=\"post\" action=\"\" enctype=\"multipart/form-data\">"
		"<input type=\"file\" name=\"filename\" accept=\".cnf,.txt,text/plain\" aria-label=\"Backup file\">"
		"<input type=\"submit\" value=\"Upload and restore\" class=\"btn pri\"></form></div>");
	UiPageEnd();
}

static void SendHexdumpPage(void)
{
	UiPageStart(EEP.description, 0);
	UiTopBar(EEP.description, "Settings hex dump", "<a class=\"ghost\" href=\"/maintenance\">Back</a>", true);
	webString += F("<p class=\"lead\" style=\"margin-top:26px\">The raw settings stored in EEPROM, in hex, with the matching text on the right.</p><pre class=\"hex\">");
	HexDumpEEP();
	webString += F("</pre>");
	UiPageEnd();
}

/* A finished-action page. backHref adds a link back, for example to /maintenance. */
static void SendResultPage(const char* title, const char* headline, const char* detail, bool ok, const char* backHref = nullptr)
{
	UiPageStart(EEP.description, 0);
	UiTopBar(EEP.description, title, nullptr, true);
	webString += F("<section class=\"res\"><span class=\"pill");
	webString += ok ? F(" ok\">Done") : F("\">Did not work");
	webString += F("</span><h2>");
	webString += headline;
	webString += F("</h2><p>");
	webString += detail;
	webString += F("</p>");
	if (backHref) {
		webString += F("<a class=\"btn\" href=\"");
		webString += backHref;
		webString += F("\">Back to maintenance</a>");
	}
	webString += F("</section>");
	UiPageEnd();
}

#endif
