/*
 * Passwords, keys and server addresses are not in this file: copy secrets.example.h to secrets.h
 * and fill in your own values. secrets.h is not in the repository (.gitignore).
 */
#include "secrets.h"
#include <esp32/rom/rtc.h>
#include <esp_task_wdt.h>
#include <time.h>
#include <esp_crc.h>
#include <TimeLib.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <ArduinoJson.h>
#include <httpUpdate.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <TelnetSpy.h>
#include <Dusk2Dawn.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <DHT.h>
#include <EEPROM.h>
#include <Ticker.h>
#include <SHA1Builder.h>
#include <Wire.h>
#include <TM1637Display.h>
#include <LedControl.h>
#include <ArduinoFTPClient.h>
#include <MySQL_Connection.h>
#include <MySQL_Cursor.h>
#include <freertos/idf_additions.h>

/******************************************************
******* VERSION NUMBER DEFINITION *********************
*******************************************************
*/

#define MAJOR_VERSION		5
#define MINOR_VERSION		1
#define PATCH_VERSION		3

#define LAN_US				1
#define LAN_NL				2
#define LAN_FR				3

#define READ				0
#define WRITE				1

#define EEPROM_START		0
#define EEPROM_SIGNATURE	0x55AA
#define EEPROM_LAYOUT		500		// number of the settings layout: raise it ONLY when the EEP struct changes (it used to follow the version, so every update reset all settings)


#define latchPin			26
#define clockPin			25 
#define dataPin				27 

#define RESETPIN			0

#define ONE_WIRE_BUS		5
#define SENSOR_PIN			5

#define CLK					18   
#define DIO					19  

#define CPULED				2
#define LED_ON				HIGH
#define LED_OFF				LOW
#define PORT_SPEED			115200

#define SENSOR_DALLAS		1
#define SENSOR_AM2302		0

#define WDT_TIMEOUT			180000
#define NUMBER_OF_CORES 2

#define NIGHT				0
#define DAY					1

#define REMOTE_HUM			""

const uint8_t SEG_DEGREES[] = {
	SEG_A | SEG_B | SEG_F | SEG_G
};
const uint8_t SEG_DEGREES_NEG[] = {
	SEG_A | SEG_B | SEG_F | SEG_G | SEG_D
};
const uint8_t SEG_HUM[] = {
	SEG_C | SEG_D | SEG_E | SEG_G
};
const uint8_t SEG_IP[] = {
	SEG_B | SEG_C ,
	SEG_A | SEG_B | SEG_E | SEG_F | SEG_G
};

const uint8_t UPD_DOTS[] = {
	SEG_B | SEG_C | SEG_D | SEG_E | SEG_F ,
	SEG_A | SEG_B | SEG_E | SEG_F | SEG_G ,
	SEG_B | SEG_C | SEG_D | SEG_E | SEG_G ,
	SEG_A | SEG_B | SEG_C | SEG_E | SEG_F | SEG_G ,
	SEG_D | SEG_E | SEG_F | SEG_G ,
	SEG_A | SEG_D | SEG_E | SEG_F | SEG_F ,
	0, 0
};

const uint8_t SEG_DOTS[] = {
	SEG_G,
	SEG_G,
	SEG_G,
	SEG_G
};

const uint8_t SEG_DONE[] = {
	SEG_A | SEG_D | SEG_G,
	SEG_A | SEG_D | SEG_G,
	SEG_A | SEG_D | SEG_G,
	SEG_A | SEG_D | SEG_G
};

const uint8_t SEG_BOOT[] = {
	SEG_A | SEG_B | SEG_E | SEG_F | SEG_G,
	SEG_E | SEG_G,
	SEG_D | SEG_G
};

const uint8_t DIG_0[] = { SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F | 0x80 };
const uint8_t DIG_M[] = { SEG_G };

struct parameters {
	bool	 blink;
	float	 cor_tmp;
	float	 cor_hum;
	float	 temp_min;
	float	 temp_max;
	time_t	 min_time;
	time_t	 max_time;
	uint16_t secureport;
	uint8_t	 language;
	uint8_t	 lumlow;
	uint8_t	 lumhigh;
	int8_t	 lumadjust;
	bool	 sqlactive;
	bool	 activesensor;
	bool	 enablehum;
	time_t	 lastupdate;
	char	 humserver[41];
	char	 description[41];
	char	 ntpserver[41];
	char	 sqltable[41];
	char	 sqlserver[41];
	char	 sqluser[41];
	char	 sqlpswd[41];
	char	 timezone[41];
	uint8_t	 schedule[24];
	bool	 updatestatus;
	bool	 showhum;
	bool	 resetwifi;
	float	 longitude;
	float	 latitude;
	uint8_t  gmt;
	bool     usesunstatus;
	bool     usedynamicmdns;
	bool	 updateenable;
	bool	 forceupdate;
	bool	 showtimeinhtml;
	bool	 showsuntime;
	char     htmlcolors[6][10];
	char	 ftpuser[41];
	char	 ftppswd[41];
	char	 ftpserver[41];
	/* 24 hour minimum and maximum, as in eClock32. temp_min / temp_max above are "today". */
	float	 abstemp_min;			// all time
	float	 abstemp_max;
	time_t	 absmin_time;
	time_t	 absmax_time;
	bool	 showabsminmax;			// with tracking off: show the all time range instead of today's
	bool	 minmaxenable;			// restart today's range every day at 23:59, daily summary to SQL
	bool	 saveminmaxsql;			// add min and max columns to the 5 minute SQL rows
	char	 sqltableM[41];			// table for the daily summary (min, max, average, count)
	/* Pushover notifications, see Notify.h */
	bool	 pushenable;
	bool	 pushhighon;			// notify above pushhigh
	bool	 pushlowon;				// notify below pushlow
	bool	 pushrecover;			// also notify when the temperature is back inside the limit
	float	 pushhigh;
	float	 pushlow;
	uint16_t pushrepeat;			// minutes between repeats while beyond the limit, 0 = only once
	char	 pushuser[41];			// Pushover user key
	char	 pushtoken[41];			// Pushover application API token
	char	 pushsound[21];			// empty = the default sound of the account
	int16_t  signature;
};

parameters EEP;


const char* PROGMEM WiFiErrors[] = {
	"None",	"Unspecified","Authentication expired","Authentication leaved","Association expired",
	"Too many associations","Not authenticated","Not associated","Leaved association","Association not authentified",
	"Bad powercap","Bad superchannel disaccosiation","","IE Invalid","Misc failure","4 way handshake failure",
	"Group key timeout","IE in 4 way differs","Group cypher invalid","Pairwise cypher invalid","AKMP Invalid",
	"Unsupported RSN IE version","Invalid RSN IE caption","802.1X Authentication failed","Cipher suite rejected",
	"Beacon timeout","No Access point found","Authentication failure","Association failure","Handshake timeout" };



unsigned long Pmillis;
uint32_t	freeheap;

uint16_t	Bootuptime_day;
uint8_t		Bootuptime_hour;
uint8_t		Bootuptime_min;
time_t		BootTime;

uint8_t		daylightsavingstate;

uint32_t	chipId = 0;
uint16_t	WifiReconnections = 0;

bool		debug = false;
bool		allowblink = true;
bool		updateconfig = false;
bool		displaytoggle = false;
bool		WiFiErrorReportingArmed = false;
bool		sunstatus;

int8_t		sunrisehour;
int8_t		sunriseminute;
int8_t		sunsethour;
int8_t		sunsetminute;

int16_t		sunset;
int16_t		sunrise;
int16_t		PreviousMinut;
int16_t		PreviousSecond;
int16_t		sensortype;
int16_t		reconnections;
int16_t		wifierror;
int16_t		LastWifiError;
int16_t		lastwifierror;
uint16_t    EEPsignature;
uint16_t	counter = 0;

float		temp, hum;
float		temp_prev, hum_prev;
float		fi, fj, fk;

time_t		tme;

String		WorkString;
String		webString;
String		Parameter;
String		Value;
String		fileString;

char		Hostname[41];
char		arrayToStore[41];
char		datetimedsp[41];
char		RequestString[256];
char		nowTime[40];
char		subject[80];
char		workChar[80];
char		SavedSSID[40];
char		SavedPWD[40];
char		wifiresetreason[40];
char		lastwifiresetreason[40];
char		mDNSname[80];
char		MyID[100];		// "eSENSOR32_xxxxxx[Name] 5.1.1": user agent for the update and cloud servers
char		sunrisetime[] = "00:00";
char		sunsettime[] = "00:00";
char		WifiResetReason[40];
char		LastWifiResetReason[40] = "None";

IPAddress	ip;

TM1637Display		display(CLK, DIO);
LedControl			LB = LedControl(dataPin, clockPin, latchPin, 1);

OneWire				oneWire(ONE_WIRE_BUS);
DallasTemperature	sensors(&oneWire);
DeviceAddress		Thermometer;

DHT					dht(SENSOR_PIN, AM2302);

WebServer			server(80);
WebServer			secure(EEP.secureport);

WiFiClient			client;
HTTPClient			update;
HTTPClient			http;

Ticker				ticker;
Ticker				live;

TelnetSpy			SerialAndTelnet;

/*
 * TELNET is a small wrapper that takes a lock around every write, because the network
 * worker task (core 0), loop() (core 1) and the Wi-Fi events all print debug output.
 */
SemaphoreHandle_t	logMutex = NULL;
class LockedLog : public Stream {
public:
	size_t write(uint8_t c) override { return write(&c, 1); }
	size_t write(const uint8_t* b, size_t n) override {
		if (logMutex) xSemaphoreTakeRecursive(logMutex, portMAX_DELAY);
		size_t r = SerialAndTelnet.write(b, n);
		if (logMutex) xSemaphoreGiveRecursive(logMutex);
		return r;
	}
	int available() override { return 0; }
	int read() override { return -1; }
	int peek() override { return -1; }
	using Print::write;
};
LockedLog			SafeLog;
#define TELNET  SafeLog

WiFiClient			cmd;
WiFiClient			data;
FTPClient			ftpclient(cmd, data);

MySQL_Connection	conn(&client);
MySQL_Cursor* cursor;

esp_task_wdt_config_t twdt_config = {
		.timeout_ms = WDT_TIMEOUT,
		.idle_core_mask = (1 << NUMBER_OF_CORES) - 1,
		.trigger_panic = true
};

uint32_t	sketchSpace = 0;		// read once at boot, see SendStatusPage()
uint32_t	sketchUsed = 0;

/*
 * Network worker. SQL logging, cloud backup / restore and the update check talk to servers on the
 * internet and can take seconds. They now run in their own task on core 0, so loop() keeps answering
 * web requests. loop() only posts a job (NetJob) and goes on.
 */
#define JOB_SQL_LOG			(1UL << 0)
#define JOB_SQL_CONFIG		(1UL << 1)
#define JOB_UPDATE			(1UL << 2)
#define JOB_UPDATE_FORCED	(1UL << 3)
#define JOB_CLOUD_SYNC		(1UL << 4)
#define JOB_SQL_DAY			(1UL << 5)	// daily summary (min, max, average, count) into sqltableM
#define JOB_PUSH			(1UL << 6)	// send the queued Pushover notifications
#define JOB_CLOUD_SAVE		(1UL << 7)	// upload the backup (.cnf) to the cloud now

TaskHandle_t		netTask = NULL;
SemaphoreHandle_t	netMutex = NULL;	// network clients, fileString, workChar, WorkString, Parameter, Value
SemaphoreHandle_t	eepMutex = NULL;	// EEPROM library
volatile time_t		jobTime = 0;		// now() when the job was posted, so the worker never calls TimeLib
volatile bool		updating = false;	// firmware download running, loop() leaves the displays alone

#define NET_LOCK()		xSemaphoreTakeRecursive(netMutex, portMAX_DELAY)
#define NET_UNLOCK()	xSemaphoreGiveRecursive(netMutex)

/* The cloud copy is what a sensor restores when its settings are reset (a new settings layout, EEPROM_LAYOUT),
   so it is kept current: 1 minute after settings change, daily at 04:08 and just before an update. */
volatile bool	cloudDirty = false;
uint32_t		cloudDirtyMs = 0;
char			cloudLast[60] = "None since boot";
/* false after a reset to defaults whose cloud restore failed: the automatic backups then stay off, so the
   defaults can never overwrite a good cloud copy. Saving settings or a successful restore sets it again. */
bool			cloudTrusted = true;
bool			settingsReset = false;

String		uploadLine;			// restore from a file: the line still being received
int			uploadCount = 0;		// settings read from the uploaded file

bool		sensorPending = false;	// a DS18B20 conversion is running (non-blocking read)
uint32_t	sensorStart = 0;
uint8_t		sensorFails = 0;

static void NetJob(uint32_t jobs);
static void NetWorker(void* arg);
static void SensorStart(void);
static void SensorPoll(void);
static void SensorDone(void);
static void ReadSensor(bool blocking);
static void ResetMinMax(bool all);
static bool ShowAbsMinMax(void);
static float DispMin(void);
static float DispMax(void);
static bool writeToSQL(int humidity_mode);
static bool writeDayToSQL(void);
static bool SaveConfigToCloud(bool request);
static bool ProcessConfigLine(String line);
static int ProcessConfigText(const String& text);
static void NoteCloud(bool ok, time_t when);

#include "SetupPage.h"
#include "History.h"
#include "Notify.h"
#include "InfoPages.h"
#define FSB_UITHEME							// /fs pages in the same look as the other pages
#include "FsBackup.h"						// /fs: export and import of all LittleFS files

/******************************************************
******* SETUP *****************************************
*******************************************************
*/
void setup(void) {

	WiFiManager wifiManager;

	logMutex = xSemaphoreCreateRecursiveMutex();
	netMutex = xSemaphoreCreateRecursiveMutex();
	eepMutex = xSemaphoreCreateRecursiveMutex();

	esp_task_wdt_deinit();
	esp_task_wdt_init(&twdt_config);
	esp_task_wdt_add(NULL);

	updateconfig = true;						// force config updates to certain nodes
	debug = true;

	sprintf(workChar, "eSENSOR32 (ESP32) Version %d.%d.%d\n\r", MAJOR_VERSION, MINOR_VERSION, PATCH_VERSION);
	SerialAndTelnet.setWelcomeMsg(workChar);
	SerialAndTelnet.setCallbackOnConnect(telnetConnected);
	SerialAndTelnet.setCallbackOnDisconnect(telnetDisconnected);
	SerialAndTelnet.setBufferSize(512);
	SerialAndTelnet.setDebugOutput(false);
	Serial.setTxBufferSize(2048);				// debug prints go to a buffer instead of waiting for the UART
	SerialAndTelnet.begin(PORT_SPEED);
	SerialAndTelnet.flush();

	EEPsignature = EEPROM_SIGNATURE + EEPROM_LAYOUT;	// 500 gives the same value as version 5.0.0 had, so updating from 5.0.0 keeps the settings

	for (int i = 0; i < 17; i = i + 8) {
		chipId |= ((ESP.getEfuseMac() >> (40 - i)) & 0xff) << i;
	};
	sprintf(Hostname, "eSENSOR32_%06lX", chipId);

	TELNET.printf("\r\n\r\n\r\nStartup Code: Sensor hostname = %s\r\n", Hostname);
	TELNET.print("Startup Code: Booting version = " + String(MAJOR_VERSION) + "." + String(MINOR_VERSION) + "." + String(PATCH_VERSION) + "\r\n");
	TELNET.printf("Startup Code: Chip Speed : %d mHZ\r\n", ESP.getCpuFreqMHz());
	TELNET.printf("Startup Code: Chip model : %s\r\n", ESP.getChipModel());
	TELNET.printf("Startup Code: Chip info : %s.%d\r\n", ESP.getCoreVersion(), ESP.getChipRevision());
	TELNET.printf("Startup Code: Chip cores : %d\r\n", ESP.getChipCores());
	TELNET.printf("Startup Code: Chip SDK : %s\r\n", ESP.getSdkVersion());

	if (HandleEEPROM(READ)) {
		if (debug) 	TELNET.println(F("Startup Code: Reset full EEP storage"));
		settingsReset = true;
		memset(&EEP, 0, sizeof(EEP));
		ClearEEPROM();
		EEP.signature = EEPsignature;
		EEP.cor_tmp = 0;
		EEP.cor_hum = 0;
		EEP.temp_min = 100;
		EEP.temp_max = -100;
		EEP.min_time = now();
		EEP.max_time = now();
		EEP.abstemp_min = 100;
		EEP.abstemp_max = -100;
		EEP.absmin_time = now();
		EEP.absmax_time = now();
		EEP.showabsminmax = false;
		EEP.minmaxenable = false;
		EEP.saveminmaxsql = false;
		strcpy(EEP.sqltableM, "sensors.demoM");
		EEP.pushenable = false;
		EEP.pushhighon = true;
		EEP.pushlowon = true;
		EEP.pushrecover = true;
		EEP.pushhigh = 30;
		EEP.pushlow = 0;
		EEP.pushrepeat = 60;
		strcpy(EEP.pushtoken, SECRET_PUSH_TOKEN);		// Pushover application token (secrets.h)
		strcpy(EEP.pushuser, SECRET_PUSH_USER);
		strcpy(EEP.pushsound, "");
		EEP.blink = true;
		EEP.language = LAN_US;
		EEP.lumlow = 0;
		EEP.lumhigh = 2;
		EEP.lumadjust = 0;
		EEP.sqlactive = false;
		EEP.activesensor = false;
		EEP.enablehum = false;
		EEP.secureport = 1060;
		EEP.usedynamicmdns = false;
		EEP.updateenable = true;
		EEP.forceupdate = false;
		EEP.updatestatus = true;
		EEP.showhum = false;
		EEP.resetwifi = false;
		EEP.showhum = false;
		EEP.usesunstatus = true;
		EEP.longitude = 51.128460;
		EEP.latitude = 2.695666;
		EEP.gmt = 1;
		EEP.showtimeinhtml = true;
		EEP.showsuntime = true;
		strcpy(EEP.htmlcolors[0], "#808080");
		strcpy(EEP.htmlcolors[1], "#ff8000");
		strcpy(EEP.htmlcolors[2], "#00ff00");
		strcpy(EEP.htmlcolors[3], "#0000ff");
		strcpy(EEP.htmlcolors[4], "#ff0000");
		strcpy(EEP.htmlcolors[5], "#ff8040");
		for (int lp = 0; lp < 24; lp++) EEP.schedule[lp] = 1;
		strcpy(EEP.humserver, "");
		strcpy(EEP.description, "New eSensor");
		strcpy(EEP.ntpserver, "ntp.belnet.be");
		strcpy(EEP.sqlserver, SECRET_SQL_SERVER);
		strcpy(EEP.sqltable, "sensors.demo");
		strcpy(EEP.sqluser, SECRET_SQL_USER);
		strcpy(EEP.sqlpswd, SECRET_SQL_PASSWORD);
		strcpy(EEP.timezone, "CET-1CEST,M3.5.0,M10.5.0/3");
		strcpy(EEP.ftpserver, SECRET_FTP_SERVER);
		strcpy(EEP.ftpuser, SECRET_FTP_USER);
		strcpy(EEP.ftppswd, SECRET_FTP_PASSWORD);
		HandleEEPROM(WRITE);
	};
	strcpy(SavedSSID, "");
	strcpy(SavedPWD, "");
	if (updateconfig) {
		SetSpecificNodeParameters();
		HandleEEPROM(WRITE);
	};
	LB.shutdown(0, false);
	LB.clearDisplay(0);
	LB.setIntensity(0, 7);
	delay(100);
	display.setBrightness(7, true);
	display.clear();
	LB.setChar(0, 7, 8, false);
	LB.setLed(0, 7, 1, false);
	LB.setLed(0, 7, 2, false);
	LB.setChar(0, 6, 6, false);
	LB.setLed(0, 6, 1, false);
	LB.setLed(0, 6, 6, false);
	LB.setChar(0, 5, 6, false);
	LB.setLed(0, 5, 1, false);
	LB.setLed(0, 5, 6, false);
	LB.setChar(0, 4, 6, false);
	LB.setLed(0, 4, 1, false);
	LB.setLed(0, 4, 3, false);
	LB.setChar(0, 2, MAJOR_VERSION, true);
	LB.setChar(0, 1, MINOR_VERSION, true);
	LB.setChar(0, 0, PATCH_VERSION, false);
	BootProgress(0);
	pinMode(CPULED, OUTPUT);             // Status LED output pin on micro controller
	digitalWrite(CPULED, LED_ON);        // LED ON
	pinMode(RESETPIN, INPUT_PULLUP);     // Input Pin to force reset connected to Flash button
	WiFi.mode(WIFI_STA);
	WiFi.persistent(true);
	BootProgress(1);
	if (strcmp(SavedSSID, "") != 0) {
		wifiManager.preloadWiFi(SavedSSID, SavedPWD);
		if (debug) {
			TELNET.printf("Startup Code: Preset SSID = %s\r\n", SavedSSID);
			TELNET.printf("Startup Code: Preset password = %s\r\n", SavedPWD);
		};
	};
	wifiManager.setDebugOutput(debug);
	wifiManager.setClass("invert");
	wifiManager.setConfigPortalTimeout(180);
	wifiManager.setWiFiAutoReconnect(true);
	wifiManager.setShowStaticFields(false);
	wifiManager.setShowDnsFields(false);
	wifiManager.setCleanConnect(true);
	wifiManager.setConnectTimeout(300);
	wifiManager.setConnectRetries(20);
	wifiManager.setHostname(Hostname);
	if (EEP.resetwifi == 1) {
		wifiManager.resetSettings();
		EEP.resetwifi = 0;
		HandleEEPROM(WRITE);
	}
	wifiManager.setAPCallback(configModeCallback);
	if (!wifiManager.autoConnect("eSENSOR32-SETUP")) {
		ESP.restart();
	};
	WiFi.setSleep(false);						// no modem sleep: web replies no longer wait for the next beacon
	BootProgress(1);
	setSyncProvider(timesyncer);
	setSyncInterval(30);
	if (debug) TELNET.println("Startup Code: Waiting for time sync.");
	while (timeStatus() != timeSet) {
		delay(100);
		counter++;
		if (counter > 300) { // Timeout after 30 seconds
			if (debug) TELNET.println("Startup Code: Time sync failed.");
			break;
		};
	};
	if (debug && counter < 300) TELNET.println("Startup Code: Time sync done.");
	BootProgress(2);
	BootTime = now();
	StartupLiveTime();
	CheckSunSetSunRise();

	strcpy(SavedSSID, wifiManager.getWiFiSSID(true).c_str());
	strcpy(SavedPWD, wifiManager.getWiFiPass(true).c_str());

	WiFi.onEvent(WiFiStationConnected, WiFiEvent_t::ARDUINO_EVENT_WIFI_STA_CONNECTED);
	WiFi.onEvent(WiFiGotIP, WiFiEvent_t::ARDUINO_EVENT_WIFI_STA_GOT_IP);
	WiFi.onEvent(WiFiStationDisconnected, WiFiEvent_t::ARDUINO_EVENT_WIFI_STA_DISCONNECTED);

	sensors.begin();
	if (sensors.getDeviceCount() >= 1) {
		sensors.getAddress(Thermometer, 0);
		WorkString = "0x";
		for (int t = 0; t < 8; t++) {
			WorkString += String(Thermometer[t], HEX);
		};
		WorkString.toUpperCase();
		WorkString.replace("X", "x");
		if (debug) TELNET.printf("Dallas sensor address 0 = %s\r\n", WorkString.c_str());
		sensors.setResolution(Thermometer, 12);
		sensortype = SENSOR_DALLAS;
	}
	else {
		dht.begin();
		sensortype = SENSOR_AM2302;
	};

	strcpy(mDNSname, "eSENSOR32[");
	strcat(mDNSname, EEP.description);
	strcat(mDNSname, "]");

	/* user agent for every request to the update server (version check, .bin download, cloud backup requests):
	   the installed version is added, so the server log shows which version each sensor runs */
	snprintf(MyID, sizeof(MyID), "%s[%s] %d.%d.%d", Hostname, EEP.description, MAJOR_VERSION, MINOR_VERSION, PATCH_VERSION);

	MDNS.begin(Hostname);
	MDNS.setInstanceName(mDNSname);

	MDNS.addService("http", "tcp", 80);
	MDNS.addServiceTxt("http", "tcp", F("Version"), String(MAJOR_VERSION) + "." + String(MINOR_VERSION) + "." + String(PATCH_VERSION));
	MDNS.addServiceTxt("http", "tcp", F("Manufacturer"), "WOEPER");
	MDNS.addServiceTxt("http", "tcp", F("MAC address"), WiFi.macAddress());
	MDNS.addServiceTxt("http", "tcp", F("SDK version"), String(ESP.getSdkVersion()));
	MDNS.addServiceTxt("http", "tcp", F("Temperature sensor"), (sensortype == SENSOR_DALLAS) ? F("DS18B20") : F("AM2302"));
	MDNS.addServiceTxt("http", "tcp", F("Active Sensor"), EEP.activesensor ? F("Yes") : F("No"));
	BuildDateTimeString(BootTime, false);
	MDNS.addServiceTxt("http", "tcp", F("Boot Time"), nowTime);
	if (EEP.activesensor == true) {
		MDNS.addService("esensor", "tcp", EEP.secureport);
		MDNS.addServiceTxt("esensor", "tcp", "Port", String(EEP.secureport));
		MDNS.addServiceTxt("esensor", "tcp", "Status", "Active");
	};

	sketchSpace = ESP.getFreeSketchSpace();
	sketchUsed = ESP.getSketchSize();

	server.begin(80);
	secure.begin(EEP.secureport);

	ArduinoOTA.setHostname(Hostname);
	ArduinoOTA.setPasswordHash(SECRET_OTA_PASSWORD_HASH);
	ArduinoOTA.begin();
	if (debug) TELNET.println("Startup Code: OTA service crash recovery timeslot started.");
	for (int loop = 0; loop < 20; loop++) {		  // Try update OTA in case of crash loop
		ArduinoOTA.handle();
		delay(250);
	};
	if (debug) TELNET.println("Startup Code: OTA service timeslot ended.");
	BootProgress(3);
	display.clear();
	SetLED(false);
	ip = WiFi.localIP();
	display.setSegments(SEG_IP, 2, 0);
	delay(1000);
	for (int i = 0; i < 4; i++) {
		display.showNumberDec(ip[i], false, 4, 0);
		delay(1000);
	};
	display.clear();
	BootProgress(4);
	HistBegin();								// 24 hour history for the chart on the main page (RAM + LittleFS)
	FsBackupBegin(server, HistSave);			// /fs, /fs/export, /fs/import (saves the chart history first on export)
	PushBegin();								// Pushover notification queue
	ReadSensor(true);
	if ((sensortype == SENSOR_DALLAS) && EEP.enablehum) GetHumidity();
	Pmillis = millis();
	http.setReuse(false);
	update.setReuse(false);
	PreviousMinut = minute();
	PreviousSecond = second();
	reconnections = 0;
	digitalWrite(CPULED, LED_OFF);

	if (EEP.updatestatus) {
		EEP.lastupdate = now();
		if (RestoreConfigFromCloud(false) == false) {
			HandleEEPROM(WRITE);
			if (settingsReset) {
				cloudTrusted = false;				// running on defaults: do not let them replace the cloud copy
				strcpy(cloudLast, "Off: restore failed after a reset, save Setup once");
			};
		};
	};
	BootProgress(5);
	Displaylummode();
	DisplayTempToSegment();
	DisplayMinMaxToSegment();

	// ****************************************************   END OF SETUP ***************************

	/******************************************************
	******* URL LIST FOR PORT 1060 ************************
	*******************************************************
	*/

	secure.on("/tmp", []() {
		SetLED(true);
		DebugInfo("tmp", true);
		sprintf(RequestString, "%.1f", temp);
		secure.send(200, "text/plain", RequestString);
		SetLED(false);
	});
	secure.on("/hum", []() {
		SetLED(true);
		DebugInfo("hum", true);
		sprintf(RequestString, "%.1f", hum);
		secure.send(200, "text/plain", RequestString);
		SetLED(false);
	});
	secure.on("/all", []() {
		SetLED(true);
		DebugInfo("all", true);
		sprintf(RequestString, "%.1f|%.1f|%.1f|%.1f|%s", temp, EEP.temp_min, EEP.temp_max, hum, EEP.description);
		secure.send(200, "text/plain", RequestString);
		SetLED(false);
	});
	secure.on("/json", []() {
		JsonDocument doc;
		SetLED(true);
		DebugInfo("json", true);
		doc["hostname"] = Hostname;
		doc["description"] = EEP.description;
		doc["cur_temp"] = String(temp, 1);
		doc["cur_hum"] = String(hum, 1);
		doc["min_temp"] = String(EEP.temp_min, 1);
		BuildDateTimeString(EEP.min_time, false);
		doc["min_time"] = String(nowTime);
		doc["max_temp"] = String(EEP.temp_max, 1);
		BuildDateTimeString(EEP.max_time, false);
		doc["max_time"] = String(nowTime);
		char jbuf[512];								// own buffer: RequestString (256) was too small with a long name
		serializeJsonPretty(doc, jbuf, sizeof(jbuf));
		secure.send(200, "text/plain", jbuf);
		SetLED(false);
	});

	/******************************************************
	******* URL LIST FOR PORT 80 **************************
	*******************************************************
	*/
	server.on("/tmp", []() {
		SetLED(true);
		DebugInfo("tmp", false);
		sprintf(RequestString, "%.1f", temp);
		server.send(200, "text/plain", RequestString);
		SetLED(false);
	});
	server.on("/hum", []() {
		SetLED(true);
		DebugInfo("hum", false);
		sprintf(RequestString, "%.1f", hum);
		server.send(200, "text/plain", RequestString);
		SetLED(false);
	});
	server.on("/all", []() {
		SetLED(true);
		DebugInfo("all", false);
		sprintf(RequestString, "%.1f|%.1f|%.1f|%.1f|%s", temp, EEP.temp_min, EEP.temp_max, hum, EEP.description);
		server.send(200, "text/plain", RequestString);
		SetLED(false);
	});
	UiRegisterAssets();							// /ui.css, /setup.css, /setup.js, /favicon.ico
	server.on("/hexdump", []() {
		SetLED(true);
		HandleEEPROM(READ);
		SendHexdumpPage();
		SetLED(false);
	});
	server.on("/config", []() {
		SetLED(true);
		SendSetupPage();
		SetLED(false);
	});
	server.on("/status", []() {
		SetLED(true);
		SendStatusPage();
		SetLED(false);
	});
	server.on("/reset", []() {
		SetLED(true);
		if (timeStatus() == timeSet) {
			ResetMinMax(true);
			SendResultPage("Minimum and maximum", "Minimum and maximum are reset", "They start again from the current temperature.", true);
		}
		else {
			SendResultPage("Minimum and maximum", "Not reset", "The sensor has no time sync yet.", false);
		};
		SetLED(false);
	});
	server.on("/hist", []() {
		HistSendJson((sensortype == SENSOR_AM2302) || EEP.enablehum);
	});
	server.on("/pushtest", []() {			// Setup, Notifications: "Send a test" (uses the saved settings)
		char m[120];
		snprintf(m, sizeof(m), "Test from %s: the temperature is now %.1f \xC2\xB0""C.", EEP.description, temp);
		NET_LOCK();
		bool ok = PushSend(m, now());
		NET_UNLOCK();
		UiNoDelay();
		server.send(ok ? 200 : 500, "text/plain", ok ? "OK" : pushLast);
	});
	server.on("/live", []() {
		SendLiveJson();
	});
	server.on("/nice", []() {
		SetLED(true);
		SendTemperaturePage();
		SetLED(false);
	});
	server.on("/", []() {
		SetLED(true);
		SendMainPage();
		SetLED(false);
	});
	server.on("/maintenance", []() {
		SetLED(true);
		SendMaintenancePage();
		SetLED(false);
	});
	server.on("/cloudrestore", []() {
		SetLED(true);
		NET_LOCK();
		bool ok = RestoreConfigFromCloud(false);
		NET_UNLOCK();
		if (ok) cloudTrusted = true;
		if (ok)
			SendResultPage("Restore from the cloud", "Cloud restore finished", "Settings from the cloud copy are now stored on the sensor.", true, "/maintenance");
		else
			SendResultPage("Restore from the cloud", "Cloud restore failed", "Check the FTP settings in Setup, under Backup.", false, "/maintenance");
		SetLED(false);
	});
	server.on("/cloudbackup", []() {
		SetLED(true);
		NET_LOCK();
		bool ok = SaveConfigToCloud(false);
		NoteCloud(ok, now());
		NET_UNLOCK();
		if (ok) cloudDirty = false;
		if (ok)
			SendResultPage("Back up to the cloud", "Cloud backup finished", "Your settings were sent to the cloud.", true, "/maintenance");
		else
			SendResultPage("Back up to the cloud", "Cloud backup failed", "Check the FTP settings in Setup, under Backup.", false, "/maintenance");
		SetLED(false);
	});
	server.on("/restore", HTTP_GET, []() {
		SetLED(true);
		SendRestorePage();
		SetLED(false);
	});
	server.on("/restore", HTTP_POST, []() {
		SetLED(true);
		char msg[90];
		if (uploadCount > 0) {
			snprintf(msg, sizeof(msg), "%d settings from the file are now stored on the sensor.", uploadCount);
			SendResultPage("Restore from a file", "Restore complete", msg, true, "/maintenance");
		}
		else SendResultPage("Restore from a file", "Nothing restored", "The file holds no settings. Choose a file made with Download a backup.", false, "/maintenance");
		SetLED(false);
	}, []() {
		/* The web server hands over an upload in pieces of about 1.4 KB (UPLOAD_FILE_WRITE). A line can be
		   split over two pieces, so the unfinished line is kept in uploadLine until its '\n' arrives. */
		HTTPUpload& upload = server.upload();
		if (upload.status == UPLOAD_FILE_START) {
			uploadLine = "";
			uploadCount = 0;
		}
		else if (upload.status == UPLOAD_FILE_WRITE) {
			NET_LOCK();
			for (size_t i = 0; i < upload.currentSize; i++) {
				char c = (char)upload.buf[i];
				if (c == '\n') {
					if (ProcessConfigLine(uploadLine)) uploadCount++;
					uploadLine = "";
				}
				else if (uploadLine.length() < 300) uploadLine += c;
			};
			NET_UNLOCK();
		}
		else if (upload.status == UPLOAD_FILE_END) {
			NET_LOCK();
			if (uploadLine.length() && ProcessConfigLine(uploadLine)) uploadCount++;
			uploadLine = "";
			NET_UNLOCK();
			if (uploadCount > 0) {
				HandleEEPROM(WRITE);
				cloudTrusted = true;
				cloudDirty = true;
				cloudDirtyMs = millis();
			};
		};
	});
	server.on("/backup", HTTP_GET, []() {
		SetLED(true);
		SendBackupPage();
		SetLED(false);
	});
	server.on("/backup", HTTP_POST, []() {
		SetLED(true);
		NET_LOCK();
		BuildConfig();
		sprintf(workChar, "attachment; filename=%s.cnf", Hostname);
		server.sendHeader("Content-Disposition", workChar);
		UiNoDelay();
		server.send(200, "application/text", fileString);
		fileString.clear();
		NET_UNLOCK();
		SetLED(false);
	});
	server.on("/setup", []() {
		int argnumb = 0;
		int offset;
		bool ajax = server.hasArg("ajax");			// the setup page saves in the background and only needs "OK"
		SetLED(true);
		do {
			const String name = server.argName(argnumb);
			const String val = server.arg(argnumb);
			if (debug) {
				TELNET.print(F("SETUP:  |"));
				TELNET.print(name);
				TELNET.print("|=|");
				TELNET.print(val);
				TELNET.println("|");
			};
			if (name == "sqlactive") 		EEP.sqlactive = val.toInt();
			if (name == "enablehum") 		EEP.enablehum = val.toInt();
			if (name == "language")			EEP.language = val.toInt();
			if (name == "lumhigh") 			EEP.lumhigh = val.toInt();
			if (name == "lumlow") 			EEP.lumlow = val.toInt();
			if (name == "lumadjust") 		EEP.lumadjust = val.toInt();
			if (name == "access")			EEP.blink = val.toInt();
			if (name == "tmpcor") 			EEP.cor_tmp = val.toFloat();
			if (name == "humcor") 			EEP.cor_hum = val.toFloat();
			if (name == "secureport")		EEP.secureport = val.toInt();
			if (name == "showhum")			EEP.showhum = val.toInt();
			if (name == "resetwifi")			EEP.resetwifi = val.toInt();
			if (name == "longitude") 	    EEP.longitude = val.toFloat();
			if (name == "latitude") 	        EEP.latitude = val.toFloat();
			if (name == "gmt")           	EEP.gmt = val.toInt();
			if (name == "usesunstatus")     	EEP.usesunstatus = val.toInt();
			if (name == "usedynamicmdns")	EEP.usedynamicmdns = val.toInt();
			if (name == "updateenable")		EEP.updateenable = val.toInt();
			if (name == "forceupdate")		EEP.forceupdate = val.toInt();
			if (name == "showtimeinhtml")	EEP.showtimeinhtml = val.toInt();
			if (name == "showsuntime")		EEP.showsuntime = val.toInt();
			if (name == "ftpserver") 		val.toCharArray(EEP.ftpserver, sizeof(EEP.ftpserver));
			if (name == "ftpuser") 			val.toCharArray(EEP.ftpuser, sizeof(EEP.ftpuser));
			if (name == "ftppswd") 			val.toCharArray(EEP.ftppswd, sizeof(EEP.ftppswd));
			if (name == "humserver")			val.toCharArray(EEP.humserver, sizeof(EEP.humserver));
			if (name == "ntp")				val.toCharArray(EEP.ntpserver, sizeof(EEP.ntpserver));
			if (name == "tz")				val.toCharArray(EEP.timezone, sizeof(EEP.timezone));
			if (name == "title") 			val.toCharArray(EEP.description, sizeof(EEP.description));
			if (name == "sqltable") 			val.toCharArray(EEP.sqltable, sizeof(EEP.sqltable));
			if (name == "sqluser") 			val.toCharArray(EEP.sqluser, sizeof(EEP.sqluser));
			if (name == "sqlpswd") 			val.toCharArray(EEP.sqlpswd, sizeof(EEP.sqlpswd));
			if (name == "sqlserver") 		val.toCharArray(EEP.sqlserver, sizeof(EEP.sqlserver));
			if (name == "sqltableM") 		val.toCharArray(EEP.sqltableM, sizeof(EEP.sqltableM));
			if (name == "minmaxenable")		EEP.minmaxenable = val.toInt();
			if (name == "saveminmaxsql")	EEP.saveminmaxsql = val.toInt();
			if (name == "showabsminmax")	EEP.showabsminmax = val.toInt();
			if (name == "pushenable")		EEP.pushenable = val.toInt();
			if (name == "pushhighon")		EEP.pushhighon = val.toInt();
			if (name == "pushlowon")		EEP.pushlowon = val.toInt();
			if (name == "pushrecover")		EEP.pushrecover = val.toInt();
			if (name == "pushhigh")			EEP.pushhigh = val.toFloat();
			if (name == "pushlow")			EEP.pushlow = val.toFloat();
			if (name == "pushrepeat")		EEP.pushrepeat = val.toInt();
			if (name == "pushuser")			val.toCharArray(EEP.pushuser, sizeof(EEP.pushuser));
			if (name == "pushtoken")		val.toCharArray(EEP.pushtoken, sizeof(EEP.pushtoken));
			if (name == "pushsound")		val.toCharArray(EEP.pushsound, sizeof(EEP.pushsound));
			if (name.startsWith("hcolor")) {
				int ci = name.charAt(6) - '0';
				if (ci >= 0 && ci < 6) val.toCharArray(EEP.htmlcolors[ci], sizeof(EEP.htmlcolors[0]));
			};
			if (name.charAt(0) == 'H') {
				if (sscanf(name.c_str(), "H%d", &offset) == 1 && offset >= 0 && offset < 24)
					EEP.schedule[offset] = val.toInt();
			};
			if (name == "activesensor") {
				EEP.activesensor = val.toInt();
				MDNS.addServiceTxt("http", "tcp", F("Active Sensor"), EEP.activesensor ? F("Yes") : F("No"));
			};
			if (name == "reboot") {
				if (val.toInt() == 1) {
					HandleEEPROM(WRITE);
					if (ajax) {
						UiNoDelay();
						server.send(200, "text/plain", "OK");
					}
					else SendResultPage("Restart", "Restarting the sensor", "It is back in about 15 seconds.", true);
					if (cloudDirty) {				// a change from just before the restart: back it up now
						NET_LOCK();
						NoteCloud(SaveConfigToCloud(false), now());
						NET_UNLOCK();
						cloudDirty = false;
					};
					HistSave();
					delay(1000);
					ESP.restart();
				};
			};
		} while (argnumb++ < (server.args() - 1));
		HandleEEPROM(WRITE);
		cloudTrusted = true;
		cloudDirty = true;							// cloud copy follows in 1 minute
		cloudDirtyMs = millis();
		if (ajax) {
			UiNoDelay();
			server.send(200, "text/plain", "OK");
		}
		else SendResultPage("Setup", "Settings saved", "Your changes are stored on the sensor.", true);
		SetLED(false);
	});
	ArduinoOTA.onStart([]() {
		if (debug) TELNET.print(F("OTA Update: Started\r\n"));
		HistSave();
		ticker.detach();
		LB.clearDisplay(0);
		LB.setChar(0, 7, 'F', false);
		LB.setChar(0, 6, 'L', false);
		LB.setChar(0, 5, 'A', false);
		LB.setChar(0, 4, 8, false);
		LB.setLed(0, 4, 2, false);
		LB.setLed(0, 4, 5, false);
		LB.setChar(0, 3, 8, false);
		LB.setLed(0, 3, 1, false);
		LB.setLed(0, 3, 4, false);
	});
	ArduinoOTA.onEnd([]() {
		if (debug) TELNET.print(F("OTA Update: Ended\r\n"));
		delay(1000);
		display.setSegments(SEG_DONE, 4, 0);
		EEP.lastupdate = now();
		EEP.updatestatus = true;
		HandleEEPROM(WRITE);
		delay(2000);
		LB.clearDisplay(0);
		display.clear();
		SetLED(false);
		if (debug) TELNET.print(F("OTA Update: Rebooting\r\n"));
		ESP.restart();
	});
	ArduinoOTA.onError([](ota_error_t error) {
		if (debug) TELNET.printf("OTA Update: Error = %d\r\n", error);
		display.showNumberDec(error);
	});
	ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
		display.showNumberDec(progress / (total / 100));
	});

	xTaskCreatePinnedToCore(NetWorker, "netjobs", 20480, NULL, 1, &netTask, 0);	// 20 KB: HTTPS (Pushover) needs more stack
	if (pushQueue && uxQueueMessagesWaiting(pushQueue)) NetJob(JOB_PUSH);	// a limit already crossed during boot
}

/*
*******************************************************
******* LOOP RESPOND TO USER REQUEST ******************
*******************************************************
*/
void loop() {

	secure.handleClient();
	server.handleClient();
	ArduinoOTA.handle();
	xSemaphoreTakeRecursive(logMutex, portMAX_DELAY);
	SerialAndTelnet.handle();
	xSemaphoreGiveRecursive(logMutex);
	SensorPoll();
	if (PreviousSecond != second()) {
		PreviousSecond = second();
		if (!updating) Displaylummode();
		if (cloudDirty && (millis() - cloudDirtyMs > 60000UL)) {
			cloudDirty = false;
			NetJob(JOB_CLOUD_SAVE);
		};
		if (EEP.forceupdate) {
			if (debug) TELNET.println(F("Main Loop: Force update is actived"));
			EEP.forceupdate = false;
			HandleEEPROM(WRITE);
			NetJob(JOB_UPDATE_FORCED);
		};
		if (((second() % 5) == 0) && !updating) {
			freeheap = ESP.getFreeHeap();
			if (EEP.showhum) {
				displaytoggle = !displaytoggle;
				if (displaytoggle) DisplayTempToSegment();
				if (!displaytoggle) DisplayHumidityToSegment();
			}
			else DisplayTempToSegment();
			DisplayMinMaxToSegment();
			if (debug) {
				TELNET.print(F("Main Loop: Hostname = "));
				TELNET.println(WiFi.getHostname());
				TELNET.printf("Main Loop: Time = %02d:%02d:%02d\r\n", hour(), minute(), second());
				TELNET.print(F("Main Loop: IP Address = "));
				TELNET.println(WiFi.localIP().toString());
				TELNET.print(F("Main Loop: Free heap = "));
				TELNET.println(freeheap);
				TELNET.print(F("Main Loop: Update status = "));
				TELNET.println((EEP.updatestatus == 1 ? "ACTIVE" : "DISABLED"));
				TELNET.print(F("Main Loop: Time status = "));
				if (timeStatus() == timeNotSet)  TELNET.println("NOT SET");
				if (timeStatus() == timeNeedsSync)  TELNET.println("NEED SYNC");
				if (timeStatus() == timeSet)  TELNET.println("SYNCED");
			};
		};
		if ((second() % 20) == 0) {
			ReadSensor(false);
			MDNS.addServiceTxt("http", "tcp", "Temperature", String(temp, 1).c_str());
			if ((EEP.enablehum) && (sensortype == SENSOR_DALLAS)) GetHumidity();
		};
	};
	if (minute() != PreviousMinut) {
		PreviousMinut = minute();
		if (minute() == 0) CheckSunSetSunRise();
		uint32_t jobs = 0;
		if (EEP.sqlactive && ((minute() % 5) == 0)) jobs |= JOB_SQL_LOG;
		if ((minute() % 20) == 0) {
			if ((EEP.updateenable == 1) && (Bootuptime_min > 5)) jobs |= JOB_UPDATE;
			if ((EEP.updatestatus == 1) && (Bootuptime_min > 1)) jobs |= JOB_SQL_CONFIG;
		};
		if ((minute() % 20) == 8) jobs |= JOB_CLOUD_SYNC;
		if (cloudTrusted && (hour() == 4) && (minute() == 8)) jobs |= JOB_CLOUD_SAVE;	// daily, keeps minimum and maximum current
		if (EEP.minmaxenable) {
			/* as in eClock32: the daily summary is refreshed every hour, and written a last time at 23:59,
			   then today's minimum and maximum start again from the current temperature */
			if (EEP.sqlactive && (minute() == 0) && (hour() != 0)) jobs |= JOB_SQL_DAY;
			if ((hour() == 23) && (minute() == 59)) {
				if (EEP.sqlactive) jobs |= JOB_SQL_DAY;
				if (timeStatus() == timeSet) ResetMinMax(false);
			};
		};
		if (jobs) NetJob(jobs);
		if (digitalRead(RESETPIN) == 0) {
			if (timeStatus() == timeSet) ResetMinMax(true);
		};
	};
	esp_task_wdt_reset();
}

/******************************************************
******* MINIMUM AND MAXIMUM ***************************
*******************************************************
*/
/* Today's range starts again from the current temperature. all = the all time range too (reset button). */
static void ResetMinMax(bool all)
{
	time_t tn = now();
	EEP.temp_min = temp;
	EEP.temp_max = temp;
	EEP.min_time = tn;
	EEP.max_time = tn;
	if (all) {
		EEP.abstemp_min = temp;
		EEP.abstemp_max = temp;
		EEP.absmin_time = tn;
		EEP.absmax_time = tn;
	};
	if (debug) TELNET.printf("MinMax: %s range restarted at %.1f\r\n", all ? "today's and all time" : "today's", temp);
	HandleEEPROM(WRITE);
}

/* The range the LED display and the main page show: today's with 24 hour tracking on,
   otherwise the one chosen on the setup page. */
static bool ShowAbsMinMax(void)
{
	return !EEP.minmaxenable && EEP.showabsminmax;
}
static float DispMin(void) { return ShowAbsMinMax() ? EEP.abstemp_min : EEP.temp_min; }
static float DispMax(void) { return ShowAbsMinMax() ? EEP.abstemp_max : EEP.temp_max; }

/******************************************************
******* NETWORK WORKER ********************************
*******************************************************
*/
static void NetJob(uint32_t jobs)
{
	jobTime = now();
	if (netTask) xTaskNotify(netTask, jobs, eSetBits);
}

static void NetWorker(void* arg)
{
	uint32_t jobs;

	for (;;) {
		xTaskNotifyWait(0, 0xFFFFFFFFUL, &jobs, portMAX_DELAY);
		NET_LOCK();
		if (jobs & JOB_PUSH) PushSendQueued();		// first: an alarm should not wait for SQL or the cloud
		if (jobs & JOB_SQL_LOG) {
			int hm = (sensortype == SENSOR_AM2302) ? 1 : EEP.enablehum;
			for (uint8_t attempt = 0; attempt < 3; attempt++) {
				if (writeToSQL(hm)) break;
				delay(1000);
			};
		};
		if (jobs & JOB_SQL_DAY) {
			for (uint8_t attempt = 0; attempt < 3; attempt++) {
				if (writeDayToSQL()) break;
				delay(1000);
			};
		};
		if (jobs & (JOB_UPDATE | JOB_UPDATE_FORCED))
			CheckIfUpdatePossible((jobs & JOB_UPDATE_FORCED) != 0);
		if (jobs & JOB_SQL_CONFIG) {
			SendConfigToSQL();
			EEP.updatestatus = 0;
			HandleEEPROM(WRITE);
		};
		if (jobs & JOB_CLOUD_SYNC) {
			RestoreConfigFromCloud(true);
			if (SaveConfigToCloud(true)) NoteCloud(true, jobTime);	// only when a .request was waiting
		};
		if (jobs & JOB_CLOUD_SAVE) NoteCloud(SaveConfigToCloud(false), jobTime);
		NET_UNLOCK();
	};
}

/*
*******************************************************
******* DISPLAY LUMINANCE CONTROL *********************
*******************************************************
*/
static void Displaylummode(void)
{

	if (EEP.schedule[hour()] == 0) {
		LB.shutdown(0, true);
		display.setBrightness(0, false);
		allowblink = false;
		return;
	};
	if (EEP.usesunstatus == true) {
		LB.shutdown(0, false);
		LB.setIntensity(0, (sunstatus == DAY) ? EEP.lumhigh + EEP.lumadjust : EEP.lumlow + EEP.lumadjust);
		display.setBrightness((sunstatus == DAY) ? EEP.lumhigh : EEP.lumlow, true);
		allowblink = true;
		return;
	};

	if (EEP.schedule[hour()] == 1) {
		LB.shutdown(0, false);
		LB.setIntensity(0, EEP.lumlow + EEP.lumadjust);
		display.setBrightness(EEP.lumlow, true);
		allowblink = true;
		return;
	};
	if (EEP.schedule[hour()] == 2) {
		LB.shutdown(0, false);
		LB.setIntensity(0, EEP.lumhigh + EEP.lumadjust);
		display.setBrightness(EEP.lumhigh, true);
		allowblink = true;
		return;
	};
}

/******************************************************
******* DISPLAY HUMIDITY TO SEGMENT DISPLAY ***********
*******************************************************
*/
static void DisplayHumidityToSegment(void)
{
	int ttdsp;

	ttdsp = hum * 10;
	display.showNumberDecEx(ttdsp, 0xFF, false, 3, 0);
	display.setSegments(SEG_HUM, 1, 3);
}

/******************************************************
******* DISPLAY TEMP TO BLUE SEGMENT DISPLAY **********
*******************************************************
*/
static void DisplayTempToSegment(void)
{
	int ttdsp;

	ttdsp = temp * 10;
	display.showNumberDecEx(ttdsp, 0xFF, false, 3, 0);
	if (temp < -10) {
		display.setSegments(SEG_DEGREES_NEG, 1, 3);
	}
	else {
		display.setSegments(SEG_DEGREES, 1, 3);
	};
	if (temp < 0 && temp > -1) {
		display.setSegments(DIG_0, 1, 1);
		display.setSegments(DIG_M, 1, 0);
	};
	if (temp > 0 && temp < 1) {
		display.setSegments(DIG_0, 1, 1);
	};
}

/******************************************************
******* DISPLAY MIN/MAX TO 8 DIGIT 7SEGMENT  **********
*******************************************************
*/
static void DisplayMinMaxToSegment(void)
{
	char TempStr[10];
	int i, p;
	bool dot;

	dot = false;
	LB.clearDisplay(0);
	sprintf(TempStr, "%.1f", DispMin());
	p = 4;
	for (i = strlen(TempStr) - 1; i >= 0; i--) {
		if (TempStr[i] == '.') {
			dot = true;
			continue;
		};
		LB.setChar(0, p++, TempStr[i], dot);
		dot = false;
	};
	sprintf(TempStr, "%.1f", DispMax());
	p = 0;
	for (i = strlen(TempStr) - 1; i >= 0; i--) {
		if (TempStr[i] == '.') {
			dot = true;
			continue;
		};
		LB.setChar(0, p++, TempStr[i], dot);
		dot = false;
	};
}

/******************************************************
******* TELNET CONNECTION STARTED *********************
*******************************************************
*/
static void telnetConnected() {
	TELNET.flush();
	TELNET.printf("Welcome to eSensor32 : %s\n\r", EEP.description);
	debug = true;
}

/******************************************************
******* TELNET CONNECTION STOPPED **********************
*******************************************************
*/
static void telnetDisconnected() {
	debug = false;
}

/******************************************************
******* READ SENSOR VALUES AND REPORT ERROR RECOVERY **
*******************************************************
*/
/*
 * blocking = true is used once at boot. In the main loop (blocking = false) the DS18B20 only starts a
 * conversion here and SensorPoll() picks up the result about 750 ms later, so the web server keeps
 * answering instead of waiting a second every 20 seconds. The AM2302 gets one try per call in the loop
 * instead of up to 10 seconds of retries; a bad reading keeps the previous values.
 */
static void ReadSensor(bool blocking)
{
	if (sensortype == SENSOR_DALLAS) {
		if (!blocking) {
			if (!sensorPending) SensorStart();
			return;
		};
		int counter = 0;
		float t;
		do {
			sensors.setWaitForConversion(true);
			sensors.requestTemperatures();
			t = sensors.getTempC(Thermometer);
			if (counter++ > 10) delay(3000);
			if (counter > 20) ESP.restart();
		} while (t == DEVICE_DISCONNECTED_C);
		temp = t + EEP.cor_tmp;
		if (EEP.enablehum == 0) hum = 0;
		SensorDone();
		return;
	};
	if (sensortype == SENSOR_AM2302) {
		int tries = blocking ? 5 : 1;
		float h = NAN, t = NAN;
		for (int c = 0; c < tries; c++) {
			h = dht.readHumidity();
			t = dht.readTemperature();
			if (!isnan(h) && !isnan(t) && h <= 100) break;
			if (c + 1 < tries) delay(2000);
		};
		if (isnan(h) || isnan(t) || h > 100) {
			if (debug) TELNET.print(F("ReadSensor: AM2302 read failed, keeping previous values\r\n"));
			return;
		};
		hum = h + EEP.cor_hum;
		temp = t + EEP.cor_tmp;
		hum_prev = hum;
		SensorDone();
	};
}

/* Starts a DS18B20 conversion without waiting for it. */
static void SensorStart(void)
{
	sensors.setWaitForConversion(false);
	sensors.requestTemperatures();
	sensorStart = millis();
	sensorPending = true;
}

/* Called from loop(): reads the DS18B20 once its conversion time has passed. */
static void SensorPoll(void)
{
	if (!sensorPending) return;
	if (millis() - sensorStart < (uint32_t)(800 >> (12 - sensors.getResolution()))) return;
	sensorPending = false;
	float t = sensors.getTempC(Thermometer);
	if (t == DEVICE_DISCONNECTED_C) {
		if (++sensorFails > 20) ESP.restart();
		SensorStart();								// try again straight away, without blocking
		return;
	};
	sensorFails = 0;
	temp = t + EEP.cor_tmp;
	if (EEP.enablehum == 0) hum = 0;
	SensorDone();
}

/* Common part after a good reading: debug output and minimum / maximum tracking. */
static void SensorDone(void)
{
	if (debug) {
		TELNET.print(F("ReadSensor: Temperature read from "));
		TELNET.print(sensortype == SENSOR_AM2302 ? "AM2302" : "DS18B20");
		TELNET.printf(" = %.1f°C\r\n", temp);
	};
	if (timeStatus() == timeSet) {
		bool save = false;
		time_t tn = now();
		if (temp < EEP.temp_min) {
			if (debug) TELNET.print(F("ReadSensor: Minimum temperature changed\r\n"));
			EEP.temp_min = temp;
			EEP.min_time = tn;
			save = true;
		};
		if (temp > EEP.temp_max) {
			if (debug) TELNET.print(F("ReadSensor: Maximum temperature changed\r\n"));
			EEP.temp_max = temp;
			EEP.max_time = tn;
			save = true;
		};
		/* The all time range always contains today's range, even after a restore from an older backup. */
		if (EEP.temp_min < EEP.abstemp_min) {
			EEP.abstemp_min = EEP.temp_min;
			EEP.absmin_time = EEP.min_time;
			save = true;
		};
		if (EEP.temp_max > EEP.abstemp_max) {
			EEP.abstemp_max = EEP.temp_max;
			EEP.absmax_time = EEP.max_time;
			save = true;
		};
		if (save) HandleEEPROM(WRITE);
	};
	HistAdd(temp, ((sensortype == SENSOR_AM2302) || EEP.enablehum) ? hum : -1);
	PushCheck(temp);
	temp_prev = temp;
}

/******************************************************
** BUILD CONFIG FILE **********************************
*******************************************************
*/
static void BuildConfig(void) {
	int offset;
	char schedule[25]{};

	fileString = "HOSTNAME=" + String(Hostname);
	fileString += "\nPAGETITLE=" + String(EEP.description);
	fileString += "\nVERSION=";
	fileString += String(int(MAJOR_VERSION));
	fileString += ".";
	fileString += String(int(MINOR_VERSION));
	fileString += ".";
	fileString += String(int(PATCH_VERSION));
	fileString += "\nWIFISSID=" + String(SavedSSID);
	fileString += "\nWIFIPASSWORD=" + String(SavedPWD);
	fileString += "\nBLINK=" + String(EEP.blink);
	fileString += "\nACTIVESENSOR=" + String(EEP.activesensor);
	fileString += "\nUPDATEENABLE=" + String(EEP.updateenable);
	fileString += "\nCORTMP=" + String(EEP.cor_tmp);
	fileString += "\nCORHUM=" + String(EEP.cor_hum);
	fileString += "\nTEMPMIN=" + String(EEP.temp_min);
	fileString += "\nTEMPMAX=" + String(EEP.temp_max);
	fileString += ConvertFromTimeElement(EEP.min_time, "TIMEMIN");
	fileString += ConvertFromTimeElement(EEP.max_time, "TIMEMAX");
	fileString += "\nABSTEMPMIN=" + String(EEP.abstemp_min);
	fileString += "\nABSTEMPMAX=" + String(EEP.abstemp_max);
	fileString += ConvertFromTimeElement(EEP.absmin_time, "ABSTIMEMIN");
	fileString += ConvertFromTimeElement(EEP.absmax_time, "ABSTIMEMAX");
	fileString += "\nSHOWABSMINMAX=" + String(EEP.showabsminmax);
	fileString += "\nMINMAXACTIVE=" + String(EEP.minmaxenable);
	fileString += "\nSAVEMINMAXSQL=" + String(EEP.saveminmaxsql);
	fileString += "\nLANGUAGE=" + String(EEP.language);
	for (offset = 0; offset < 24; offset++) schedule[offset] = EEP.schedule[offset] + '0';
	schedule[24] = 0;
	sprintf(arrayToStore, "\nSCHEDULE=%s", schedule);
	fileString += arrayToStore;
	fileString += "\nLUMLOW=" + String(EEP.lumlow);
	fileString += "\nLUMHIGH=" + String(EEP.lumhigh);
	fileString += "\nLUMADJUST=" + String(EEP.lumadjust);
	fileString += "\nHCOLOR0=" + String(EEP.htmlcolors[0]);
	fileString += "\nHCOLOR1=" + String(EEP.htmlcolors[1]);
	fileString += "\nHCOLOR2=" + String(EEP.htmlcolors[2]);
	fileString += "\nHCOLOR3=" + String(EEP.htmlcolors[3]);
	fileString += "\nHCOLOR4=" + String(EEP.htmlcolors[4]);
	fileString += "\nHCOLOR5=" + String(EEP.htmlcolors[5]);
	fileString += "\nSHOWTIMEINHTML=" + String(EEP.showtimeinhtml);
	fileString += "\nSHOWSUNTIME=" + String(EEP.showsuntime);
	fileString += "\nSQLACTIVE=" + String(EEP.sqlactive);
	fileString += "\nSECUREPORT=" + String(EEP.secureport);
	fileString += "\nLONGITUDE=" + String(EEP.longitude, 12);
	fileString += "\nLATITUDE=" + String(EEP.latitude, 12);
	fileString += "\nGMT=" + String(EEP.gmt);
	fileString += "\nUSESUNSTATUS=" + String(EEP.usesunstatus);
	fileString += "\nUSEDYNAMICMDNS=" + String(EEP.usedynamicmdns);
	fileString += "\nENABLEHUM=" + String(EEP.enablehum);
	fileString += "\nSHOWHUM=" + String(EEP.showhum);
	fileString += "\nHUMSERVER=" + String(EEP.humserver);
	fileString += "\nNTPSERVER=" + String(EEP.ntpserver);
	fileString += "\nTIMEZONE=" + String(EEP.timezone);
	fileString += "\nFTPSERVER=" + String(EEP.ftpserver);
	fileString += "\nFTPUSER=" + String(EEP.ftpuser);
	fileString += "\nFTPPSWD=" + String(EEP.ftppswd);
	fileString += "\nSQLSERVER=" + String(EEP.sqlserver);
	fileString += "\nSQLTABLE=" + String(EEP.sqltable);
	fileString += "\nSQLTABLEM=" + String(EEP.sqltableM);
	fileString += "\nPUSHENABLE=" + String(EEP.pushenable);
	fileString += "\nPUSHHIGHON=" + String(EEP.pushhighon);
	fileString += "\nPUSHHIGH=" + String(EEP.pushhigh, 1);
	fileString += "\nPUSHLOWON=" + String(EEP.pushlowon);
	fileString += "\nPUSHLOW=" + String(EEP.pushlow, 1);
	fileString += "\nPUSHREPEAT=" + String(EEP.pushrepeat);
	fileString += "\nPUSHRECOVER=" + String(EEP.pushrecover);
	fileString += "\nPUSHUSER=" + String(EEP.pushuser);
	fileString += "\nPUSHTOKEN=" + String(EEP.pushtoken);
	fileString += "\nPUSHSOUND=" + String(EEP.pushsound);
	fileString += "\nSQLUSER=" + String(EEP.sqluser);
	fileString += "\nSQLPWD=" + String(EEP.sqlpswd);
	fileString += "\n";
}


/******************************************************************************************************
** CONVERT TIMESTRING TO TIME ELEMENT *****************************************************************
*******************************************************************************************************
*/

static time_t ConvertToTimeElement(char* tempstr)
{
	tmElements_t ttm{};
	int dd, mm, yy, HH, MM, SS;

	int r = sscanf(tempstr, "%d/%d/%d %d:%d:%d", &dd, &mm, &yy, &HH, &MM, &SS);
	if (r == 6) {
		ttm.Year = yy - 1970;
		ttm.Month = mm;
		ttm.Day = dd;
		ttm.Hour = HH;
		ttm.Minute = MM;
		ttm.Second = SS;
		return(makeTime(ttm));
	};
	return((time_t)0);
};


/******************************************************************************************************
** CONVERT TIMESTRING FROM TIME ELEMENT *****************************************************************
*******************************************************************************************************
*/

static char* ConvertFromTimeElement(time_t timestamp, const char* sel) {

	sprintf(workChar, "\n%s=%d/%d/%4d %02d:%02d:%02d",
		sel,
		day(timestamp),
		month(timestamp),
		year(timestamp),
		hour(timestamp),
		minute(timestamp),
		second(timestamp));
	return(workChar);
};

/******************************************************
******* CALCULATE SUNSET SUNRISE  *********************
*******************************************************
*/
static void CheckSunSetSunRise(void) {


	Dusk2Dawn location(EEP.longitude, EEP.latitude, EEP.gmt);
	sunrise = location.sunrise(year(), month(), day(), daylightsavingstate);
	sunset = location.sunset(year(), month(), day(), daylightsavingstate);
	sunsethour = sunset / 60;
	sunsetminute = sunset % 60;
	sunrisehour = sunrise / 60;
	sunriseminute = sunrise % 60;
	int currentminute = hour() * 60 + minute();
	if (currentminute > sunrise && currentminute < sunset)
		sunstatus = DAY;
	else
		sunstatus = NIGHT;

	Dusk2Dawn::min2str(sunrisetime, sunrise);
	Dusk2Dawn::min2str(sunsettime, sunset);

	if (debug) {
		TELNET.printf("Sun Status: Sunrise time = %02d:%02d\r\n", sunrisehour, sunriseminute);
		TELNET.printf("Sun Status: Sunset  time = %02d:%02d\r\n", sunsethour, sunsetminute);
		TELNET.print(F("Sun Status: Sunstatus = "));
		TELNET.println(sunstatus == DAY ? "DAY" : "NIGHT");
	};
}

/******************************************************************************************************
******* BUILD DATE TIME STRING ************************************************************************
*******************************************************************************************************
*/
static void BuildDateTimeString(time_t dtime, bool shortmode)
{
	char TempString[40];
	if (shortmode) {
		sprintf(TempString, "%3s %d %3s %4d %02d:%02d:%02d",
			CalculateWeekDay(weekday(dtime)),
			day(dtime),
			CalculateMonth(month(dtime)),
			year(dtime),
			hour(dtime),
			minute(dtime),
			second(dtime));
	};
	if (!shortmode) {
		sprintf(TempString, "%d %3s %4d %02d:%02d",
			day(dtime),
			CalculateMonth(month(dtime)),
			year(dtime),
			hour(dtime),
			minute(dtime));
	};
	strcpy(nowTime, TempString);
}


/*******************************************************
 ******* WEEKDAY CALCULATION ***************************
 *******************************************************
*/
static const char* CalculateWeekDay(int WeekDay)
{
	const char* WeekDays_US[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
	const char* WeekDays_FR[] = { "Dim", "Lun", "Mar", "Mer", "Jeu", "Ven", "Sam" };
	const char* WeekDays_NL[] = { "Zon", "Maa", "Din", "Woe", "Don", "Vri", "Zat" };
	if (EEP.language < 1 || EEP.language > 3) EEP.language = 1;
	if (EEP.language == LAN_US) return WeekDays_US[WeekDay - 1];
	if (EEP.language == LAN_FR) return WeekDays_FR[WeekDay - 1];
	if (EEP.language == LAN_NL) return WeekDays_NL[WeekDay - 1];
	return(NULL);
}

/*******************************************************
 ******* CALCULATE MONTH STRING ************************
 *******************************************************
*/
static const char* CalculateMonth(int Month)
{
	const char* MonthDays_US[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
	const char* MonthDays_FR[] = { "Jan", "Fev", "Mar", "Avr", "Mai", "Jun", "Jul", "Aou", "Sep", "Oct", "Nov", "Dec" };
	const char* MonthDays_NL[] = { "Jan", "Feb", "Mrt", "Arp", "Mei", "Jun", "Jul", "Aug", "Sep", "Okt", "Nov", "Dec" };
	if (EEP.language < 1 || EEP.language > 3) EEP.language = 1;
	if (EEP.language == LAN_US) return MonthDays_US[Month - 1];
	if (EEP.language == LAN_FR) return MonthDays_FR[Month - 1];
	if (EEP.language == LAN_NL) return MonthDays_NL[Month - 1];
	return(NULL);
}

/******************************************************************************************************
**** GET NTP TIME PROCESSOR ***************************************************************************
*******************************************************************************************************
*/
static time_t timesyncer(void) {
	tmElements_t timeinfo{};
	tm timel;
	configTzTime(EEP.timezone, EEP.ntpserver);
	if (!getLocalTime(&timel)) {
		return((time_t)NULL);
	}
	timeinfo.Day = timel.tm_mday;
	timeinfo.Month = timel.tm_mon + 1;
	timeinfo.Year = timel.tm_year - 70;
	timeinfo.Hour = timel.tm_hour;
	timeinfo.Minute = timel.tm_min;
	timeinfo.Second = timel.tm_sec;
	daylightsavingstate = timel.tm_isdst;
	return(makeTime(timeinfo));
}

/******************************************************
** CALLED WHEN ENTERING WIFI SETUP ********************
*******************************************************
*/
static void configModeCallback(WiFiManager* myWiFiManager) {
	ticker.attach(0.2, tick);
}

/******************************************************
******* LED STATUS CODE *******************************
*******************************************************
*/
static void tick()
{
	int state = digitalRead(CPULED);  // get the current state 
	digitalWrite(CPULED, !state);     // set pin to the opposite state
	if (!state)
		display.setSegments(SEG_DOTS, 4, 0);
	else
		display.clear();
}

/******************************************************************************************************
******* SEND CONFIG to SQL*****************************************************************************
*******************************************************************************************************
*/
static void SendConfigToSQL(void) {

	if (debug) Serial.println("WriteToSQL: Start report to MySQL");
	char ver[8];
	char ipa[16];
	char ipg[16];
	char ipd[16];
	char updtime[40];
	IPAddress sql_server;

	WiFi.hostByName(EEP.sqlserver, sql_server);
	if (conn.connect(sql_server, 3306, EEP.sqluser, EEP.sqlpswd, NULL)) {
		if (debug) Serial.println("WriteToSQL: Connection opened to MySQL");
		delay(500);
		MySQL_Cursor* cur_mem = new MySQL_Cursor(&conn);
		sprintf(ver, "%d.%d.%d", MAJOR_VERSION, MINOR_VERSION, PATCH_VERSION);
		strcpy(ipa, WiFi.localIP().toString().c_str());
		strcpy(ipg, WiFi.gatewayIP().toString().c_str());
		strcpy(ipd, WiFi.dnsIP(0).toString().c_str());
		fileString.clear();
		BuildConfig();
		if (debug) Serial.printf("WriteToSQL: Config length = %d\n\r", fileString.length());
		sprintf(updtime, "%04d-%02d-%02d %02d:%02d:%02d", year(EEP.lastupdate), month(EEP.lastupdate), day(EEP.lastupdate), hour(EEP.lastupdate), minute(EEP.lastupdate), second(EEP.lastupdate));
		/* The backup text is now about 2.5 KB, more than the old 2 KB query buffer: build the query as a
		   String, with ' and \ escaped so a value can never break the statement. */
		const char* vals[] = { updtime, Hostname, EEP.description, SavedSSID, SavedPWD, ver, ipa, ipg, ipd, fileString.c_str() };
		String query;
		query.reserve(fileString.length() + 400);
		query = F("INSERT INTO " SECRET_SQL_UPDATES_TABLE " (time,hostname,title,ssid,pwd,version,ip,gw,dns,config) VALUES (");
		for (int v = 0; v < 10; v++) {
			query += '\'';
			for (const char* c = vals[v]; *c; c++) {
				if (*c == '\'' || *c == '\\') query += '\\';
				query += *c;
			};
			query += (v < 9) ? "'," : "')";
		};
		if (debug) Serial.printf("WriteToSQL: config query of %d bytes\n\r", query.length());
		cur_mem->execute(query.c_str());
		delete cur_mem;
		if (debug) Serial.println("WriteToSQL: Data recorded.");
	}
	else {
		if (debug) Serial.println("WriteToSQL: Connection failed.");
	};
	conn.close();
	fileString.clear();
}


/******************************************************
******* GET HUMIDITY FROM OUTSIDE CONSOLE *************
*******************************************************
*/
static bool GetHumidity(void)
{
	bool error = false;
	WiFiClient client;

	http.begin(client, REMOTE_HUM);
	int httpCode = http.GET();
	if (httpCode > 0) {
		if (httpCode == HTTP_CODE_OK) {
			hum = atof(http.getString().c_str());
		}
		else {
			error = true;
		};
	};
	if (httpCode < 0) error = true;
	http.end();
	return(error);
}

/******************************************************************************************************
 ** CLEAR FULL EEPROM *********************************************************************************
 ******************************************************************************************************
 */
static void ClearEEPROM(void) {
	bool result;
	xSemaphoreTakeRecursive(eepMutex, portMAX_DELAY);
	EEPROM.begin(sizeof(EEP) + 4);
	for (uint32_t offset = 0; offset < sizeof(EEP); offset++)
		EEPROM.write(EEPROM_START + offset, 0);
	result = EEPROM.commit();
	EEPROM.end();
	xSemaphoreGiveRecursive(eepMutex);
	if (debug) {
		TELNET.print(F("ClearEEPROM: Erase "));
		TELNET.println(result ? F("completed") : F("failed"));
	};
}

/******************************************************************************************************
 ** HANDLE EEPROM TRANSFER   **************************************************************************
 ******************************************************************************************************
 */
static bool HandleEEPROM(bool RW) {

	uint32_t crc32c, crc32r;
	byte EEPCRC[sizeof(EEP)]{};
	uint32_t offset;

	crc32c = 0;
	crc32r = 0;
	xSemaphoreTakeRecursive(eepMutex, portMAX_DELAY);
	EEPROM.begin(sizeof(EEP) + 4);
	if (RW) {
		if (debug) TELNET.println(F("HandleEEPROM: Writing request."));
		EEPROM.put(EEPROM_START, EEP);
		for (offset = 0; offset < sizeof(EEP); offset++)
			EEPCRC[offset] = EEPROM.read(EEPROM_START + offset);
		crc32c = esp_crc32_be(0, EEPCRC, sizeof(EEP));
		if (crc32c == 0) crc32c++;
		EEPROM.get(EEPROM_START + sizeof(EEP), crc32r);
		if (crc32r != crc32c) {
			EEPROM.put(EEPROM_START + sizeof(EEP), crc32c);
			bool rt = EEPROM.commit();
			if (debug) TELNET.printf("HandleEEPROM: Updated : %s\r\n", rt ? "OK" : "ERROR");
			crc32r = crc32c;
		}
		else if (debug) TELNET.println(F("HandleEEPROM: Nothing changed"));
	}
	else {
		if (debug) TELNET.println(F("HandleEEPROM: Reading request."));
		EEPROM.get(EEPROM_START, EEP);
		EEPROM.get(EEPROM_START + sizeof(EEP), crc32r);
		for (offset = 0; offset < sizeof(EEP); offset++)
			EEPCRC[offset] = EEPROM.read(EEPROM_START + offset);
		crc32c = esp_crc32_be(0, EEPCRC, sizeof(EEP));
		if (EEP.signature != EEPsignature) {
			crc32c = 1;
			if (debug) TELNET.println(F("HandleEEPROM: Signature not found need reset."));
		};
	};
	EEPROM.end();
	xSemaphoreGiveRecursive(eepMutex);
	if (debug) {
		if (!RW) {
			TELNET.printf("HandleEEPROM: CRC readed = %04X\r\n", crc32r);
			TELNET.printf("HandleEEPROM: CRC calculated = %04X\r\n", crc32c);
		};
		TELNET.printf("HandleEEPROM: Returning : %s\r\n", crc32r != crc32c ? "ERROR" : "OK");
	};
	return(crc32r != crc32c);
}

/******************************************************************************************************
 *** RESTORE CONFIG FROM CLOUD ************************************************************************
 ******************************************************************************************************
 */
static bool RestoreConfigFromCloud(bool forced)
{
	int retcode;
	char url[160];
	char ftpfilename[80];
	IPAddress ftpip;

	update.setUserAgent(MyID);
	if (forced) {
		sprintf(url, SECRET_UPDATE_URL "/Configs/%s.setup", Hostname);
		update.begin(client, url);
		int httpCode = update.GET();
		update.end();
		if (httpCode != HTTP_CODE_OK) {
			if (debug) TELNET.print(F("Load Config: No request found!\r\n"));
			return(false);
		};
		if (debug) TELNET.print(F("Load Config: Request found!\r\n"));
		if (debug) {
			FTPLogger::setOutput(TELNET);
			FTPLogger::setLogLevel(LOG_INFO);
		};
		WiFi.hostByName(EEP.ftpserver, ftpip);
		if (ftpclient.begin(ftpip, EEP.ftpuser, EEP.ftppswd)) {
			sprintf(ftpfilename, "%s.setup", Hostname);
			ftpclient.remove(ftpfilename);
			ftpclient.end();
		};
	};
	if (debug) TELNET.println(F("Cloud Restore: Started."));
	sprintf(url, SECRET_UPDATE_URL "/Configs/%s.cnf", Hostname);
	if (!update.begin(client, url)) return(false);
	update.setTimeout(10000);
	retcode = update.GET();
	if (retcode != HTTP_CODE_OK) {
		update.end();
		if (debug) TELNET.printf("Cloud Restore: No backup found (%d).\r\n", retcode);
		return(false);
	};
	/* Read the whole file first (about 2.5 KB). The old loop stopped as soon as no data was waiting,
	   so on a slow connection only the first part of the backup was applied. */
	String text = update.getString();
	update.end();
	if (text.indexOf("HOSTNAME=") < 0) {
		if (debug) TELNET.println(F("Cloud Restore: Not a backup file, nothing changed."));
		return(false);
	};
	int n = ProcessConfigText(text);
	if (debug) TELNET.printf("Cloud Restore: Terminated, %d settings applied.\r\n", n);
	HandleEEPROM(WRITE);
	return(true);
}

/******************************************************************************************************
** PROCESS ENTRY IN STORAGE****************************************************************************
*******************************************************************************************************
*/
/* One "KEY=value" line of a backup. Returns true when it was a setting line. */
static bool ProcessConfigLine(String line)
{
	line.trim();								// also removes a '\r' from a file edited on Windows
	int s = line.indexOf('=');
	if (s <= 0) return(false);
	ProcessEntry(line.substring(0, s), line.substring(s + 1));
	return(true);
}

/* A complete backup text. Returns the number of setting lines. */
static int ProcessConfigText(const String& text)
{
	int n = 0, start = 0;
	while (start < (int)text.length()) {
		int end = text.indexOf('\n', start);
		if (end < 0) end = text.length();
		if (ProcessConfigLine(text.substring(start, end))) n++;
		start = end + 1;
	};
	return(n);
}

static void ProcessEntry(String Parameter, String Value) {

	int offset;
	char schedule[25];

	if (debug) TELNET.printf("Process Entry : |%s|=|%s|\r\n", Parameter.c_str(), Value.c_str());

	if (Parameter.equals("BLINK")) EEP.blink = Value.toInt();
	if (Parameter.equals("CORTMP")) EEP.cor_tmp = Value.toFloat();
	if (Parameter.equals("CORHUM")) EEP.cor_hum = Value.toFloat();
	if (Parameter.equals("TEMPMIN")) EEP.temp_min = Value.toFloat();
	if (Parameter.equals("TEMPMAX")) EEP.temp_max = Value.toFloat();
	if (Parameter.equals("ABSTEMPMIN")) EEP.abstemp_min = Value.toFloat();
	if (Parameter.equals("ABSTEMPMAX")) EEP.abstemp_max = Value.toFloat();
	if (Parameter.equals("SHOWABSMINMAX")) EEP.showabsminmax = Value.toInt();
	if (Parameter.equals("MINMAXACTIVE")) EEP.minmaxenable = Value.toInt();
	if (Parameter.equals("SAVEMINMAXSQL")) EEP.saveminmaxsql = Value.toInt();
	if (Parameter.equals("SQLTABLEM")) Value.toCharArray(EEP.sqltableM, sizeof(EEP.sqltableM));
	if (Parameter.equals("PUSHENABLE")) EEP.pushenable = Value.toInt();
	if (Parameter.equals("PUSHHIGHON")) EEP.pushhighon = Value.toInt();
	if (Parameter.equals("PUSHHIGH")) EEP.pushhigh = Value.toFloat();
	if (Parameter.equals("PUSHLOWON")) EEP.pushlowon = Value.toInt();
	if (Parameter.equals("PUSHLOW")) EEP.pushlow = Value.toFloat();
	if (Parameter.equals("PUSHREPEAT")) EEP.pushrepeat = Value.toInt();
	if (Parameter.equals("PUSHRECOVER")) EEP.pushrecover = Value.toInt();
	if (Parameter.equals("PUSHUSER")) Value.toCharArray(EEP.pushuser, sizeof(EEP.pushuser));
	if (Parameter.equals("PUSHTOKEN")) Value.toCharArray(EEP.pushtoken, sizeof(EEP.pushtoken));
	if (Parameter.equals("PUSHSOUND")) Value.toCharArray(EEP.pushsound, sizeof(EEP.pushsound));
	if (Parameter.equals("LANGUAGE")) EEP.language = Value.toInt();
	if (Parameter.equals("LUMLOW")) EEP.lumlow = Value.toInt();
	if (Parameter.equals("LUMHIGH")) EEP.lumhigh = Value.toInt();
	if (Parameter.equals("LUMADJUST")) EEP.lumadjust = Value.toInt();
	if (Parameter.equals("SQLACTIVE")) EEP.sqlactive = Value.toInt();
	if (Parameter.equals("ENABLEHUM")) EEP.enablehum = Value.toInt();
	if (Parameter.equals("ACTIVESENSOR")) EEP.activesensor = Value.toInt();
	if (Parameter.equals("LONGITUDE")) EEP.longitude = Value.toFloat();
	if (Parameter.equals("LATITUDE")) EEP.latitude = Value.toFloat();
	if (Parameter.equals("GMT")) EEP.gmt = Value.toInt();
	if (Parameter.equals("USESUNSTATUS")) EEP.usesunstatus = Value.toInt();
	if (Parameter.equals("USEDYNAMICMDNS")) EEP.usedynamicmdns = Value.toInt();
	if (Parameter.equals("SECUREPORT")) EEP.secureport = Value.toInt();
	if (Parameter.equals("UPDATEENABLE")) EEP.updateenable = Value.toInt();
	if (Parameter.equals("SHOWHUM")) EEP.showhum = Value.toInt();
	if (Parameter.equals("FTPSERVER")) Value.toCharArray(EEP.ftpserver, sizeof(EEP.ftpserver));
	if (Parameter.equals("FTPUSER")) Value.toCharArray(EEP.ftpuser, sizeof(EEP.ftpuser));
	if (Parameter.equals("FTPPSWD")) Value.toCharArray(EEP.ftppswd, sizeof(EEP.ftppswd));
	if (Parameter.equals("HUMSERVER")) Value.toCharArray(EEP.humserver, sizeof(EEP.humserver));
	if (Parameter.equals("PAGETITLE")) Value.toCharArray(EEP.description, sizeof(EEP.description));
	if (Parameter.equals("HCOLOR0")) Value.toCharArray(EEP.htmlcolors[0], sizeof(EEP.htmlcolors[0]));
	if (Parameter.equals("HCOLOR1")) Value.toCharArray(EEP.htmlcolors[1], sizeof(EEP.htmlcolors[0]));
	if (Parameter.equals("HCOLOR2")) Value.toCharArray(EEP.htmlcolors[2], sizeof(EEP.htmlcolors[0]));
	if (Parameter.equals("HCOLOR3")) Value.toCharArray(EEP.htmlcolors[3], sizeof(EEP.htmlcolors[0]));
	if (Parameter.equals("HCOLOR4")) Value.toCharArray(EEP.htmlcolors[4], sizeof(EEP.htmlcolors[0]));
	if (Parameter.equals("HCOLOR5")) Value.toCharArray(EEP.htmlcolors[5], sizeof(EEP.htmlcolors[0]));
	if (Parameter.equals("SHOWTIMEINHTML")) EEP.showtimeinhtml = Value.toInt();
	if (Parameter.equals("SHOWSUNTIME")) EEP.showsuntime = Value.toInt();
	if (Parameter.equals("NTPSERVER")) Value.toCharArray(EEP.ntpserver, sizeof(EEP.ntpserver));
	if (Parameter.equals("TIMEZONE")) Value.toCharArray(EEP.timezone, sizeof(EEP.timezone));
	if (Parameter.equals("SQLSERVER")) Value.toCharArray(EEP.sqlserver, sizeof(EEP.sqlserver));
	if (Parameter.equals("SQLTABLE")) Value.toCharArray(EEP.sqltable, sizeof(EEP.sqltable));
	if (Parameter.equals("SQLUSER")) Value.toCharArray(EEP.sqluser, sizeof(EEP.sqluser));
	if (Parameter.equals("SQLPWD")) Value.toCharArray(EEP.sqlpswd, sizeof(EEP.sqlpswd));
	if (Parameter.equals("SCHEDULE") && Value.length() >= 24) {
		Value.toCharArray(schedule, sizeof(schedule));
		for (offset = 0; offset < 24; offset++)
			if (schedule[offset] >= '0' && schedule[offset] <= '2') EEP.schedule[offset] = schedule[offset] - '0';
	};
	if (Parameter.equals("TIMEMIN")) {
		Value.toCharArray(workChar, sizeof(workChar));
		EEP.min_time = ConvertToTimeElement(workChar);
	};
	if (Parameter.equals("TIMEMAX")) {
		Value.toCharArray(workChar, sizeof(workChar));
		EEP.max_time = ConvertToTimeElement(workChar);
	};
	if (Parameter.equals("ABSTIMEMIN")) {
		Value.toCharArray(workChar, sizeof(workChar));
		EEP.absmin_time = ConvertToTimeElement(workChar);
	};
	if (Parameter.equals("ABSTIMEMAX")) {
		Value.toCharArray(workChar, sizeof(workChar));
		EEP.absmax_time = ConvertToTimeElement(workChar);
	};
};

/******************************************************************************************************
 **  SAVE CONFIG TO CLOUD *****************************************************************************
 ******************************************************************************************************
 */
static bool SaveConfigToCloud(bool request) {

	char ftpfilename[80];
	char url[160];
	IPAddress ftpip;

	update.setUserAgent(MyID);
	if (request) {
		sprintf(url, SECRET_UPDATE_URL "/Configs/%s.request", Hostname);
		update.begin(client, url);
		int httpCode = update.GET();
		update.end();
		if (httpCode != HTTP_CODE_OK) {
			if (debug) TELNET.print(F("Save Config: No request found!\r\n"));
			return(false);
		};
	};
	if (debug) {
		FTPLogger::setOutput(TELNET);
		FTPLogger::setLogLevel(LOG_INFO);
	};
	WiFi.hostByName(EEP.ftpserver, ftpip);
	if (ftpclient.begin(ftpip, EEP.ftpuser, EEP.ftppswd)) {
		if (request) {
			sprintf(ftpfilename, "%s.request", Hostname);
			ftpclient.remove(ftpfilename);
		};
		sprintf(ftpfilename, "%s.cnf", Hostname);
		ftpclient.remove(ftpfilename);
		FTPFile ftpfile = ftpclient.open(ftpfilename, WRITE_MODE);
		BuildConfig();
		size_t writelen = ftpfile.print(fileString);
		if (debug) TELNET.printf("FTP INFO - %d bytes written\r\n", writelen);
		ftpfile.close();
		if (writelen != fileString.length()) {
			if (debug) TELNET.print("FTP ERROR: File not fully written\r\n");
			ftpclient.end();
			fileString.clear();
			return(false);
		};
		fileString.clear();
	}
	else return(false);
	ftpclient.end();
	return(true);
};

/* Remembers the last cloud backup for the Status page. */
static void NoteCloud(bool ok, time_t when)
{
	snprintf(cloudLast, sizeof(cloudLast), "%d/%d %02d:%02d: %s", day(when), month(when), hour(when), minute(when),
		ok ? "saved" : "failed, check the FTP settings");
	if (debug) TELNET.printf("Cloud Backup: %s\r\n", cloudLast);
}

/******************************************************
 ** LED CONTROL AND WATCHDOG TIMER ********************
 ******************************************************
 */
static void SetLED(bool on) {

	if (EEP.blink == 1 && allowblink) {
		digitalWrite(CPULED, on ? LED_ON : LED_OFF);
		LB.setLed(0, 3, 1, on);
	}
}

/******************************************************
 ** START UPTIME COUNTER ******************************
 ******************************************************
 */
static void StartupLiveTime(void) {
	Bootuptime_day = 0;
	Bootuptime_hour = 0;
	Bootuptime_min = 0;
	live.attach(60, LiveTicker);
}

/******************************************************
 ** GET UPTIME COUNTER ********************************
 ******************************************************
 */
static String GetLiveTime(void) {
	char LiveTime[40];

	sprintf(LiveTime, "%d Days %d Hours %d Minutes", Bootuptime_day, Bootuptime_hour, Bootuptime_min);
	return(LiveTime);
}

/******************************************************
**** GET WIFI RESET REASON ****************************
*******************************************************
*/
static void GetWiFiErrorMeaning(int reason) {

	if (reason > 199) reason -= 175;
	strcpy(wifiresetreason, WiFiErrors[reason]);
};

/******************************************************
******* WIFI IS CONNECTED *****************************
*******************************************************
*/
static void WiFiStationConnected(WiFiEvent_t event, WiFiEventInfo_t info) {
	TELNET.println("WiFi Event: Connected to AP successfully!");
}

/******************************************************
******* WIFI GOT IP ***********************************
*******************************************************
*/
static void WiFiGotIP(WiFiEvent_t event, WiFiEventInfo_t info) {
	TELNET.println(F("WiFi Event: WiFi connected"));
	TELNET.print(F("WiFi Event: IP address: "));
	TELNET.println(WiFi.localIP());
	WifiReconnections++;
	WiFiErrorReportingArmed = false;
	WiFi.setSleep(false);
}

/*******************************************************
******* WIFI LOST CONNECTION ***************************
********************************************************
*/
static void WiFiStationDisconnected(WiFiEvent_t event, WiFiEventInfo_t info) {
	TELNET.println(F("WiFi Event: Disconnected from WiFi"));
	TELNET.print(F("WiFi Event: Reason: "));
	GetWiFiErrorMeaning(info.wifi_sta_disconnected.reason);
	TELNET.println(WifiResetReason);
	if (WiFiErrorReportingArmed != true) {
		WifiReconnections++;
		WiFiErrorReportingArmed = true;
		strcpy(LastWifiResetReason, WifiResetReason);
		LastWifiError = info.wifi_sta_disconnected.reason;
	};
	TELNET.println(F("WiFi Event: Trying to Reconnect"));
	WiFi.begin(SavedSSID, SavedPWD);
}

/******************************************************
 **  UPTIME COUNTER TICKER ****************************
 ******************************************************
 */
static void LiveTicker(void) {
	Bootuptime_min++;
	if (Bootuptime_min == 60) {
		Bootuptime_min = 0;
		Bootuptime_hour++;
	};
	if (Bootuptime_hour == 24) {
		Bootuptime_hour = 0;
		Bootuptime_day++;
	};
}

/******************************************************
 ** DISPLAY PROGRESS FOR BOOT *************************
 ******************************************************
 */
static void BootProgress(uint8_t progress)
{

	display.setSegments(SEG_BOOT, 3, 0);
	display.showNumberDec(progress, false, 1, 3);
	delay(1000);
}


/******************************************************
 ** WRITE DATA TO SQL SERVER **************************
 ******************************************************
 */
static bool writeToSQL(int humidity_mode)
{
	char INSERT_DATA_D[] = "INSERT INTO %s (time, temp) VALUES ('%s',%.1f)";
	char INSERT_DATA_A[] = "INSERT INTO %s (time, temp, hum) VALUES ('%s',%.1f,%.1f)";
	char INSERT_DATA_D_M[] = "INSERT INTO %s (time, temp, min, max) VALUES ('%s',%.1f,%.1f,%.1f)";
	char INSERT_DATA_A_M[] = "INSERT INTO %s (time, temp, hum, min, max) VALUES ('%s',%.1f,%.1f,%.1f,%.1f)";
	char query[200];
	char sqltime[20];
	IPAddress sql_server;
	bool writeok = false;

	WiFi.hostByName(EEP.sqlserver, sql_server);
	if (conn.connect(sql_server, 3306, EEP.sqluser, EEP.sqlpswd)) {
		MySQL_Cursor* cur_mem = new MySQL_Cursor(&conn);
		time_t t = jobTime;
		snprintf(sqltime, sizeof(sqltime), "%04d-%02d-%02d %02d:%02d:00", year(t), month(t), day(t), hour(t), minute(t));
		if (EEP.saveminmaxsql) {
			if (humidity_mode == 1) snprintf(query, sizeof(query), INSERT_DATA_A_M, EEP.sqltable, sqltime, temp, hum, EEP.temp_min, EEP.temp_max);
			else snprintf(query, sizeof(query), INSERT_DATA_D_M, EEP.sqltable, sqltime, temp, EEP.temp_min, EEP.temp_max);
		}
		else {
			if (humidity_mode == 1) snprintf(query, sizeof(query), INSERT_DATA_A, EEP.sqltable, sqltime, temp, hum);
			else snprintf(query, sizeof(query), INSERT_DATA_D, EEP.sqltable, sqltime, temp);
		};
		if (debug) TELNET.printf("WriteToSQL: %s\n\r", query);
		writeok = cur_mem->execute(query);
		delete cur_mem;
		if (debug) TELNET.printf("WriteToSQL: Data write %s.\r\n", writeok ? "successful" : "failed");
	}
	else {
		if (debug) TELNET.print("WriteToSQL: Connection failed.\r\n");
	}
	conn.close();
	return writeok;
}

/*
 * Daily summary, as in eClock32: minimum, maximum, average and number of readings of today, computed by the
 * SQL server from the 5 minute rows in sqltable and stored in sqltableM (one row per day, time is the date).
 * sqltableM needs a unique key on `time` so the hourly updates replace the row of the day.
 */
static bool writeDayToSQL(void)
{
	char INSERT_DATA_M[] = "INSERT INTO %s "
		"(`time`, `min`, `max`, `average`, `count`) "
		"SELECT new.`time`, new.`min`, new.`max`, new.`average`, new.`count` "
		"FROM( SELECT DATE(`time`) AS `time`, MIN(`temp`) AS `min`, MAX(`temp`) AS `max`, "
		"ROUND(AVG(`temp`), 1) AS `average`, COUNT(`temp`) AS `count` "
		"FROM %s WHERE `time` >= '%s' AND `time` < '%s' GROUP BY DATE(`time`) ) AS new "
		"ON DUPLICATE KEY UPDATE `min` = new.`min`, `max` = new.`max`, `average` = new.`average`, `count` = new.`count`;";
	char query[700];
	char daystart[20];
	char dayend[20];
	IPAddress sql_server;
	bool writeok = false;

	time_t t = jobTime;
	time_t n = t + 86400;
	snprintf(daystart, sizeof(daystart), "%04d-%02d-%02d 00:00:00", year(t), month(t), day(t));
	snprintf(dayend, sizeof(dayend), "%04d-%02d-%02d 00:00:00", year(n), month(n), day(n));
	WiFi.hostByName(EEP.sqlserver, sql_server);
	if (conn.connect(sql_server, 3306, EEP.sqluser, EEP.sqlpswd)) {
		MySQL_Cursor* cur_mem = new MySQL_Cursor(&conn);
		snprintf(query, sizeof(query), INSERT_DATA_M, EEP.sqltableM, EEP.sqltable, daystart, dayend);
		if (debug) TELNET.printf("WriteDayToSQL: daily summary %s into %s\r\n", daystart, EEP.sqltableM);
		writeok = cur_mem->execute(query);
		delete cur_mem;
		if (debug) TELNET.printf("WriteDayToSQL: Data write %s.\r\n", writeok ? "successful" : "failed");
	}
	else {
		if (debug) TELNET.print("WriteDayToSQL: Connection failed.\r\n");
	}
	conn.close();
	return writeok;
}

/******************************************************
 **  AUTO UPDATE PROCESS   ****************************
 ******************************************************
 */
static void CheckIfUpdatePossible(bool forced) {

	WiFiClient client;
	SHA1Builder sha;
	char cvh[41];
	char cvr[41];
	char nv[6];
	char cv[6];
	uint8_t hash[20];
	int major_u;
	int minor_u;
	int patch_u;
	char url[160];

	if (debug) TELNET.print(F("UpdateCheck: Http update check\r\n"));
	update.setUserAgent(MyID);
	sprintf(url, SECRET_UPDATE_URL "/$eSensor32/Hosts/%s", Hostname);
	update.begin(client, url);
	int httpCode = update.GET();
	update.end();
	if (httpCode > 0)
		if (httpCode != HTTP_CODE_OK) {
			if (debug) TELNET.print("UpdateCheck: Http update not allowed\r\n");
			return;
		};
	update.begin(client, SECRET_UPDATE_URL "/$eSensor32/version.txt");
	httpCode = update.GET();
	if (httpCode > 0) {
		if (httpCode == HTTP_CODE_OK) {
			strcpy(nv, update.getString().c_str());
			update.end();
			if (strlen(nv) != 5) {
				strcpy(nv, "");
				return;
			};
		};
	};
	sscanf(nv, "%d.%d.%d", &major_u, &minor_u, &patch_u);
	if (debug) {
		TELNET.printf("UpdateCheck: old version = %d.%d.%d\r\n", MAJOR_VERSION, MINOR_VERSION, PATCH_VERSION);
		TELNET.printf("UpdateCheck: new version = %d.%d.%d\r\n", major_u, minor_u, patch_u);
	};
	sha.begin();
	sha.add(String(nv));
	sha.calculate();
	String result = sha.toString();
	strcpy(cvh, result.c_str());
	update.begin(client, SECRET_UPDATE_URL "/$eSensor32/version.sha");
	httpCode = update.GET();
	if (httpCode > 0) {
		if (httpCode == HTTP_CODE_OK) {
			strcpy(cvr, update.getString().c_str());
			update.end();
			if (strlen(cvr) != 40) {
				return;
			};
		};
	};
	if (debug) {
		TELNET.printf("UpdateCheck: Readed   hash = %s\r\n", cvr);
		TELNET.printf("UpdateCheck: Computed hash = %s\r\n", cvh);
	};
	if (strncmp(cvr, cvh, 40) != 0) {		// Check if SHA key is correct
		if (debug) TELNET.println(F("UpdateCheck: Hash not correct"));
		return;
	};
	if (forced == false)
		if (major_u == MAJOR_VERSION && minor_u == MINOR_VERSION && patch_u == PATCH_VERSION)
			return;
	if (debug) {
		TELNET.println(F("UpdateCheck: Updating now !"));
	};
	/* If the new version has a new settings layout, it restores them from the cloud copy: make that copy current first. */
	if (cloudTrusted) NoteCloud(SaveConfigToCloud(false), jobTime);
	httpUpdate.rebootOnUpdate(false);
	httpUpdate.onStart(update_started);
	httpUpdate.onEnd(update_finished);
	httpUpdate.onProgress(update_progress);
	httpUpdate.onError(update_error);
	t_httpUpdate_return ret = httpUpdate.update(client, SECRET_UPDATE_URL "/$eSensor32/eSensor32.bin");
	if (ret == HTTP_UPDATE_OK) {
		EEP.lastupdate = jobTime;
		EEP.updatestatus = 1;
		HandleEEPROM(WRITE);
		ESP.restart();
	}
}


/******************************************************
 **  HTTP SERVER CLIENT REPORTING *********************
 ******************************************************
 */
static void DebugInfo(char* msg, bool sec) {
	if (debug) {
		TELNET.printf("HTTP %s: /%s client -> IP=", sec ? "Secure" : "Server", msg);
		TELNET.print(sec ? secure.client().remoteIP().toString() : server.client().remoteIP().toString());
		TELNET.print("\r\n");
	};
}

/******************************************************
 **  HTTP OTA UPDATE CALLBACK FUNCTIONS ***************
 ******************************************************
 */
static void update_started() {
	updating = true;
	HistSave();
	ticker.detach();
	LB.clearDisplay(0);
	LB.setChar(0, 7, 'F', false);
	LB.setChar(0, 6, 'L', false);
	LB.setChar(0, 5, 'A', false);
	LB.setChar(0, 4, 8, false);
	LB.setLed(0, 4, 2, false);
	LB.setLed(0, 4, 5, false);
	LB.setChar(0, 3, 8, false);
	LB.setLed(0, 3, 1, false);
	LB.setLed(0, 3, 4, false);
}

static void update_finished() {
	display.setSegments(SEG_DONE, 4, 0);
	delay(1000);
}

static void update_progress(int progress, int total) {
	display.showNumberDec(progress / (total / 100));
}

static void update_error(int err) {
	display.showNumberDec(err);
	delay(3000);
	updating = false;
}


/******************************************************
 **  HEX DUMP EEP STORAGE *****************************
 ******************************************************
 */
static void HexDumpEEP(void) {

	int row = 0;
	int eeprom[sizeof(EEP)];
	unsigned int x;
	int offset = 0;
	char ascii[17];
	int asciioffset = 0;
	char subs[40];

	xSemaphoreTakeRecursive(eepMutex, portMAX_DELAY);
	EEPROM.begin(sizeof(EEP) + 4);
	sprintf(subs, "\r\n%04X", 0);
	webString += subs;
	for (offset = 0; offset < (sizeof(EEP) + 4); offset++) {
		x = EEPROM.read(EEPROM_START + offset);
		sprintf(subs, " %02X", x);
		webString += subs;
		if (x > 0x7e) x = '.';
		if (x < 0x20) x = '.';
		if (x == 0x3c) x = '.';
		if (x == 0x3e) x = '.';
		ascii[asciioffset++] = x;
		row++;
		if (row == 16) {
			row = 0;
			asciioffset = 0;
			ascii[16] = '\0';
			sprintf(subs, " %s\r\n%04X", ascii, offset + 1);
			webString += subs;
		};
	};
	ascii[asciioffset] = '\0';
	while (row < 16) {
		row++;
		webString += "   ";
	};
	for (int sl = strlen(ascii); sl < 16; sl++) strcat(ascii, " ");
	sprintf(subs, " %s\r\n", ascii);
	webString += subs;
	EEPROM.end();
	xSemaphoreGiveRecursive(eepMutex);
};

/******************************************************
 **  SPECIFIC NODE SETTINGS ***************************
 ******************************************************
 */
static void SetSpecificNodeParameters(void) {

	SetScheduleToDefault();
	strcpy(EEP.sqlserver, SECRET_SQL_SERVER);
	strcpy(EEP.sqluser, SECRET_SQL_USER);
	strcpy(EEP.sqlpswd, SECRET_SQL_PASSWORD);
	strcpy(EEP.ntpserver, "ntp.belnet.be");
	strcpy(EEP.timezone, "CET-1CEST,M3.5.0,M10.5.0/3");
	strcpy(EEP.ftpserver, SECRET_FTP_SERVER);
	strcpy(EEP.ftpuser, SECRET_FTP_USER);
	strcpy(EEP.ftppswd, SECRET_FTP_PASSWORD);

	/**************************************************
	 **** LOCAL DEBUG eSENSOR *************************
	 **************************************************
	 */
	if (strcmp(Hostname, "eSENSOR32_49C514") == 0) {
		strcpy(EEP.description, "eSensor32 Development");
		strcpy(SavedSSID, SECRET_WIFI_SSID);
		strcpy(SavedPWD, SECRET_WIFI_PASSWORD);
		EEP.activesensor = false;
	};

	/**************************************************
	 **** LOCAL eSENSORS ******************************
	 **************************************************
	 */
	if (strcmp(Hostname, "eSENSOR32_A23A9C") == 0) {				// External
		strcpy(EEP.description, "Outside");
		strcpy(SavedSSID, SECRET_WIFI_SSID);
		strcpy(SavedPWD, SECRET_WIFI_PASSWORD);
		EEP.activesensor = true;
	};

	if (strcmp(Hostname, "eSENSOR32_0CF9BC") == 0) {				// Cabanne jardin
		strcpy(EEP.description, "Cabanne");
		strcpy(SavedSSID, SECRET_WIFI_SSID);
		strcpy(SavedPWD, SECRET_WIFI_PASSWORD);
		EEP.activesensor = false;
	};
	if (strcmp(Hostname, "eSENSOR32_498018") == 0) {				// Garage
		strcpy(EEP.description, "Garage");
		strcpy(SavedSSID, SECRET_WIFI_SSID);
		strcpy(SavedPWD, SECRET_WIFI_PASSWORD);
		EEP.activesensor = false;
	};
	if (strcmp(Hostname, "eSENSOR32_B1DE98") == 0) {				// SDB
		strcpy(EEP.description, "Salle de Bain");
		strcpy(SavedSSID, SECRET_WIFI_SSID);
		strcpy(SavedPWD, SECRET_WIFI_PASSWORD);
		EEP.activesensor = false;
	};
}

/******************************************************
 **  SET DEFAULT BRIGHTNESS ***************************
 ******************************************************
 */
static void SetScheduleToDefault(void) {

	int values[24] = { 0,0,0,0,0,0,0,0,1,1,2,2,2,2,2,2,2,2,2,1,1,1,1,0 };
	for (int c = 0; c < 24; c++) {
		EEP.schedule[c] = values[c];
	};
}