/*
 * secrets.example.h
 * Copy this file to secrets.h (in the same folder as eSensor32Claude.ino) and fill in your own values.
 * secrets.h is listed in .gitignore, so it never ends up in the repository.
 */
#ifndef SECRETS_H
#define SECRETS_H

/* Wi-Fi preset for the known sensors (SetSpecificNodeParameters). Other sensors use the WiFiManager portal. */
#define SECRET_WIFI_SSID			"your-ssid"
#define SECRET_WIFI_PASSWORD		"your-wifi-password"

/* MySQL server for the readings, the daily summary and the configuration reports. */
#define SECRET_SQL_SERVER			"sql.example.com"
#define SECRET_SQL_USER				"sql-user"
#define SECRET_SQL_PASSWORD			"sql-password"
#define SECRET_SQL_UPDATES_TABLE	"database.updates"		// table for the configuration reports

/* FTP server for the cloud copy of the settings. */
#define SECRET_FTP_SERVER			"ftp.example.com"
#define SECRET_FTP_USER				"ftp-user"
#define SECRET_FTP_PASSWORD			"ftp-password"

/* Update server: version.txt, version.sha, eSensor32.bin and the Configs folder. No slash at the end. */
#define SECRET_UPDATE_URL			"http://update.example.com"

/* Arduino OTA: SHA-256 of the OTA password, in lowercase hex. */
#define SECRET_OTA_PASSWORD_HASH	"0000000000000000000000000000000000000000000000000000000000000000"

/* Pushover defaults (can be changed in Setup > Notifications). */
#define SECRET_PUSH_TOKEN			"your-pushover-application-token"
#define SECRET_PUSH_USER			"your-pushover-user-key"

#endif
