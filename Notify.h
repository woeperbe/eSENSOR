/*
 * Notify.h
 * Pushover notifications to a phone when the temperature goes above or below a limit.
 *
 * - Secure: HTTPS to api.pushover.net with the server certificate checked against the root certificates
 *   below (no "insecure" mode).
 * - The check runs with every reading (PushCheck, from loop). Messages are queued and sent by the network
 *   worker task (JOB_PUSH), so the web pages never wait for Pushover.
 * - A notification goes out when the temperature crosses a limit. While it stays beyond the limit, it is
 *   repeated every "repeat" minutes (0 = only once). With "back to normal" on, a message is also sent when
 *   the temperature is 0.5 degree back inside the limit (the 0.5 degree avoids a stream of messages when
 *   the temperature hovers around the limit).
 * - /pushtest sends a test message straight away and returns "OK" or the error.
 *
 * Needs, from the sketch: EEP (push* settings), temp, NetJob(), JOB_PUSH, jobTime, debug, TELNET, server.
 */
#ifndef NOTIFY_H
#define NOTIFY_H

#include <WiFiClientSecure.h>
#include <HTTPClient.h>

#define PUSH_URL		"https://api.pushover.net/1/messages.json"
#define PUSH_HYST		0.5f				// degrees back inside the limit before "back to normal"
#define PUSH_MSG_LEN	200

/* Root certificates the Pushover server certificate is checked against. mbedTLS accepts several in one string. */
static const char PUSH_ROOT_CA[] PROGMEM =
	/* DigiCert Global Root G2, valid until 15 Jan 2038: the root Pushover uses (2024) */
	"-----BEGIN CERTIFICATE-----\n"
	"MIIDjjCCAnagAwIBAgIQAzrx5qcRqaC7KGSxHQn65TANBgkqhkiG9w0BAQsFADBh\n"
	"MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3\n"
	"d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBH\n"
	"MjAeFw0xMzA4MDExMjAwMDBaFw0zODAxMTUxMjAwMDBaMGExCzAJBgNVBAYTAlVT\n"
	"MRUwEwYDVQQKEwxEaWdpQ2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j\n"
	"b20xIDAeBgNVBAMTF0RpZ2lDZXJ0IEdsb2JhbCBSb290IEcyMIIBIjANBgkqhkiG\n"
	"9w0BAQEFAAOCAQ8AMIIBCgKCAQEAuzfNNNx7a8myaJCtSnX/RrohCgiN9RlUyfuI\n"
	"2/Ou8jqJkTx65qsGGmvPrC3oXgkkRLpimn7Wo6h+4FR1IAWsULecYxpsMNzaHxmx\n"
	"1x7e/dfgy5SDN67sH0NO3Xss0r0upS/kqbitOtSZpLYl6ZtrAGCSYP9PIUkY92eQ\n"
	"q2EGnI/yuum06ZIya7XzV+hdG82MHauVBJVJ8zUtluNJbd134/tJS7SsVQepj5Wz\n"
	"tCO7TG1F8PapspUwtP1MVYwnSlcUfIKdzXOS0xZKBgyMUNGPHgm+F6HmIcr9g+UQ\n"
	"vIOlCsRnKPZzFBQ9RnbDhxSJITRNrw9FDKZJobq7nMWxM4MphQIDAQABo0IwQDAP\n"
	"BgNVHRMBAf8EBTADAQH/MA4GA1UdDwEB/wQEAwIBhjAdBgNVHQ4EFgQUTiJUIBiV\n"
	"5uNu5g/6+rkS7QYXjzkwDQYJKoZIhvcNAQELBQADggEBAGBnKJRvDkhj6zHd6mcY\n"
	"1Yl9PMWLSn/pvtsrF9+wX3N3KjITOYFnQoQj8kVnNeyIv/iPsGEMNKSuIEyExtv4\n"
	"NeF22d+mQrvHRAiGfzZ0JFrabA0UWTW98kndth/Jsw1HKj2ZL7tcu7XUIOGZX1NG\n"
	"Fdtom/DzMNU+MeKNhJ7jitralj41E6Vf8PlwUHBHQRFXGU7Aj64GxJUTFy8bJZ91\n"
	"8rGOmaFvE7FBcf6IKshPECBV1/MUReXgRPTqh5Uykw7+U0b6LJ3/iyK5S9kJRaTe\n"
	"pLiaWN0bfVKfjllDiIGknibVb63dDcY3fe0Dkhvld1927jyNxF1WW6LZZm6zNTfl\n"
	"MrY=\n"
	"-----END CERTIFICATE-----\n"
	/* ISRG Root X1 (Let's Encrypt), valid until 4 Jun 2035: fallback */
	"-----BEGIN CERTIFICATE-----\n"
	"MIIFazCCA1OgAwIBAgIRAIIQz7DSQONZRGPgu2OCiwAwDQYJKoZIhvcNAQELBQAw\n"
	"TzELMAkGA1UEBhMCVVMxKTAnBgNVBAoTIEludGVybmV0IFNlY3VyaXR5IFJlc2Vh\n"
	"cmNoIEdyb3VwMRUwEwYDVQQDEwxJU1JHIFJvb3QgWDEwHhcNMTUwNjA0MTEwNDM4\n"
	"WhcNMzUwNjA0MTEwNDM4WjBPMQswCQYDVQQGEwJVUzEpMCcGA1UEChMgSW50ZXJu\n"
	"ZXQgU2VjdXJpdHkgUmVzZWFyY2ggR3JvdXAxFTATBgNVBAMTDElTUkcgUm9vdCBY\n"
	"MTCCAiIwDQYJKoZIhvcNAQEBBQADggIPADCCAgoCggIBAK3oJHP0FDfzm54rVygc\n"
	"h77ct984kIxuPOZXoHj3dcKi/vVqbvYATyjb3miGbESTtrFj/RQSa78f0uoxmyF+\n"
	"0TM8ukj13Xnfs7j/EvEhmkvBioZxaUpmZmyPfjxwv60pIgbz5MDmgK7iS4+3mX6U\n"
	"A5/TR5d8mUgjU+g4rk8Kb4Mu0UlXjIB0ttov0DiNewNwIRt18jA8+o+u3dpjq+sW\n"
	"T8KOEUt+zwvo/7V3LvSye0rgTBIlDHCNAymg4VMk7BPZ7hm/ELNKjD+Jo2FR3qyH\n"
	"B5T0Y3HsLuJvW5iB4YlcNHlsdu87kGJ55tukmi8mxdAQ4Q7e2RCOFvu396j3x+UC\n"
	"B5iPNgiV5+I3lg02dZ77DnKxHZu8A/lJBdiB3QW0KtZB6awBdpUKD9jf1b0SHzUv\n"
	"KBds0pjBqAlkd25HN7rOrFleaJ1/ctaJxQZBKT5ZPt0m9STJEadao0xAH0ahmbWn\n"
	"OlFuhjuefXKnEgV4We0+UXgVCwOPjdAvBbI+e0ocS3MFEvzG6uBQE3xDk3SzynTn\n"
	"jh8BCNAw1FtxNrQHusEwMFxIt4I7mKZ9YIqioymCzLq9gwQbooMDQaHWBfEbwrbw\n"
	"qHyGO0aoSCqI3Haadr8faqU9GY/rOPNk3sgrDQoo//fb4hVC1CLQJ13hef4Y53CI\n"
	"rU7m2Ys6xt0nUW7/vGT1M0NPAgMBAAGjQjBAMA4GA1UdDwEB/wQEAwIBBjAPBgNV\n"
	"HRMBAf8EBTADAQH/MB0GA1UdDgQWBBR5tFnme7bl5AFzgAiIyBpY9umbbjANBgkq\n"
	"hkiG9w0BAQsFAAOCAgEAVR9YqbyyqFDQDLHYGmkgJykIrGF1XIpu+ILlaS/V9lZL\n"
	"ubhzEFnTIZd+50xx+7LSYK05qAvqFyFWhfFQDlnrzuBZ6brJFe+GnY+EgPbk6ZGQ\n"
	"3BebYhtF8GaV0nxvwuo77x/Py9auJ/GpsMiu/X1+mvoiBOv/2X/qkSsisRcOj/KK\n"
	"NFtY2PwByVS5uCbMiogziUwthDyC3+6WVwW6LLv3xLfHTjuCvjHIInNzktHCgKQ5\n"
	"ORAzI4JMPJ+GslWYHb4phowim57iaztXOoJwTdwJx4nLCgdNbOhdjsnvzqvHu7Ur\n"
	"TkXWStAmzOVyyghqpZXjFaH3pO3JLF+l+/+sKAIuvtd7u+Nxe5AW0wdeRlN8NwdC\n"
	"jNPElpzVmbUq4JUagEiuTDkHzsxHpFKVK7q4+63SM1N95R1NbdWhscdCb+ZAJzVc\n"
	"oyi3B43njTOQ5yOf+1CceWxG1bQVs5ZufpsMljq4Ui0/1lvh+wjChP4kqKOJ2qxq\n"
	"4RgqsahDYVvTH9w7jXbyLeiNdd8XM2w9U/t7y0Ff/9yi0GE44Za4rF2LN9d11TPA\n"
	"mRGunUHBcnWEvgJBQl9nJEiU0Zsnvgc/ubhPgXRR4Xq37Z0j4r7g1SgEEzwxA57d\n"
	"emyPxgcYxn/eR44/KJ4EBs+lVDR3veyJm+kXQ99b21/+jh5Xos1AnX5iItreGCc=\n"
	"-----END CERTIFICATE-----\n"
	/* USERTrust RSA (Sectigo), valid until 18 Jan 2038: fallback */
	"-----BEGIN CERTIFICATE-----\n"
	"MIIF3jCCA8agAwIBAgIQAf1tMPyjylGoG7xkDjUDLTANBgkqhkiG9w0BAQwFADCB\n"
	"iDELMAkGA1UEBhMCVVMxEzARBgNVBAgTCk5ldyBKZXJzZXkxFDASBgNVBAcTC0pl\n"
	"cnNleSBDaXR5MR4wHAYDVQQKExVUaGUgVVNFUlRSVVNUIE5ldHdvcmsxLjAsBgNV\n"
	"BAMTJVVTRVJUcnVzdCBSU0EgQ2VydGlmaWNhdGlvbiBBdXRob3JpdHkwHhcNMTAw\n"
	"MjAxMDAwMDAwWhcNMzgwMTE4MjM1OTU5WjCBiDELMAkGA1UEBhMCVVMxEzARBgNV\n"
	"BAgTCk5ldyBKZXJzZXkxFDASBgNVBAcTC0plcnNleSBDaXR5MR4wHAYDVQQKExVU\n"
	"aGUgVVNFUlRSVVNUIE5ldHdvcmsxLjAsBgNVBAMTJVVTRVJUcnVzdCBSU0EgQ2Vy\n"
	"dGlmaWNhdGlvbiBBdXRob3JpdHkwggIiMA0GCSqGSIb3DQEBAQUAA4ICDwAwggIK\n"
	"AoICAQCAEmUXNg7D2wiz0KxXDXbtzSfTTK1Qg2HiqiBNCS1kCdzOiZ/MPans9s/B\n"
	"3PHTsdZ7NygRK0faOca8Ohm0X6a9fZ2jY0K2dvKpOyuR+OJv0OwWIJAJPuLodMkY\n"
	"tJHUYmTbf6MG8YgYapAiPLz+E/CHFHv25B+O1ORRxhFnRghRy4YUVD+8M/5+bJz/\n"
	"Fp0YvVGONaanZshyZ9shZrHUm3gDwFA66Mzw3LyeTP6vBZY1H1dat//O+T23LLb2\n"
	"VN3I5xI6Ta5MirdcmrS3ID3KfyI0rn47aGYBROcBTkZTmzNg95S+UzeQc0PzMsNT\n"
	"79uq/nROacdrjGCT3sTHDN/hMq7MkztReJVni+49Vv4M0GkPGw/zJSZrM233bkf6\n"
	"c0Plfg6lZrEpfDKEY1WJxA3Bk1QwGROs0303p+tdOmw1XNtB1xLaqUkL39iAigmT\n"
	"Yo61Zs8liM2EuLE/pDkP2QKe6xJMlXzzawWpXhaDzLhn4ugTncxbgtNMs+1b/97l\n"
	"c6wjOy0AvzVVdAlJ2ElYGn+SNuZRkg7zJn0cTRe8yexDJtC/QV9AqURE9JnnV4ee\n"
	"UB9XVKg+/XRjL7FQZQnmWEIuQxpMtPAlR1n6BB6T1CZGSlCBst6+eLf8ZxXhyVeE\n"
	"Hg9j1uliutZfVS7qXMYoCAQlObgOK6nyTJccBz8NUvXt7y+CDwIDAQABo0IwQDAd\n"
	"BgNVHQ4EFgQUU3m/WqorSs9UgOHYm8Cd8rIDZsswDgYDVR0PAQH/BAQDAgEGMA8G\n"
	"A1UdEwEB/wQFMAMBAf8wDQYJKoZIhvcNAQEMBQADggIBAFzUfA3P9wF9QZllDHPF\n"
	"Up/L+M+ZBn8b2kMVn54CVVeWFPFSPCeHlCjtHzoBN6J2/FNQwISbxmtOuowhT6KO\n"
	"VWKR82kV2LyI48SqC/3vqOlLVSoGIG1VeCkZ7l8wXEskEVX/JJpuXior7gtNn3/3\n"
	"ATiUFJVDBwn7YKnuHKsSjKCaXqeYalltiz8I+8jRRa8YFWSQEg9zKC7F4iRO/Fjs\n"
	"8PRF/iKz6y+O0tlFYQXBl2+odnKPi4w2r78NBc5xjeambx9spnFixdjQg3IM8WcR\n"
	"iQycE0xyNN+81XHfqnHd4blsjDwSXWXavVcStkNr/+XeTWYRUc+ZruwXtuhxkYze\n"
	"Sf7dNXGiFSeUHM9h4ya7b6NnJSFd5t0dCy5oGzuCr+yDZ4XUmFF0sbmZgIn/f3gZ\n"
	"XHlKYC6SQK5MNyosycdiyA5d9zZbyuAlJQG03RoHnHcAP9Dc1ew91Pq7P8yF1m9/\n"
	"qS3fuQL39ZeatTXaw2ewh0qpKJ4jjv9cJ2vhsE/zB+4ALtRZh8tSQZXq9EfX7mRB\n"
	"VXyNWQKV3WKdwrnuWih0hKWbt5DHDAff9Yk2dDLWKMGwsAvgnEzDHNb842m1R0aB\n"
	"L6KCq9NjRHDEjf8tM7qtj3u1cIiuPhnPQCjY/MiQu12ZIvVS5ljFH4gxQ+6IHdfG\n"
	"jjxDah2nGN59PRbxYvnKkKj9\n"
	"-----END CERTIFICATE-----\n";

struct PushMsg { char text[PUSH_MSG_LEN]; };

static QueueHandle_t	pushQueue = NULL;
static int8_t			pushState = 0;			// 1 = above the high limit, -1 = below the low limit, 0 = normal
static uint32_t			pushLastMs = 0;
static char				pushLast[100] = "None yet";	// last result, shown on the Status page

static void PushBegin(void)
{
	if (!pushQueue) pushQueue = xQueueCreate(4, sizeof(PushMsg));
}

static String PushEncode(const char* s)
{
	static const char hex[] = "0123456789ABCDEF";
	String o;
	o.reserve(strlen(s) * 3 + 1);
	for (; *s; s++) {
		uint8_t c = (uint8_t)*s;
		if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') o += (char)c;
		else if (c == ' ') o += '+';
		else {
			o += '%';
			o += hex[c >> 4];
			o += hex[c & 15];
		}
	}
	return o;
}

/* Sends one message now (blocking, 1 to 3 seconds). Call from the worker task or under NET_LOCK. */
static bool PushSend(const char* msg, time_t when)
{
	char res[80];
	bool ok = false;

	if (strlen(EEP.pushtoken) < 10 || strlen(EEP.pushuser) < 10) {
		strcpy(res, "no user key or application token set");
	}
	else if (WiFi.status() != WL_CONNECTED) {
		strcpy(res, "no Wi-Fi");
	}
	else {
		WiFiClientSecure tls;
		tls.setCACert(PUSH_ROOT_CA);
		HTTPClient https;
		https.setConnectTimeout(10000);
		https.setTimeout(10000);
		if (!https.begin(tls, PUSH_URL)) {
			strcpy(res, "could not start HTTPS");
		}
		else {
			https.addHeader("Content-Type", "application/x-www-form-urlencoded");
			String body = "token=" + PushEncode(EEP.pushtoken);
			body += "&user=" + PushEncode(EEP.pushuser);
			body += "&title=" + PushEncode(EEP.description);
			body += "&message=" + PushEncode(msg);
			if (EEP.pushsound[0]) body += "&sound=" + PushEncode(EEP.pushsound);
			int code = https.POST(body);
			String reply = (code > 0) ? https.getString() : String();
			https.end();
			if (code == 200 && reply.indexOf("\"status\":1") >= 0) {
				ok = true;
				strcpy(res, "sent");
			}
			else if (code < 0) snprintf(res, sizeof(res), "%s", HTTPClient::errorToString(code).c_str());
			else {
				/* Pushover explains the problem in "errors":["..."] */
				int e = reply.indexOf("\"errors\":[\"");
				String why = (e >= 0) ? reply.substring(e + 11, reply.indexOf('"', e + 11)) : String("");
				snprintf(res, sizeof(res), "HTTP %d %s", code, why.c_str());
			}
		}
	}
	snprintf(pushLast, sizeof(pushLast), "%02d:%02d %d/%d: %s", hour(when), minute(when), day(when), month(when), res);
	if (debug) TELNET.printf("Pushover: %s -> %s\r\n", msg, res);
	return ok;
}

/* Worker task: send everything that is queued. */
static void PushSendQueued(void)
{
	PushMsg m;
	if (!pushQueue) return;
	while (xQueueReceive(pushQueue, &m, 0) == pdTRUE) {
		for (uint8_t attempt = 0; attempt < 3; attempt++) {
			if (PushSend(m.text, jobTime)) break;
			delay(2000);
		}
	}
}

static void PushQueue(const char* fmt, float t, float limit)
{
	PushMsg m;
	snprintf(m.text, sizeof(m.text), fmt, t, limit);
	if (pushQueue && xQueueSend(pushQueue, &m, 0) == pdTRUE) NetJob(JOB_PUSH);
}

/* Call with every good reading. */
static void PushCheck(float t)
{
	if (!EEP.pushenable) {
		pushState = 0;
		return;
	}
	bool hi = EEP.pushhighon && t > EEP.pushhigh;
	bool lo = EEP.pushlowon && t < EEP.pushlow;
	if (hi || lo) {
		int8_t s = hi ? 1 : -1;
		float lim = hi ? EEP.pushhigh : EEP.pushlow;
		if (pushState != s) {
			PushQueue(hi ? "Temperature %.1f \xC2\xB0""C is above the limit of %.1f \xC2\xB0""C."
				: "Temperature %.1f \xC2\xB0""C is below the limit of %.1f \xC2\xB0""C.", t, lim);
			pushState = s;
			pushLastMs = millis();
		}
		else if (EEP.pushrepeat > 0 && millis() - pushLastMs >= (uint32_t)EEP.pushrepeat * 60000UL) {
			PushQueue(hi ? "Temperature %.1f \xC2\xB0""C is still above the limit of %.1f \xC2\xB0""C."
				: "Temperature %.1f \xC2\xB0""C is still below the limit of %.1f \xC2\xB0""C.", t, lim);
			pushLastMs = millis();
		}
	}
	else if (pushState != 0) {
		bool back = (pushState == 1) ? (!EEP.pushhighon || t <= EEP.pushhigh - PUSH_HYST)
			: (!EEP.pushlowon || t >= EEP.pushlow + PUSH_HYST);
		if (back) {
			if (EEP.pushrecover)
				PushQueue((pushState == 1) ? "Temperature %.1f \xC2\xB0""C is back below the limit of %.1f \xC2\xB0""C."
					: "Temperature %.1f \xC2\xB0""C is back above the limit of %.1f \xC2\xB0""C.", t,
					(pushState == 1) ? EEP.pushhigh : EEP.pushlow);
			pushState = 0;
		}
	}
}

#endif
