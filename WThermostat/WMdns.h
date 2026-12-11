#ifndef W_MDNS_H
#define W_MDNS_H

#ifndef MINIMAL

#include "Arduino.h"
#include "../lib/WAdapter/WAdapter/WDevice.h"
#include "../lib/WAdapter/WAdapter/WNetwork.h"

const byte MDNS_SETTINGS_MAGIC = 0xA5;
const byte MDNS_FLAG_ENABLED   = 0x01;
const byte MDNS_CUSTOM_MAXLEN  = 32;

const char* ID_MDNS PROGMEM   = "mdns";
const char* NAME_MDNS PROGMEM = "mDNS";

const char* PROP_MDNS_MAGIC PROGMEM  = "mdnsMagic";
const char* PROP_MDNS_FLAGS PROGMEM  = "mdnsFlags";
const char* PROP_MDNS_CUSTOM PROGMEM = "mdnsCustom";

class WMdnsDevice : public WDevice {
public:
	WMdnsDevice(WNetwork* network)
		: WDevice(network, ID_MDNS, NAME_MDNS, network->getIdx(), DEVICE_TYPE_NETWORK) {
		this->providingConfigPage = false;
		this->configNeedsReboot = false;
		this->mainDevice = false;
		this->setVisibility(NONE);
		this->mdnsActive = false;
		this->pendingSave = false;

		this->mdnsMagic = network->getSettings()->setByte(PROP_MDNS_MAGIC, MDNS_SETTINGS_MAGIC);
		this->mdnsFlags = network->getSettings()->setByte(PROP_MDNS_FLAGS, MDNS_FLAG_ENABLED);
		this->mdnsCustom = network->getSettings()->setString(PROP_MDNS_CUSTOM, MDNS_CUSTOM_MAXLEN, "");
		this->mdnsMagic->setSettingsNotification(nullptr);
		this->mdnsFlags->setSettingsNotification(nullptr);
		this->mdnsCustom->setSettingsNotification(nullptr);

		// Initialize defaults safely after upgrading from versions that lacked mDNS tail bytes (0xFF in EEPROM)
		if (this->mdnsMagic->getByte() != MDNS_SETTINGS_MAGIC) {
			this->mdnsMagic->setByte(MDNS_SETTINGS_MAGIC);
			this->mdnsFlags->setByte(MDNS_FLAG_ENABLED);
			this->mdnsCustom->setString("");
			this->pendingSave = true;
		} else {
			String cleaned = sanitizeMdnsName(this->mdnsCustom->c_str());
			if (!cleaned.equals(this->mdnsCustom->c_str())) {
				this->mdnsCustom->setString(cleaned.c_str());
				this->pendingSave = true;
			}
		}

		// Register secondary WiFi event handlers so mDNS starts with sanitized <name> (overriding WNetwork's IP-based mDNS)
		this->gotIpHandler = WiFi.onStationModeGotIP([this](const WiFiEventStationModeGotIP&) {
			this->applyMdns();
		});
		this->discHandler = WiFi.onStationModeDisconnected([this](const WiFiEventStationModeDisconnected&) {
			this->stopMdns();
		});
	}

	static String sanitizeMdnsName(const char* raw) {
		if (!raw || !raw[0]) return String("");
		String low;
		for (const char* p = raw; *p; ++p) {
			unsigned char c = static_cast<unsigned char>(*p);
			if (c == ' ' || c == '\t' || c == '\r' || c == '\n') continue;
			if (c >= 'A' && c <= 'Z') c = static_cast<unsigned char>(c + ('a' - 'A'));
			low += static_cast<char>(c);
		}
		while (low.endsWith(".local")) {
			low = low.substring(0, low.length() - 6);
		}
		char out[MDNS_CUSTOM_MAXLEN + 1];
		unsigned int outLen = 0;
		for (unsigned int i = 0; i < low.length() && outLen < MDNS_CUSTOM_MAXLEN; ++i) {
			char c = low.charAt(i);
			if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
				out[outLen++] = c;
			} else if (c == '-' || c == '_' || c == '.') {
				if (outLen > 0 && out[outLen - 1] != '-') {
					out[outLen++] = '-';
				}
			}
		}
		while (outLen > 0 && out[outLen - 1] == '-') {
			outLen--;
		}
		out[outLen] = '\0';
		return String(out);
	}

	bool isMdnsEnabled() const {
		return (this->mdnsFlags != nullptr) && ((this->mdnsFlags->getByte() & MDNS_FLAG_ENABLED) != 0);
	}

	bool isMdnsActive() const {
		return this->mdnsActive;
	}

	bool needsSave() const {
		return this->pendingSave;
	}

	String getDefaultName() const {
		String def = sanitizeMdnsName(this->network->getIdx());
		if (def.length() == 0) {
			char buf[24];
			snprintf(buf, sizeof(buf), "wthermostat-%lx", static_cast<unsigned long>(ESP.getChipId()));
			def = sanitizeMdnsName(buf);
		}
		if (def.length() == 0) {
			def = F("wthermostat");
		}
		return def;
	}

	String getCustomName() const {
		if (this->mdnsCustom == nullptr || this->mdnsCustom->isNull()) return String("");
		return sanitizeMdnsName(this->mdnsCustom->c_str());
	}

	bool isCustom() const {
		return getCustomName().length() > 0;
	}

	String getEffectiveName() const {
		String c = getCustomName();
		return (c.length() > 0) ? c : getDefaultName();
	}

	String getFqdn() const {
		if (!isMdnsEnabled()) return String("");
		return getEffectiveName() + F(".local");
	}

	void applyMdns() {
		MDNS.end();
		this->mdnsActive = false;
		if (!isMdnsEnabled()) {
			this->network->log()->notice(F("mDNS disabled"));
			return;
		}
		if (!this->network->isWifiConnected() || this->network->isSoftAP()) {
			return;
		}
		String host = getEffectiveName();
		this->network->log()->notice(F("mDNS init: %s.local"), host.c_str());
		if (MDNS.begin(host.c_str())) {
			MDNS.addService(STR_HTTP, STR_TCP, httpPort);
			String url = String(STR_HTTP) + F("://") + host + F(".local") + String(URI_THINGS);
			MDNS.addServiceTxt(STR_HTTP, STR_TCP, STR_URL, url);
			MDNS.addServiceTxt(STR_HTTP, STR_TCP, STR_WEBTHING, STR_TRUE);
			this->mdnsActive = true;
			this->network->log()->notice(F("mDNS responder active at http://%s.local"), host.c_str());
		} else {
			this->network->log()->warning(F("mDNS init failed for %s.local"), host.c_str());
		}
	}

	void stopMdns() {
		MDNS.end();
		this->mdnsActive = false;
	}

	void saveFromNetworkRequest(AsyncWebServerRequest* request) {
		if (!request || !request->hasParam(F("mdnsPresent"))) return;
		bool enabled = getValueOrEmpty(request, "mdnsEnabled").equals("true");
		String custom = sanitizeMdnsName(getValueOrEmpty(request, "mdnsCustom").c_str());
		this->mdnsMagic->setByte(MDNS_SETTINGS_MAGIC);
		this->mdnsFlags->setByte(enabled ? MDNS_FLAG_ENABLED : 0);
		this->mdnsCustom->setString(custom.c_str());
		this->network->log()->notice(F("Saved mDNS config: enabled=%d, custom='%s'"),
			enabled ? 1 : 0, custom.c_str());
	}

	String buildMdnsJson() const {
		bool en = isMdnsEnabled();
		bool cust = isCustom();
		String def = getDefaultName();
		String cName = getCustomName();
		String eff = cust ? cName : def;
		String fqdn = en ? (eff + F(".local")) : String("");
		String j = F("{");
		j += F("\"enabled\":"); j += (en ? F("true") : F("false"));
		j += F(",\"isCustom\":"); j += (cust ? F("true") : F("false"));
		j += F(",\"defaultName\":"); j += mdnsJsonEscape(def.c_str());
		j += F(",\"customName\":"); j += mdnsJsonEscape(cName.c_str());
		j += F(",\"effectiveName\":"); j += mdnsJsonEscape(eff.c_str());
		j += F(",\"fqdn\":"); j += mdnsJsonEscape(fqdn.c_str());
		j += F(",\"active\":"); j += (this->mdnsActive ? F("true") : F("false"));
		j += F("}");
		return j;
	}

	void webserverInitHook(AsyncWebServer* webServer) {
		webServer->on("/api/mdns", HTTP_GET, [this](AsyncWebServerRequest* request) {
			AsyncWebServerResponse* res = request->beginResponse(200, String(F("application/json")), buildMdnsJson());
			res->addHeader(F("Cache-Control"), F("no-store, no-cache, must-revalidate"));
			request->send(res);
		});
		webServer->on("/save_network", HTTP_GET, [this](AsyncWebServerRequest* request) {
			saveFromNetworkRequest(request);
			this->network->handleOnRoot(request);
		});
	}

	bool hasInfoPage() {
		return true;
	}

	void printInfoPage(AsyncResponseStream* page) {
		htmlTableRowTitle(page, F("Status:"));
		page->print(isMdnsEnabled() ? (isCustom() ? F("Enabled (Custom)") : F("Enabled (Default)")) : F("Disabled"));
		htmlTableRowEnd(page);

		htmlTableRowTitle(page, F("Address:"));
		if (isMdnsEnabled()) {
			String fqdn = getFqdn();
			page->print(F("<a href=\"http://"));
			page->print(fqdn);
			page->print(F("\">http://"));
			page->print(fqdn);
			page->print(F("</a>"));
		} else {
			page->print('-');
		}
		htmlTableRowEnd(page);
	}

private:
	WProperty* mdnsMagic;
	WProperty* mdnsFlags;
	WProperty* mdnsCustom;
	bool mdnsActive;
	bool pendingSave;
	WiFiEventHandler gotIpHandler;
	WiFiEventHandler discHandler;

	static String mdnsJsonEscape(const char* s) {
		String out = F("\"");
		if (s) {
			for (const char* p = s; *p; ++p) {
				unsigned char c = static_cast<unsigned char>(*p);
				if (c == '"' || c == '\\') { out += '\\'; out += static_cast<char>(c); }
				else if (c < 0x20) {
					char hex[8];
					snprintf(hex, sizeof(hex), "\\u%04x", c);
					out += hex;
				} else {
					out += static_cast<char>(c);
				}
			}
		}
		out += '"';
		return out;
	}
};

#endif // !MINIMAL
#endif // W_MDNS_H
