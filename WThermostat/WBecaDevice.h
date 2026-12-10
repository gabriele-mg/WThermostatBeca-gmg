#ifndef BECAMCU_H
#define	BECAMCU_H 

#include "Arduino.h"
#include <ESP8266WiFi.h>
#include <EEPROM.h>
#include "../lib/WAdapter/WAdapter/WDevice.h"
#include "../lib/WAdapter/WAdapter/WPage.h"
#include "WClock.h"
#ifndef MINIMAL
#include "web_assets_gz.h"
#endif
const static char GMG_THERM_INFO[]                  PROGMEM = R"=====(
<div class="hint-box">
	If you have any questions see documentation at
	<a href="https://github.com/gabriele-mg/WThermostatBeca-gmg/blob/master/Configuration.md" target="_blank">github.com/gabriele-mg/WThermostatBeca-gmg/blob/master/Configuration.md</a>
</div>
)=====";
const static char HTTP_HOME_DASHBOARD_TMPL[]        PROGMEM = R"=====(
<div id="wt-app" data-init="%s">
  <div class="top-bar">
    <div class="brand-wrap">
      <div class="brand-title"><span id="wt-name">%s</span></div>
      <div class="brand-sub" id="wt-meta">WThermostatBeca</div>
    </div>
    <div class="top-actions">
      <span id="wt-status" class="pill"><span class="dot"></span>Loading...</span>
      <span id="wt-mqtt" class="pill" hidden><span class="dot"></span>MQTT</span>
      <button type="button" class="btn btn-sm" data-theme-toggle>Theme</button>
    </div>
  </div>
  <div class="dash-grid">
    <div class="card dial-card">
      <div id="wt-dial" class="dial"></div>
      <div class="stepper-row">
        <button type="button" id="wt-minus" class="step-btn" aria-label="Decrease target">-</button>
        <button type="button" id="wt-power" class="power-btn is-off">Power Off</button>
        <button type="button" id="wt-plus" class="step-btn" aria-label="Increase target">+</button>
      </div>
    </div>
    <div class="stack">
      <div class="card">
        <div class="card-title">Mode</div>
        <div id="wt-modes" class="segments"></div>
      </div>
      <div class="card">
        <div class="card-title">Preset</div>
        <div id="wt-presets" class="segments"></div>
      </div>
      <div class="card" id="wt-fan-card" hidden>
        <div class="card-title">Fan Speed</div>
        <div id="wt-fans" class="segments"></div>
      </div>
      <div class="card">
        <div class="card-title">Controls</div>
        <div class="toggle-list">
          <div class="toggle-row">
            <div class="toggle-label"><strong>Keypad Lock</strong><small>Disable physical touch buttons</small></div>
            <button type="button" id="wt-lock" class="toggle-btn" aria-pressed="false"></button>
          </div>
          <div class="toggle-row">
            <div class="toggle-label"><strong>Eco Mode</strong><small>Away energy-saving target</small></div>
            <button type="button" id="wt-eco" class="toggle-btn" aria-pressed="false"></button>
          </div>
          <div class="toggle-row">
            <div class="toggle-label"><strong>Switch Back to Auto</strong><small>Resume schedule on next period</small></div>
            <button type="button" id="wt-switch-auto" class="toggle-btn" aria-pressed="false"></button>
          </div>
        </div>
      </div>
    </div>
  </div>
  <div class="program-card">
    <div class="program-meta">
      <strong>Schedule Program</strong>
      <span id="wt-next-sched">Loading schedule...</span>
    </div>
    <a class="btn btn-sm btn-primary" href="/thermostat_schedules">Edit Schedules</a>
  </div>
  <details class="tools">
    <summary>Settings &amp; Device Tools</summary>
    <div class="tools-body">
      <div class="nav-grid">
        <a class="btn" href="/thermostat_schedules">Schedules</a>
        <a class="btn" href="/thermostat">Thermostat Config</a>
        <a class="btn" href="/clock">Clock &amp; NTP</a>
        <a class="btn" href="/wifi">Wi-Fi &amp; MQTT</a>
        <a class="btn" href="/logging">Logging Config</a>
        <a class="btn" href="/logging_weblog">Live Weblog</a>
        <a class="btn" href="/info">Device Info</a>
        <a class="btn" href="/firmware">Firmware OTA</a>
        <a class="btn btn-danger" href="/thermostat_reinit">Reinit MCU</a>
        <a class="btn btn-danger" href="/reset" onclick="return confirm('Reboot thermostat?')">Reboot Device</a>
      </div>
      <div id="wt-hass-actions" class="action-bar" hidden>
        <button type="button" id="wt-hass-add" class="btn btn-sm">Push HA Discovery</button>
        <button type="button" id="wt-hass-del" class="btn btn-sm btn-danger">Remove HA Discovery</button>
      </div>
      <div id="wt-toast" class="toast"></div>
    </div>
  </details>
</div>
<script defer src="/ui/home.js"></script>
)=====";

// see https://www.home-assistant.io/docs/mqtt/discovery/ 
// and https://www.home-assistant.io/integrations/climate.mqtt/
// LWT = Last Will & Testament
const static char MQTT_HASS_AUTODISCOVERY_CLIMATE[]         PROGMEM = R"=====({"name":null,"def_ent_id":"climate.%s","uniq_id":"%s","dev":{"ids":["%s"],"name":"%s","mdl":"%s","sw":"%s","mf":"WThermostatBeca","cu":"http://%s/config/"},"~":"%s","avty_t":"~/tele/LWT","pl_avail":"Online","pl_not_avail":"Offline","act_t":"~/stat/things/thermostat/properties","act_tpl":"{{value_json.action}}","mode_cmd_t":"~/cmnd/things/thermostat/properties/mode","mode_stat_t":"~/stat/things/thermostat/properties","mode_stat_tpl":"{{value_json.mode}}","temp_cmd_t":"~/cmnd/things/thermostat/properties/targetTemperature","temp_stat_t":"~/stat/things/thermostat/properties","temp_stat_tpl":"{{value_json.targetTemperature}}","curr_temp_t":"~/stat/things/thermostat/properties","curr_temp_tpl":"{{value_json.temperature}}","pr_mode_cmd_t":"~/cmnd/things/thermostat/properties/preset","pr_mode_stat_t":"~/stat/things/thermostat/properties","pr_mode_val_tpl":"{{value_json.preset}}","pr_modes":["away"],"min_temp":5,"max_temp":35,"temp_step":%s,"temp_unit":"C","modes":["heat","auto","off"]})=====";
const static char MQTT_HASS_AUTODISCOVERY_AIRCO[]         PROGMEM = R"=====({"name":null,"def_ent_id":"climate.%s","uniq_id":"%s","dev":{"ids":["%s"],"name":"%s","mdl":"%s","sw":"%s","mf":"WThermostatBeca","cu":"http://%s/config/"},"~":"%s","avty_t":"~/tele/LWT","pl_avail":"Online","pl_not_avail":"Offline","act_t":"~/stat/things/thermostat/properties","act_tpl":"{{value_json.action}}","mode_cmd_t":"~/cmnd/things/thermostat/properties/mode","mode_stat_t":"~/stat/things/thermostat/properties","mode_stat_tpl":"{{value_json.mode}}","temp_cmd_t":"~/cmnd/things/thermostat/properties/targetTemperature","temp_stat_t":"~/stat/things/thermostat/properties","temp_stat_tpl":"{{value_json.targetTemperature}}","curr_temp_t":"~/stat/things/thermostat/properties","curr_temp_tpl":"{{value_json.temperature}}","fan_mode_cmd_t":"~/cmnd/things/thermostat/properties/fanMode","fan_mode_stat_t":"~/stat/things/thermostat/properties","fan_mode_stat_tpl":"{{'None' if value_json.fanMode in ('','none') else value_json.fanMode}}","fan_modes":["auto","low","medium","high"],"pr_mode_cmd_t":"~/cmnd/things/thermostat/properties/preset","pr_mode_stat_t":"~/stat/things/thermostat/properties","pr_mode_val_tpl":"{{value_json.preset}}","pr_modes":["away","scheduler"],"min_temp":10,"max_temp":35,"temp_step":%s,"temp_unit":"C","modes":["heat","cool","fan_only","off"]})=====";
const static char MQTT_HASS_AUTODISCOVERY_SENSOR[]         PROGMEM = R"=====({"name":"Temperature","def_ent_id":"sensor.%s_temperature","uniq_id":"%s","dev_cla":"temperature","stat_cla":"measurement","unit_of_meas":"°C","dev":{"ids":["%s"]},"~":"%s","avty_t":"~/tele/LWT","pl_avail":"Online","pl_not_avail":"Offline","stat_t":"~/stat/things/thermostat/properties","val_tpl":"{{value_json.temperature}}"})=====";
const static char MQTT_HASS_AUTODISCOVERY_SENSORFLOOR[]         PROGMEM = R"=====({"name":"Floor Temperature","def_ent_id":"sensor.%s_floor_temperature","uniq_id":"%s","dev_cla":"temperature","stat_cla":"measurement","unit_of_meas":"°C","dev":{"ids":["%s"]},"~":"%s","avty_t":"~/tele/LWT","pl_avail":"Online","pl_not_avail":"Offline","stat_t":"~/stat/things/thermostat/properties","val_tpl":"{{value_json.floorTemperature}}"})=====";
const static char MQTT_HASS_AUTODISCOVERY_SENSORRSSI[]         PROGMEM = R"=====({"name":"WiFi RSSI","def_ent_id":"sensor.%s_wifi_rssi","uniq_id":"%s","dev_cla":"signal_strength","stat_cla":"measurement","ent_cat":"diagnostic","unit_of_meas":"dBm","dev":{"ids":["%s"]},"~":"%s","avty_t":"~/tele/LWT","pl_avail":"Online","pl_not_avail":"Offline","stat_t":"~/stat/things/network/properties","val_tpl":"{{value_json.rssi}}"})=====";
const static char MQTT_HASS_AUTODISCOVERY_SENSORIP[]         PROGMEM = R"=====({"name":"IP","def_ent_id":"sensor.%s_ip","uniq_id":"%s","ic":"mdi:ip-network","ent_cat":"diagnostic","dev":{"ids":["%s"]},"~":"%s","avty_t":"~/tele/LWT","pl_avail":"Online","pl_not_avail":"Offline","stat_t":"~/stat/things/thermostat/properties","val_tpl":"{{value_json.ip}}"})=====";
const static char MQTT_HASS_AUTODISCOVERY_SWITCH[]         PROGMEM = R"=====({"name":"%s","def_ent_id":"switch.%s_%s","uniq_id":"%s","ic":"%s","ent_cat":"config","dev":{"ids":["%s"]},"~":"%s","avty_t":"~/tele/LWT","pl_avail":"Online","pl_not_avail":"Offline","cmd_t":"~/cmnd/things/thermostat/properties/%s","stat_t":"~/stat/things/thermostat/properties","val_tpl":"{{'true' if value_json.%s else 'false'}}","pl_on":"true","pl_off":"false"})=====";

const static char PAGE_BECA_JS[]           PROGMEM = R"=====(
TODO
)=====";

#define COUNT_DEVICE_MODELS 2
#define MODEL_BHT_002_GBLW 0
#define MODEL_BAC_002_ALW 1
#define HEARTBEAT_INTERVAL 10000
#define MINIMUM_INTERVAL 2000
#define STATE_COMPLETE 6
#define PIN_STATE_HEATING_RELAY 5
#define PIN_STATE_COOLING_RELAY 4
#define ECOMODETEMP 20.0
#define ECOMODETEMP_COOL 26.0
// tuya doc says local time seconds is from 0 to 15 but this seems to be not right
// for beca
#define SECONDS_DIVIDER 1

const unsigned char COMMAND_START[] = {0x55, 0xAA};
const char AR_COMMAND_END = '\n';
const String SCHEDULES = "schedules";
const String MCUCOMMAND = "mcucommand";
const char* SCHEDULES_MODE_OFF PROGMEM = "off";
const char* SCHEDULES_MODE_AUTO PROGMEM = "auto";
// HOLD_MODE is an alias for SCHEDULE_MODE - Just Different Names/attributes
// special for HASS
const char* HOLD_STATE_MANUAL PROGMEM = "manual";
const char* HOLD_STATE_SCHEDULER PROGMEM = "scheduler";
const char* HOLD_STATE_ECO PROGMEM = "eco";
const char* HOLD_STATE_OFF PROGMEM = "off";
const char* SYSTEM_MODE_NONE PROGMEM = "none";
const char* SYSTEM_MODE_COOL PROGMEM = "cool";
const char* SYSTEM_MODE_HEAT PROGMEM = "heat";
const char* SYSTEM_MODE_FAN PROGMEM = "fan_only";
const char* STATE_OFF PROGMEM = "off";
const char* STATE_HEATING PROGMEM = "heating";
const char* STATE_COOLING PROGMEM = "cooling";
const char* STATE_FAN PROGMEM = "fan";
const char* FAN_MODE_NONE PROGMEM = "none";
const char* FAN_MODE_AUTO PROGMEM = "auto";
const char* FAN_MODE_LOW  PROGMEM = "low";
const char* FAN_MODE_MEDIUM  PROGMEM = "medium";
const char* FAN_MODE_HIGH PROGMEM = "high";
const char* MODE_OFF  PROGMEM = "off";
const char* MODE_AUTO PROGMEM = "auto";
const char* MODE_HEAT PROGMEM = "heat";
const char* MODE_COOL PROGMEM = "cool";
const char* MODE_FAN  PROGMEM = "fan_only";
const char* PRESET_NONE PROGMEM = "none";
const char* PRESET_AWAY PROGMEM = "away";
const char* PRESET_SCHEDULER PROGMEM = "scheduler";
const char* ACTION_OFF  PROGMEM = "off";
const char* ACTION_COOLING  PROGMEM = "cooling";
const char* ACTION_HEATING  PROGMEM = "heating";
const char* ACTION_IDLE  PROGMEM = "idle";
const char* ACTION_FAN PROGMEM = "fan";

const char* ID_THERMOSTAT PROGMEM = "thermostat";
const char* NAME_THERMOSTAT PROGMEM = "Thermostat";

const char* PROP_BECABITS1 PROGMEM = "becabits1";
const char* PROP_BECABITS2 PROGMEM = "becabits2";
const char* PROP_THERMOSTATMODEL PROGMEM = "thermostatModel";
const char* PROP_SCHEDULESDAYOFFSET PROGMEM = "schedulesDayOffset";
const char* PROP_SUPPORTHEATINGRELAY PROGMEM = "supportingHeatingRelay";
const char* PROP_SUPPORTCOOLINGRELAY PROGMEM = "supportingCoolingRelay";
const char* PROP_DEADZONETEMP PROGMEM = "deadzoneTemp";
const char* PROP_BECARES1 PROGMEM = "becares1";
const char* PROP_BECARES2 PROGMEM = "becares2";
const char* PROP_BECARES3 PROGMEM = "becares3";
const char* PROP_BECARES4 PROGMEM = "becares4";
const char* PROP_BECARES5 PROGMEM = "becares5";
const char* PROP_BECARES6 PROGMEM = "becares6";
const char* PROP_BECARES7 PROGMEM = "becares7";
const char* PROP_BECARES8 PROGMEM = "becares8";
const char* PROP_SWITCHBACKTOAUTO PROGMEM = "switchBackToAuto";
const char* TITL_SWITCHBACKTOAUTO PROGMEM = "switch Back from Manual to Auto at next Schedule";
const char* PROP_FLOORSENSOR PROGMEM = "floorSensor";
const char* PROP_PRECISION PROGMEM = "precision";
const char* PROP_ACTUALTEMPERATURE PROGMEM = "temperature";
const char* TITL_ACTUALTEMPERATURE PROGMEM = "Actual";
const char* PROP_TARGETTEMPERATURE PROGMEM = "targetTemperature";
const char* TITL_TARGETTEMPERATURE PROGMEM = "Target";
const char* PROP_DEVICEON PROGMEM = "deviceOn";
const char* TITL_DEVICEON PROGMEM = "Power";
const char* PROP_SCHEDULESMODE PROGMEM = "schedulesMode";
const char* TITL_SCHEDULESMODE PROGMEM = "Schedules";
const char* PROP_HOLDSTATE PROGMEM = "holdState";
const char* PROP_ECOMODE PROGMEM = "ecoMode";
const char* TITL_ECOMODE PROGMEM = "Eco";
const char* PROP_LOCK PROGMEM = "locked";
const char* TITL_LOCK PROGMEM = "Lock";
const char* PROP_FLOORTEMPERATUR PROGMEM = "floorTemperature";
const char* TITL_FLOORTEMPERATUR PROGMEM = "Floor";
const char* PROP_SYSTEMMODE PROGMEM = "systemMode";
const char* TITL_SYSTEMMODE PROGMEM = "System Mode";
const char* PROP_FANMODE PROGMEM = "fanMode";
const char* TITL_FANMODE PROGMEM = "Fan";
const char* PROP_MODE PROGMEM = "mode";
const char* TITL_MODE PROGMEM = "Mode";
const char* PROP_PRESET PROGMEM = "preset";
const char* TITL_PRESET PROGMEM = "Preset";
const char* PROP_ACTION PROGMEM = "action";
const char* TITL_ACTION PROGMEM = "Action";
const char* PROP_STATE PROGMEM = "state";
const char* TITL_STATE PROGMEM = "State";
const char* PROP_MCUID PROGMEM = "mcuId";

const char* ATTYPE_SCHEDULESMODE PROGMEM = "ThermostatSchedulesModeProperty";
const char* ATTYPE_HOLDSTATE PROGMEM = "ThermostatHoldStateProperty";
const char* ATTYPE_MODE PROGMEM = "ThermostatModeProperty";
const char* ATTYPE_PRESET PROGMEM = "ThermostatPresetProperty";
const char* ATTYPE_FANMODE PROGMEM = "FanModeProperty";
const char* ATTYPE_ACTION PROGMEM = "ThermostatActionProperty";
const char* ATTYPE_HEATINGCOOLING PROGMEM = "HeatingCoolingProperty";


const char* ID_PAGE_SCHEDULE PROGMEM = "schedules";
const char* TITLE_PAGE_SCHEDULE PROGMEM = "Configure Schedules";
const char* ID_PAGE_REINIT PROGMEM = "reinit";
const char* TITLE_PAGE_REINIT PROGMEM = "Reinit Thermostat";

const byte STORED_FLAG_BECA = 0x36;
const char SCHEDULES_PERIODS[] = "123456";
const char SCHEDULES_DAYS[] = "wau";

const byte BECABITS1_RELAY_HEAT    =   1;
const byte BECABITS1_RELAY_COOL    =   2;
const byte BECABITS1_TEMP_01        =   4;
const byte BECABITS1_TEMP_10        =   8;
const byte BECABITS1_SWITCHBACKOFF  =  16;
const byte BECABITS1_FLOORSENSOR    =  32;

const byte devicesWithHassAutodiscoverSupport[] = {
	MODEL_BHT_002_GBLW,
	MODEL_BAC_002_ALW
	};

//typedef 
typedef enum mcuNetworkMode
{
	MCU_NETWORKMODE_SMARTCONFIG = 0x00,
	MCU_NETWORKMODE_APCONFIG = 0x01,
	MCU_NETWORKMODE_NOTCONNECTED = 0x02,
	MCU_NETWORKMODE_CONNECTED = 0x03,
	MCU_NETWORKMODE_CONNECTEDCLOUD = 0x04,
	MCU_NETWORKMODE_POWERSAVE = 0x05
} mcuNetworkMode_t;

class WBecaDevice: public WDevice {
public:
    typedef std::function<bool()> THandlerFunction;
    typedef std::function<bool(const char*)> TCommandHandlerFunction;

    WBecaDevice(WNetwork* network, WClock* wClock)
    	: WDevice(network, ID_THERMOSTAT, NAME_THERMOSTAT, network->getIdx(), DEVICE_TYPE_THERMOSTAT) {
		
    	this->receivingDataFromMcu = false;
    	this->internalStateUpdate = false;
    	this->schedulesChanged = false;
    	this->schedulesPendingMqttNotify = false;
		this->providingConfigPage = true;
		this->currentSchedulePeriod = -1;
		this->targetTemperatureManualMode = 0.0;
    	this->wClock = wClock;
    	this->systemMode = nullptr;
		this->setMqttRetain(true);
		this->stateNotifyInterval=60000;
		this->onConfigurationRequest=nullptr;
		this->onPowerButtonOn=nullptr;
		this->lastSerialByteMillis = 0;
		this->lastMcuInitStepMillis = 0;
		this->mcuInitSawDpInState6 = false;
		memset(schedules, 0, sizeof(schedules));
		network->log()->trace(F("Beca start (%d)"), ESP.getMaxFreeBlockSize());
		startMcuInitialize();
		/* properties */

		if (network->getSettingsOld()){
			if (network->getSettingsOld()->getNetworkSettingsVersion()==NETWORKSETTINGS_PRE_FAS114){
				network->log()->notice(F("Reading BecaDeviceSettings PRE_FAS114"));
				network->getSettingsOld()->setByte(PROP_BECABITS1, 0x00);
				network->getSettingsOld()->setByte(PROP_BECABITS2, 0x00);
				network->getSettingsOld()->setByte(PROP_THERMOSTATMODEL, MODEL_BHT_002_GBLW);
				network->getSettingsOld()->setByte(PROP_SCHEDULESDAYOFFSET, 0);
			} else if (network->getSettingsOld()->getApplicationSettingsVersion()==network->getSettingsOld()->getApplicationSettingsCurrent()-1){
				network->log()->notice(F("Reading BecaDeviceSettings FLAG_OPTIONS_APPLICATION -1"));
				network->getSettingsOld()->setByte(PROP_BECABITS1, 0x00);
				network->getSettingsOld()->setByte(PROP_BECABITS2, 0x00);
				network->getSettingsOld()->setByte(PROP_THERMOSTATMODEL, MODEL_BHT_002_GBLW);
				network->getSettingsOld()->setByte(PROP_SCHEDULESDAYOFFSET, 0);
			}
		}

		network->log()->trace(F("Beca settings (%d)"), ESP.getMaxFreeBlockSize());
		// read beca bits 
		this->becaBits1 = network->getSettings()->setByte(PROP_BECABITS1,
			(network->getSettingsOld() && network->getSettingsOld()->existsSetting(PROP_BECABITS1) ? network->getSettingsOld()->getByte(PROP_BECABITS1) : 0x00));
		this->becaBits2 = network->getSettings()->setByte(PROP_BECABITS2,
			(network->getSettingsOld() && network->getSettingsOld()->existsSetting(PROP_BECABITS2) ? network->getSettingsOld()->getByte(PROP_BECABITS2) : 0x00));
		// Split mqtt setting into bits - so we keep settings storage compatibility
		if (this->becaBits1->getByte() == 0xFF) this->becaBits1->setByte(BECABITS1_RELAY_HEAT); // compatibility

		// Heating Relay and State property
		this->supportingHeatingRelay = new WProperty(PROP_SUPPORTHEATINGRELAY, nullptr, BOOLEAN);
		this->supportingHeatingRelay->setBoolean(this->becaBits1->getByte() & BECABITS1_RELAY_HEAT);
		this->supportingCoolingRelay = new WProperty(PROP_SUPPORTCOOLINGRELAY, nullptr, BOOLEAN);
		this->supportingCoolingRelay->setBoolean(this->becaBits1->getByte() & BECABITS1_RELAY_COOL);

		if (this->supportingHeatingRelay->getBoolean() && this->supportingCoolingRelay->getBoolean()) {
			this->supportingCoolingRelay->setBoolean(false);
		}

		this->deadzoneTemp = network->getSettings()->setByte(PROP_DEADZONETEMP, 1);
		this->deadzoneTemp->setByte(constrain(this->deadzoneTemp->getByte(), 1, 5));


		// some reserved Bytes
		network->getSettings()->setByte(PROP_BECARES1, 255);
		network->getSettings()->setByte(PROP_BECARES2, 255);
		network->getSettings()->setByte(PROP_BECARES3, 255);
		network->getSettings()->setByte(PROP_BECARES4, 255);
		network->getSettings()->setByte(PROP_BECARES5, 255);
		network->getSettings()->setByte(PROP_BECARES6, 255);
		network->getSettings()->setByte(PROP_BECARES7, 255);
		network->getSettings()->setByte(PROP_BECARES8, 255);
		

		network->log()->trace(F("Beca settings switchBackToAuto (%d)"), ESP.getMaxFreeBlockSize());
		// switch back property
		this->switchBackToAuto = new WProperty(PROP_SWITCHBACKTOAUTO, TITL_SWITCHBACKTOAUTO, BOOLEAN);
		this->switchBackToAuto->setBoolean(!(this->becaBits1->getByte() & BECABITS1_SWITCHBACKOFF));
		this->switchBackToAuto->setVisibility(ALL);
		this->switchBackToAuto->setReadOnly(false);
		this->switchBackToAuto->setMqttSendChangedValues(true);
		this->switchBackToAuto->setOnChange(std::bind(&WBecaDevice::saveSettings, this, std::placeholders::_1));
		this->addProperty(switchBackToAuto);
		network->log()->trace(F("Beca settings switchBackToAuto done (%d)"), ESP.getMaxFreeBlockSize());

		// Floor Sensor 
		this->floorSensor = new WProperty(PROP_FLOORSENSOR, nullptr, BOOLEAN);
		this->floorSensor->setBoolean(this->becaBits1->getByte() & BECABITS1_FLOORSENSOR);

		// precicion (must be initialized before Temperature Values)
		this->temperaturePrecision = new WProperty(PROP_PRECISION, nullptr, DOUBLE);
		if (this->becaBits1->getByte() & BECABITS1_TEMP_01){
			this->temperaturePrecision->setDouble(0.1f);
		} else if (this->becaBits1->getByte() & BECABITS1_TEMP_10){
			this->temperaturePrecision->setDouble(1.0f);
		} else {
			this->temperaturePrecision->setDouble(0.5f);
		}
		this->temperaturePrecision->setReadOnly(true);


    	this->actualTemperature = new WTemperatureProperty(PROP_ACTUALTEMPERATURE, TITL_ACTUALTEMPERATURE);
    	this->actualTemperature->setReadOnly(true);
		this->actualTemperature->setOnChange(std::bind(&WBecaDevice::onChangeActualTemperature, this, std::placeholders::_1));
		this->actualTemperature->setMqttSendChangedValues(true);
    	this->addProperty(actualTemperature);
		network->log()->trace(F("Beca settings actualTemperature done (%d)"), ESP.getMaxFreeBlockSize());

    	this->targetTemperature = new WTargetTemperatureProperty(PROP_TARGETTEMPERATURE, TITL_TARGETTEMPERATURE);//, 12.0, 28.0);
    	this->targetTemperature->setMultipleOf(getTemperaturePrecision());
    	this->targetTemperature->setOnChange(std::bind(&WBecaDevice::onChangeTargetTemperature, this, std::placeholders::_1));
    	//this->targetTemperature->setOnValueRequest([this](WProperty* p) {updateTargetTemperature();});
		this->targetTemperature->setMqttSendChangedValues(true);
    	this->addProperty(targetTemperature);
		network->log()->trace(F("Beca settings targetTemperature done (%d)"), ESP.getMaxFreeBlockSize());


    	this->deviceOn = new WOnOffProperty(PROP_DEVICEON, TITL_DEVICEON);
    	this->deviceOn->setOnChange(std::bind(&WBecaDevice::deviceOnToMcu, this, std::placeholders::_1));
		this->deviceOn->setMqttSendChangedValues(true);
    	this->addProperty(deviceOn);
		network->log()->trace(F("Beca settings deviceOn done (%d)"), ESP.getMaxFreeBlockSize());
		
		this->schedulesMode = new WProperty(PROP_SCHEDULESMODE, TITL_SCHEDULESMODE, STRING);
		this->schedulesMode->setAtType(ATTYPE_SCHEDULESMODE);
		this->schedulesMode->addEnumString(SCHEDULES_MODE_OFF);
		this->schedulesMode->addEnumString(SCHEDULES_MODE_AUTO);
		this->schedulesMode->setOnChange(std::bind(&WBecaDevice::schedulesModeToMcu, this, std::placeholders::_1));
		this->schedulesMode->setMqttSendChangedValues(true);
		this->addProperty(schedulesMode);
		network->log()->trace(F("Beca settings schedulesMode done (%d)"), ESP.getMaxFreeBlockSize());

		this->holdState = new WProperty(PROP_HOLDSTATE, nullptr, STRING);
		this->holdState->setAtType(ATTYPE_HOLDSTATE);
		this->holdState->addEnumString(HOLD_STATE_MANUAL);
		this->holdState->addEnumString(HOLD_STATE_SCHEDULER);
		this->holdState->addEnumString(HOLD_STATE_ECO);
		this->holdState->addEnumString(HOLD_STATE_OFF);
		this->holdState->setOnChange(std::bind(&WBecaDevice::holdStateToScheduleMode, this, std::placeholders::_1));
		this->holdState->setOnValueRequest(std::bind(&WBecaDevice::holdStateRequest, this, std::placeholders::_1));
		this->holdState->setMqttSendChangedValues(true);
		this->holdState->setVisibility(MQTT);
		this->addProperty(holdState);
		network->log()->trace(F("Beca settings holdState done (%d)"), ESP.getMaxFreeBlockSize());

    	this->ecoMode = new WOnOffProperty(PROP_ECOMODE, TITL_ECOMODE);
    	this->ecoMode->setOnChange(std::bind(&WBecaDevice::ecoModeToMcu, this, std::placeholders::_1));
    	this->ecoMode->setVisibility(ALL);
		this->ecoMode->setMqttSendChangedValues(true);
    	this->addProperty(ecoMode);
		network->log()->trace(F("Beca settings ecoMode done (%d)"), ESP.getMaxFreeBlockSize());

    	this->locked = new WOnOffProperty(PROP_LOCK, TITL_LOCK);
    	this->locked->setOnChange(std::bind(&WBecaDevice::lockedToMcu, this, std::placeholders::_1));
    	this->locked->setVisibility(ALL);
		this->locked->setMqttSendChangedValues(true);
    	this->addProperty(locked);
		network->log()->trace(F("Beca settings locked done (%d)"), ESP.getMaxFreeBlockSize());


		network->log()->trace(F("Beca settings model (%d)"), ESP.getMaxFreeBlockSize());
    	//Model
    	this->actualFloorTemperature = nullptr;
    	this->thermostatModel = network->getSettings()->setByte(PROP_THERMOSTATMODEL,
			(network->getSettingsOld() && network->getSettingsOld()->existsSetting(PROP_THERMOSTATMODEL) ? network->getSettingsOld()->getByte(PROP_THERMOSTATMODEL) : MODEL_BHT_002_GBLW));
    	if (getThermostatModel() == MODEL_BHT_002_GBLW) {
			if (this->floorSensor->getBoolean()){
				this->actualFloorTemperature = new WTemperatureProperty(PROP_FLOORTEMPERATUR, TITL_FLOORTEMPERATUR);
				this->actualFloorTemperature->setReadOnly(true);
				this->actualFloorTemperature->setVisibility(ALL);
				this->actualFloorTemperature->setMqttSendChangedValues(true);
				this->addProperty(actualFloorTemperature);
			}
    	} else if (getThermostatModel() == MODEL_BAC_002_ALW) {
    		this->systemMode = new WProperty(PROP_SYSTEMMODE, TITL_SYSTEMMODE, STRING);
        	this->systemMode->setAtType(ATTYPE_MODE);
			this->systemMode->addEnumString(SYSTEM_MODE_COOL);
        	this->systemMode->addEnumString(SYSTEM_MODE_HEAT);
        	this->systemMode->addEnumString(SYSTEM_MODE_FAN);
			this->systemMode->setOnChange(std::bind(&WBecaDevice::systemModeToMcu, this, std::placeholders::_1));
			this->systemMode->setMqttSendChangedValues(true);
        	this->addProperty(systemMode);
    		this->fanMode = new WProperty(PROP_FANMODE, TITL_FANMODE, STRING);
        	this->fanMode->setAtType(ATTYPE_FANMODE);
        	this->fanMode->addEnumString(FAN_MODE_NONE);
        	this->fanMode->addEnumString(FAN_MODE_LOW);
        	this->fanMode->addEnumString(FAN_MODE_MEDIUM);
			this->fanMode->addEnumString(FAN_MODE_HIGH);
			this->fanMode->addEnumString(FAN_MODE_AUTO);
			this->fanMode->setOnChange(std::bind(&WBecaDevice::fanModeToMcu, this, std::placeholders::_1));
			this->fanMode->setMqttSendChangedValues(true);
        	this->addProperty(fanMode);
    	}
		network->log()->trace(F("Beca settings model done (%d)"), ESP.getMaxFreeBlockSize());
		/* 
		* New OverAllMode for easier integration
		* https://iot.mozilla.org/schemas/#ThermostatModeProperty
		* https://www.home-assistant.io/integrations/climate.mqtt/
		*/

    	this->mode = new WProperty(PROP_MODE, TITL_MODE, STRING);
		this->mode->setVisibility(ALL);
    	this->mode->setAtType(ATTYPE_MODE); 
    	this->mode->addEnumString(MODE_OFF);
		if (getThermostatModel() == MODEL_BHT_002_GBLW) {
			this->mode->addEnumString(MODE_AUTO);
		}
		this->mode->addEnumString(MODE_HEAT);
		if (getThermostatModel() == MODEL_BAC_002_ALW) {
			this->mode->addEnumString(MODE_COOL);
    		this->mode->addEnumString(MODE_FAN);
		}
    	this->mode->setOnChange(std::bind(&WBecaDevice::modeToMcu, this, std::placeholders::_1));
		this->mode->setOnValueRequest([this](WProperty* p) {updateModeAndAction();});
		this->mode->setMqttSendChangedValues(true);
    	this->addProperty(mode);

		this->preset = new WProperty(PROP_PRESET, TITL_PRESET, STRING);
		this->preset->setVisibility(ALL);
		this->preset->setAtType(ATTYPE_PRESET); 
		this->preset->addEnumString(PRESET_NONE);
		this->preset->addEnumString(PRESET_AWAY);
		if (getThermostatModel() == MODEL_BAC_002_ALW) {
			this->preset->addEnumString(PRESET_SCHEDULER);
		}
		this->preset->setOnChange(std::bind(&WBecaDevice::presetToMcu, this, std::placeholders::_1));
		this->preset->setOnValueRequest([this](WProperty* p) {updatePreset();});
		this->preset->setMqttSendChangedValues(true);
		this->addProperty(preset);

		this->action = new WProperty(PROP_ACTION, TITL_ACTION, STRING);
		this->action->setAtType(ATTYPE_ACTION); 
		this->action->addEnumString(ACTION_OFF);
		this->action->addEnumString(ACTION_HEATING);
		this->action->addEnumString(ACTION_IDLE);
		if (getThermostatModel() == MODEL_BHT_002_GBLW) {
		} else if (getThermostatModel() == MODEL_BAC_002_ALW) {
			this->action->addEnumString(ACTION_COOLING);
			this->action->addEnumString(ACTION_FAN);
		}
		this->action->setMqttSendChangedValues(true);
		this->action->setReadOnly(true);
		this->action->setOnValueRequest([this](WProperty* p) { updateModeAndAction(); });
		this->addProperty(action);


		if (getThermostatModel() == MODEL_BHT_002_GBLW) {
			//disable Cooling Relay if enabled on heating-thermostat
			this->supportingCoolingRelay->setBoolean(false);
		}
		if (isSupportingHeatingRelay()) pinMode(PIN_STATE_HEATING_RELAY, INPUT);
    	else if (isSupportingCoolingRelay()) pinMode(PIN_STATE_COOLING_RELAY, INPUT);
		this->state = nullptr;
		this->state = new WProperty(PROP_STATE, TITL_STATE, STRING);
		this->state->setAtType(ATTYPE_HEATINGCOOLING);
		this->state->setReadOnly(true);
		this->state->addEnumString(STATE_OFF);
		this->state->addEnumString(STATE_HEATING);
		if (getThermostatModel() == MODEL_BAC_002_ALW){
			this->state->addEnumString(STATE_COOLING);
			this->state->addEnumString(STATE_FAN);
		}
		this->state->setString(STATE_OFF);
		this->state->setMqttSendChangedValues(true);
		this->state->setOnValueRequest([this](WProperty* p) {updateModeAndAction();});
		this->addProperty(state);

    	//schedulesDayOffset
    	this->schedulesDayOffset = network->getSettings()->setByte(PROP_SCHEDULESDAYOFFSET,
			(network->getSettingsOld() && network->getSettingsOld()->existsSetting(PROP_SCHEDULESDAYOFFSET) ? network->getSettingsOld()->getByte(PROP_SCHEDULESDAYOFFSET) : 0));


		this->mcuId = new WProperty(PROP_MCUID, nullptr, STRING);
		this->mcuId->setVisibility(ALL);
		this->mcuId->setReadOnly(true);
		this->addProperty(mcuId);

		network->log()->trace(F("Beca settings page schedule (%d)"), ESP.getMaxFreeBlockSize());
		// Pages
		WPage * schedulePage=new WPage(ID_PAGE_SCHEDULE, TITLE_PAGE_SCHEDULE);
		schedulePage->setPrintPage([this,schedulePage](AsyncWebServerRequest* request, AsyncResponseStream* page) {
			this->network->log()->notice(PSTR("Schedules"));
			page->printf_P(HTTP_CONFIG_PAGE_BEGIN, ((String)getId()+"_"+schedulePage->getId()).c_str());
			double prec = getTemperaturePrecision();
			const char* stepAttr = (prec >= 0.75) ? "1" : ((prec < 0.2) ? "0.1" : "0.5");
			int minT = (getThermostatModel() == MODEL_BAC_002_ALW) ? 10 : 5;
			page->print(F("<h2>Schedules</h2><div class='schedules'>"
			              "<div class='sched-tabs'>"
			              "<button type='button' class='sched-tab active' data-day='w'>Workdays (1-5)</button>"
			              "<button type='button' class='sched-tab' data-day='a'>Saturday (6)</button>"
			              "<button type='button' class='sched-tab' data-day='u'>Sunday (7)</button>"
			              "</div><div id='sched-error' class='sched-banner' hidden></div>"));
			for (int d = 0; d < 3; d++) {
				char dc = SCHEDULES_DAYS[d];
				page->printf_P(PSTR("<fieldset class='sched-panel%s' data-day='%c'>"
				                    "<legend>%s</legend>"
				                    "<div class='timeline' data-day='%c'></div>"),
					(d == 0 ? " active" : ""), dc,
					(d == 0 ? "Workdays (Mon-Fri)" : (d == 1 ? "Saturday" : "Sunday")), dc);
				for (int p = 0; p < 6; p++) {
					char pc = SCHEDULES_PERIODS[p];
					char keyH[4];
					char keyT[4];
					snprintf(keyH, 4, "%c%ch", dc, pc);
					snprintf(keyT, 4, "%c%ct", dc, pc);
					page->printf_P(PSTR("<div class=\"schedule-period\" data-day=\"%c\" data-period=\"%c\">"
					                    "<span class=\"period-badge\">P%c</span>"
					                    "<div class=\"period-field\"><label>Time</label>"
					                    "<input type=\"time\" name=\"%c%ch\" value=\"%s\" required></div>"
					                    "<div class=\"period-field\"><label>Temp (&deg;C)</label>"
					                    "<input type=\"number\" step=\"%s\" min=\"%d\" max=\"35\" name=\"%c%ct\" value=\"%s\" required></div>"
					                    "</div>"),
						dc, pc, pc, dc, pc, this->getSchedulesValue(keyH).c_str(),
						stepAttr, minT, dc, pc, this->getSchedulesValue(keyT).c_str());
				}
				page->print(F("</fieldset>"));
			}
			page->print(F("<div class='sched-footer'><div class='action-bar'>"
			              "<button type='button' class='btn btn-sm' data-copy-from='w' data-copy-to='a'>Copy Workdays &rarr; Sat</button>"
			              "<button type='button' class='btn btn-sm' data-copy-from='w' data-copy-to='u'>Copy Workdays &rarr; Sun</button>"
			              "<button type='button' class='btn btn-sm' data-copy-from='a' data-copy-to='u'>Copy Sat &rarr; Sun</button>"
			              "<button type='button' id='sched-undo' class='btn btn-sm'>Undo</button>"
			              "<button type='button' id='sched-discard' class='btn btn-sm'>Discard</button>"
			              "</div></div></div>"));
			page->printf_P(HTTP_CONFIG_SAVE_BUTTON);
			page->printf_P(HTTP_HOME_BUTTON);
			page->print(F("<script defer src='/ui/schedules.js'></script>"));
		});
		schedulePage->setSubmittedPage([this,schedulePage](AsyncWebServerRequest* request, AsyncResponseStream* page) {
			this->network->log()->notice(PSTR("submitted"));
			byte backup[54];
			memcpy(backup, schedules, sizeof(backup));
			int minT = (getThermostatModel() == MODEL_BAC_002_ALW) ? 10 : 5;
			schedulesChanged = false;
			for (char *period=const_cast<char*>(SCHEDULES_PERIODS); *period > 0; period++){
				for (char *day=const_cast<char*>(SCHEDULES_DAYS); *day > 0; day++){
					char keyH[4];
					char keyT[4];
					snprintf(keyH, 4, "%c%ch", *day, *period);
					snprintf(keyT, 4, "%c%ct", *day, *period);
					String valueH = getValueOrEmpty(request, keyH);
					String valueT = getValueOrEmpty(request, keyT);
					processSchedulesKeyValue(keyH, valueH.c_str());
					processSchedulesKeyValue(keyT, valueT.c_str());
				}
			}
			bool valid = true;
			for (int d = 0; d < 3 && valid; d++) {
				int prevMins = -1;
				for (int p = 0; p < 6; p++) {
					int idx = d * 18 + p * 3;
					byte mm = schedules[idx + 0];
					byte hh = schedules[idx + 1];
					double temp = (double)schedules[idx + 2] / getTemperatureFactor();
					int mins = (int)hh * 60 + (int)mm;
					if (hh > 23 || mm > 59 || mins < prevMins || temp < (double)minT || temp > 35.0) {
						valid = false;
						break;
					}
					prevMins = mins;
				}
			}
			if (!valid) {
				memcpy(schedules, backup, sizeof(backup));
				schedulesChanged = false;
				page->print(F("<div class='sched-banner'>Invalid schedules: periods P1-P6 must be valid HH:MM in ascending order within device temperature limits.</div>"
				              "<div class='action-bar'><a class='btn btn-primary' href='/thermostat_schedules'>Back to Schedules</a></div>"));
			} else if (schedulesChanged) {
				this->network->log()->notice(PSTR("Some schedules changed. Write to MCU..."));
				this->schedulesToMcu();
				page->print(F("<div class='hint-box'>Schedules have been saved and sent to MCU.</div>"));
			} else {
				page->print(F("<div class='hint-box'>Nothing has been changed.</div>"));
			}
		});
		this->addPage(schedulePage);
		network->log()->trace(F("Beca settings page schedule done (%d)"), ESP.getMaxFreeBlockSize());

		// Pages reinit		
		WPage * reinitPage=new WPage(ID_PAGE_REINIT, TITLE_PAGE_REINIT);
		reinitPage->setPrintPage([this,reinitPage](AsyncWebServerRequest *request, AsyncResponseStream* page) {
			if (request->hasParam(F("confirm"))) {
				this->network->log()->notice(PSTR("Reinit"));
				page->print(F("<div class='card'><h2>MCU Reinitialized</h2><p>Communication handshake restarted with thermostat MCU.</p></div>"));
				page->print(FPSTR(HTTP_HOME_BUTTON));
				startMcuInitialize();
			} else {
				page->print(F("<div class='card'><h2>Reinitialize Thermostat MCU?</h2>"
				              "<p>This restarts the Tuya serial handshake without erasing saved settings.</p>"
				              "<form method='get' action='/save_thermostat_reinit'><input type='hidden' name='confirm' value='1'>"
				              "<div class='action-bar'><button type='submit' class='btn btn-danger'>Confirm Reinit</button>"
				              "<a class='btn' href='/config'>Cancel</a></div></form></div>"));
			}
		});
		reinitPage->setSubmittedPage([this,reinitPage](AsyncWebServerRequest *request, AsyncResponseStream* page) {
			if (request->hasParam(F("confirm"))) {
				this->network->log()->notice(PSTR("Reinit confirmed"));
				page->print(F("<div class='card'><h2>MCU Reinitialized</h2><p>Communication handshake restarted with thermostat MCU.</p></div>"));
				startMcuInitialize();
			} else {
				page->print(F("<div class='hint-box'>Confirmation required before reinitializing MCU.</div>"));
			}
		});
		this->addPage(reinitPage);
		

		lastHeartBeat = lastNotify = lastScheduleNotify  = lastLongLoop = lastTimeRequested = lastTimeSent = 0;
		timeIsRequested = timeIsRequestedLocaltime = timeIsRequestedSendZeroSecs = false;
		resetAll();
		for (int i = 0; i < STATE_COMPLETE; i++) {
			receivedStates[i] = false;
		}
		this->schedulesDataPoint = 0x00;

		network->log()->trace(F("Beca all done (%d)"), ESP.getMaxFreeBlockSize());
	}

    virtual void printConfigPage(AsyncWebServerRequest *request, AsyncResponseStream* page) {
    	network->log()->notice(PSTR("Beca thermostat config page"));
    	page->printf_P(HTTP_CONFIG_PAGE_BEGIN, getId());

    	//ComboBox with model selection
    	page->printf_P(HTTP_COMBOBOX_BEGIN, F("Thermostat model:"), "tm");
    	page->printf_P(HTTP_COMBOBOX_ITEM, "0", (getThermostatModel() == 0 ? HTTP_SELECTED : ""), F("Floor heating (BHT-002-GxLW)"));
    	page->printf_P(HTTP_COMBOBOX_ITEM, "1", (getThermostatModel() == 1 ? HTTP_SELECTED : ""), F("Heating, Cooling, Ventilation (BAC-002-ALW)"));
    	page->printf_P(HTTP_COMBOBOX_END);

		// Temp precision
		page->printf_P(HTTP_COMBOBOX_BEGIN, F("Temperature Precision (must match your hardware):"), "tp");
		page->printf_P(HTTP_COMBOBOX_ITEM, "05", (getTemperatureFactor() ==  2.0f ? HTTP_SELECTED : ""), F("0.5 (default for most Devices)"));
		page->printf_P(HTTP_COMBOBOX_ITEM, "10", (getTemperatureFactor() ==  1.0f ? HTTP_SELECTED : ""), F("1.0 (untested)"));
		//page->printf_P(HTTP_COMBOBOX_ITEM), "01", (getTemperatureFactor() == 10.0f ? HTTP_SELECTED : "", "0.1");
		page->printf_P(HTTP_COMBOBOX_END);

		//Checkbox with support for relay
		int rsMode=(this->isSupportingHeatingRelay() ? 1 :  (this->isSupportingCoolingRelay() ? 2 : 0));
		page->printf_P(HTTP_COMBOBOX_BEGIN, F("Relay connected to GPIO Inputs:"), "rs");
		page->printf_P(HTTP_COMBOBOX_ITEM, "_", (rsMode == 0 ? HTTP_SELECTED : ""), F("No Hardware Hack"));
		page->printf_P(HTTP_COMBOBOX_ITEM, "h", (rsMode == 1 ? HTTP_SELECTED : ""), F("Heating-Relay at GPIO 5"));
		page->printf_P(HTTP_COMBOBOX_ITEM, "c", (rsMode == 2 ? HTTP_SELECTED : ""), F("Cooling-Relay at GPIO 4"));
		page->printf_P(HTTP_COMBOBOX_END);

		// Calculated Heating 
		page->printf_P(HTTP_TEXT_FIELD_INTEGER, F("Relay State Calculation: Deadzone/Deadband-Temperature (set here the same value as configured at Thermostat-Setup)"), "dz", 1, this->deadzoneTemp->getByte());

		// FloorSensor 
		page->printf_P(HTTP_CHECKBOX_OPTION, F("Floor Sensor enabled"),
		"fs", "fs", (this->floorSensor->getBoolean() ? HTTP_CHECKED : ""), "", F("Enabled"));

		// Switch back from manual temo
		page->printf_P(HTTP_CHECKBOX_OPTION, F("Switch back to Auto mode from manual at next schedule period change"),
		"sb", "sb", (this->switchBackToAuto->getBoolean() ? HTTP_CHECKED : ""), "", F("Enabled"));

		//ComboBox with weekday
    	byte dayOffset = getSchedulesDayOffset();
		page->printf_P(HTTP_COMBOBOX_BEGIN, "Workday schedules:", "ws");
    	page->printf_P(HTTP_COMBOBOX_ITEM, "0", (dayOffset == 0 ? HTTP_SELECTED : ""), F("Workday (1-5): Mon-Fri; Weekend (6 - 7): Sat-Sun"));
    	page->printf_P(HTTP_COMBOBOX_ITEM, "1", (dayOffset == 1 ? HTTP_SELECTED : ""), F("Workday (1-5): Sun-Thu; Weekend (6 - 7): Fri-Sat"));
    	page->printf_P(HTTP_COMBOBOX_ITEM, "2", (dayOffset == 2 ? HTTP_SELECTED : ""), F("Workday (1-5): Sat-Wed; Weekend (6 - 7): Thu-Fri"));
    	page->printf_P(HTTP_COMBOBOX_ITEM, "3", (dayOffset == 3 ? HTTP_SELECTED : ""), F("Workday (1-5): Fri-Tue; Weekend (6 - 7): Wed-Thu"));
    	page->printf_P(HTTP_COMBOBOX_ITEM, "4", (dayOffset == 4 ? HTTP_SELECTED : ""), F("Workday (1-5): Thu-Mon; Weekend (6 - 7): Tue-Wed"));
    	page->printf_P(HTTP_COMBOBOX_ITEM, "5", (dayOffset == 5 ? HTTP_SELECTED : ""), F("Workday (1-5): Wed-Sun; Weekend (6 - 7): Mon-Tue"));
    	page->printf_P(HTTP_COMBOBOX_ITEM, "6", (dayOffset == 6 ? HTTP_SELECTED : ""), F("Workday (1-5): Tue-Sat; Weekend (6 - 7): Sun-Mon"));
    	page->printf_P(HTTP_COMBOBOX_END);

		page->printf_P(GMG_THERM_INFO);
		page->printf_P(HTTP_CONFIG_SAVEANDREBOOT_BUTTON);

		page->printf_P(HTTP_HOME_BUTTON);
		network->log()->notice(PSTR("Beca thermostat config page DONE"));
		return;
    }

    void saveConfigPage(AsyncWebServerRequest *request) {
		// remove old autoconfiguration
		network->sendMqttHassAutodiscover(true);
        network->log()->notice(PSTR("Save Beca config page"));
        this->thermostatModel->setByte(getValueOrEmpty(request, "tm").toInt());
        this->schedulesDayOffset->setByte(getValueOrEmpty(request, "ws").toInt());
		byte bb1 = 0;
		byte bb2 = 0;
		if (getValueOrEmpty(request, "rs") == "h"){
			bb1 |= BECABITS1_RELAY_HEAT;
		} else if (getValueOrEmpty(request, "rs") == "c"){
			bb1 |= BECABITS1_RELAY_COOL;
		} else {
			// default no relaus
		}
		if (getValueOrEmpty(request, "tp") == "10"){
			bb1 |= BECABITS1_TEMP_10;
		} else if (getValueOrEmpty(request, "tp") == "01"){
			bb1 |= BECABITS1_TEMP_01;
		} else {
			// default 0.5
		}
		bb1 |= ((getValueOrEmpty(request, "sb") == HTTP_TRUE) ? 0 : BECABITS1_SWITCHBACKOFF); //logic reversed!
		bb1 |= ((getValueOrEmpty(request, "fs") == HTTP_TRUE) ? BECABITS1_FLOORSENSOR : 0);
		this->becaBits1->setByte(bb1);
		this->becaBits2->setByte(bb2); // meets r2d2

		this->deadzoneTemp->setByte(constrain(getValueOrEmpty(request, "dz").toInt(), 1, 5));
    }

    void loop(unsigned long now) {
    	if (state != nullptr) {
    		bool heating = false;
    		bool cooling = false;
    		if ((isSupportingHeatingRelay()) && (state != nullptr)) {
    			heating = digitalRead(PIN_STATE_HEATING_RELAY);
				this->state->setString(heating ? STATE_HEATING : STATE_OFF);
    		} else if ((isSupportingCoolingRelay()) && (state != nullptr)) {
    			cooling = digitalRead(PIN_STATE_COOLING_RELAY);
				this->state->setString(cooling ? STATE_COOLING : STATE_OFF);
    		}
    	}
    	if ((receiveIndex >= 0) && (now - lastSerialByteMillis > 250)) {
    		resetAll();
    	}
    	while (Serial.available() > 0) {
    		unsigned char inChar = Serial.read();
    		lastSerialByteMillis = now;
    		if (receiveIndex >= (int)sizeof(receivedCommand) - 1) {
    			resetAll();
    		}
    		receiveIndex++;
			//logCommand(((String)"Serial Read "+String(inChar, HEX)).c_str());
    		receivedCommand[receiveIndex] = inChar;
    		processReceiveBuffer(now);
    	}
		// to tasks only every second
		if (now - lastLongLoop >= 1000){
			updateCurrentSchedulePeriod();
			lastLongLoop=now;
		}

    	//Heartbeat
    	//long now = millis();
    	if ((HEARTBEAT_INTERVAL > 0)
    			&& ((lastHeartBeat == 0)
    					|| (now - lastHeartBeat > HEARTBEAT_INTERVAL))) {
    		unsigned char heartBeatCommand[] =
    				{ 0x55, 0xAA, 0x00, 0x00, 0x00, 0x00 };
			network->log()->trace(F("sending heartBeatCommand"));
			network->logHeap(PSTR("HeartBeat"));
    		commandCharsToSerial(6, heartBeatCommand);
    		//commandHexStrToSerial("55 aa 00 00 00 00");
    		lastHeartBeat = now;
    	}
    	if (receivedSchedules() && schedulesPendingMqttNotify && network->isMqttConnected()) {
    		//Notify schedules
    		if ((lastScheduleNotify == 0) || (now - lastScheduleNotify >= MINIMUM_INTERVAL)) {
    			if (sendSchedulesToMqtt()) {
    				schedulesPendingMqttNotify = false;
    				lastScheduleNotify = now;
    			}
    		}
    	}
		if (!isMcuInitialized()){
			mcuInitialize(now);
		}
		
		if (timeIsRequested && isMcuInitialized() &&  wClock->isClockSynced()){
			if (lastTimeSent>0){
				// update time only if seconds == 30
				if (wClock->getSeconds()==30){
					timeIsRequestedSendZeroSecs=false;
					sendActualTimeToBeca(timeIsRequestedLocaltime);
					timeIsRequested=false;
				} else if (timeIsRequestedSendZeroSecs && wClock->getSeconds()%10==0 && now - lastTimeSent > 2000){
					sendActualTimeToBeca(timeIsRequestedLocaltime);
				}
			}  else {
				// send time immediately if it was never set, but do again at next full minute
				timeIsRequestedSendZeroSecs=true;
				sendActualTimeToBeca(timeIsRequestedLocaltime);
			}
		}
    }

    unsigned char* getCommand() {
    	return receivedCommand;
    }

    int getCommandLength() {
    	return commandLength;
    }

    String getCommandAsString(int commandLength, unsigned char * command ) {
    	String result = "";
    	if (commandLength > -1) {
    		for (int i = 0; i <  commandLength; i++) {
    			unsigned char ch = command[i];
    			result = result + (ch < 16 ? "0" : "") + String(ch, HEX);// charToHexStr(ch);
    			if (i + 1 < commandLength) {
    				result = result + " ";
    			}
    		}
    	}
    	return result;
    }

	 String getIncomingCommandAsString() {
    	return getCommandAsString(commandLength + 6, receivedCommand);
    }

    void commandHexStrToSerial(String command) {
    	command.trim();
    	command.replace(" ", "");
    	command.toLowerCase();
    	unsigned int len = command.length();
    	if ((len >= 12) && (len % 2 == 0) && (len <= 256)) {
			unsigned char cmd[128];
			unsigned int byteLen = len / 2;
    		for (unsigned int i = 0; i < byteLen; i++) {
    			int hi = getIndex(command.charAt(i * 2));
    			int lo = getIndex(command.charAt(i * 2 + 1));
    			if ((hi < 0) || (lo < 0)) {
    				network->log()->warning(F("commandHexStrToSerial: invalid hex character"));
    				return;
    			}
    			cmd[i] = static_cast<unsigned char>(hi * 0x10 + lo);
    		}
			commandCharsToSerial(byteLen, cmd);
    	}
    }

    void commandCharsToSerial(unsigned int length, unsigned char* command) {
    	int chkSum = 0;
    	if ((length >= 6) && (command != nullptr)) {
    		for (unsigned int i = 0; i < length; i++) {
    			chkSum += command[i];
    		}
    		Serial.write(command, length);
    		uint8_t chValue = static_cast<uint8_t>(chkSum & 0xFF);
    		Serial.write(chValue);
			network->log()->trace(F("commandCharsToSerial: %s, ChckSum 0x%02hhx" ),
			getCommandAsString(length, command).c_str(), chValue);
    	}
    }

    void queryAllDPs() {
    	//55 AA 00 08 00 00
    	unsigned char queryStateCommand[] = { 0x55, 0xAA, 0x00, 0x08, 0x00, 0x00 };
    	commandCharsToSerial(6, queryStateCommand);
    }

    void cancelConfiguration() {
    	reportNetworkToMcu(mcuNetworkMode::MCU_NETWORKMODE_NOTCONNECTED);
    }
	void reportNetworkToMcu(mcuNetworkMode state) {
		network->logHeap("sending networkMode to MCU");
		network->log()->trace(F("sending networkMode to Mcu: %d"), state);
		unsigned char mcuCommand[] = { 0x55, 0xaa, 0x00, 0x03, 0x00, 0x01,
				static_cast<unsigned char>(state) };
		commandCharsToSerial(7, mcuCommand);
		//  unsigned char configCommand[] = { 0x55, 0xAA, 0x00, 0x03, 0x00,
		//		0x01, 0x00 };
	}

	void sendActualTimeToBecaRequested(bool localtime) {
		timeIsRequested=true;
		timeIsRequestedLocaltime=localtime;
	}

    void sendActualTimeToBeca(bool localtime) {
    	//Command: Set date and time
    	//                       OK YY MM DD HH MM SS Weekday
    	//DEC:                   01 19 02 15 16 04 18 05
    	//HEX: 55 AA 00 1C 00 08 01 13 02 0F 10 04 12 05
    	//DEC:                   01 19 02 20 17 51 44 03
    	//HEX: 55 AA 00 1C 00 08 01 13 02 14 11 33 2C 03
    	unsigned long epochTime = (localtime ? wClock->getEpochTimeLocal() : wClock->getEpochTime());
    	epochTime = epochTime + (getSchedulesDayOffset() * 86400);
    	byte year = wClock->getYear(epochTime) % 100;
    	byte month = wClock->getMonth(epochTime);
    	byte dayOfMonth = wClock->getDay(epochTime);
    	byte hours = wClock->getHours(epochTime) ;
    	byte minutes = wClock->getMinutes(epochTime);
		// Tuya doc says: if localtime is requested: data[6] represents second, from 0 to 15. whaaa? divide by 4?
		// My BAC-002 and BHT-002 have another behaviour:
		// if secs is <30 it gets ceiled to 30
		// everything >59 gets floored to 59
		// so we set the clock after first ntp-sync to 0 seconds (gets rounded to 30), just to have a valid time immediately
		// then we renew seconds=0 every 10 seconds
		// finally we set at second 30 to real seconds (30, not 30/4)
		// and all further timesettings are executed at second 30
		// then we have a swiss clock in each room :)
    	byte secondsDivided = wClock->getSeconds(epochTime) / (localtime ? SECONDS_DIVIDER : 1 );
    	byte dayOfWeek = getDayOfWeek(epochTime);

		if (timeIsRequestedSendZeroSecs) secondsDivided=0;

		network->log()->trace(F("sendActual%sTimeToBeca %d + %d days: %02d.%02d.%02d %02d:%02d:%02d (/%d=%d) (dow: %d)" ),
		(localtime ? "Local" : "GMT"), epochTime, getSchedulesDayOffset(), year, month, dayOfMonth, hours, minutes,
			wClock->getSeconds(epochTime), (localtime ? SECONDS_DIVIDER : 1), secondsDivided, dayOfWeek );
    	unsigned char sendTimeCommand[] = { 0x55, 0xaa, 0x00, static_cast<unsigned char>(localtime ? 0x1c : 0x0c), 0x00, 0x08,
    											0x01, year, month, dayOfMonth,
    											hours, minutes, secondsDivided, dayOfWeek};
    	commandCharsToSerial(14, sendTimeCommand);
		lastTimeSent=millis();
    }

    void bindWebServerCalls(AsyncWebServer* webServer) {
    	String deviceBase("/things/");
    	deviceBase.concat(getId());
    	deviceBase.concat("/");
    	deviceBase.concat(SCHEDULES);
    	webServer->on(deviceBase.c_str(), HTTP_GET, [this](AsyncWebServerRequest *request){
			 sendSchedules(request);
		});
    }

    void handleUnknownMqttCallback(String stat_topic, String partialTopic, String payload, unsigned int length) {
		network->log()->notice(F("handleUnknownMqttCallback %s|%s|%s" ), stat_topic.c_str(), partialTopic.c_str(), payload.c_str());
		// {"log":"handleUnknownMqttCallback home/test/stat/things/thermostat/properties / schedules / "}
    	if (partialTopic.startsWith(SCHEDULES)) {
    		partialTopic = partialTopic.substring(SCHEDULES.length() + 1);
    		if (partialTopic.equals("")) {
				if (length == 0) {
					//Send actual schedules
					network->log()->notice(PSTR("Empty payload for schedules -> send schedules..."));
				} else {
					//Set schedules
					network->log()->notice(PSTR("Payload for schedules -> set and send schedules..."));
					WJsonParser* parser = new WJsonParser();
					schedulesChanged = false;
					parser->parse(payload.c_str(), std::bind(&WBecaDevice::processSchedulesKeyValue, this,
									std::placeholders::_1, std::placeholders::_2));
					delete parser;
					if (schedulesChanged) {
						network->log()->notice(PSTR("Some schedules changed. Write to MCU..."));
						this->schedulesToMcu();
					} else {
						network->log()->notice(PSTR("No schedules changed."));
					}
				}
				sendSchedulesToMqtt();
    		} else {
    			//There are still some more topics after properties
    			network->log()->warning(PSTR("Longer topic for schedules -> not supported yet..."));

    		}
    	} else if (partialTopic.equals(MCUCOMMAND)) {
			//send to MCU
			network->log()->notice(PSTR("Received %s: %s"), MCUCOMMAND.c_str(), payload.c_str());
			commandHexStrToSerial(payload);
		} else if (partialTopic.equals("wifiap")) {
			network->log()->notice(PSTR("setDesiredModeAp"));
			network->setDesiredModeAp();
		} else if (partialTopic.equals("wififallback")) {
			network->log()->notice(PSTR("setDesiredModeFallback"));
			network->setDesiredModeFallback();
		} else if (partialTopic.equals("wifistation") || partialTopic.equals("wfistation")) {
			network->log()->notice(PSTR("setDesiredModeStation"));
			network->setDesiredModeStation();
		} else if (partialTopic.equals("hassdiscovery")) {
			network->log()->notice(PSTR("sendMqttHassAutodiscover"));
			network->sendMqttHassAutodiscover(false);
		}
    }

	bool sendSchedulesToMqtt(){
		if (!network->isMqttConnected()) {
			return false;
		}
		WStringStream* response = network->getMQTTResponseStream();
		if (!response) {
			return false;
		}
		WJson json(response);
		json.beginObject();
		this->toJsonSchedules(&json, 0);// SCHEDULE_WORKDAY);
		this->toJsonSchedules(&json, 1);// SCHEDULE_SATURDAY);
		this->toJsonSchedules(&json, 2);// SCHEDULE_SUNDAY);
		json.endObject();
		String stat_topic = network->getMqttTopic() + (String)"/" + String(MQTT_STAT) + (String)"/things/" + String(getId()) + (String)"/";
		return network->publishMqtt((stat_topic+SCHEDULES).c_str(), response);
	}


	int getSchedulesPeriod(const char* key) {
		if (strlen(key) == 3) {
			for (int i = 0; i < 6; i++) {
				if (SCHEDULES_PERIODS[i] == key[1]) {
					return i;
					break;
				}
			}
		}
		return -1;
	}

	int getSchedulesStartAddress(const char* key, byte period) {
		if (strlen(key) == 3) {
			if (key[0] == SCHEDULES_DAYS[0]) {
				return 0;
			} else if (key[0] == SCHEDULES_DAYS[1]) {
				return 18;
			} else if (key[0] == SCHEDULES_DAYS[2]) {
				return 36;
			}
		}
		return -1;
	}

	String getSchedulesValue(const char* key) {
		char buf[16];
		size_t size = sizeof buf;
		buf[0]=0;
		int period = getSchedulesPeriod(key);
		if (period < 0) return String(buf);
		int startAddr = getSchedulesStartAddress(key, period);
		if (startAddr < 0) return String(buf);
		if (key[2] == 'h') {
			snprintf(buf, size, "%02d:%02d", (int)schedules[startAddr + period * 3 + 1], (int)schedules[startAddr + period * 3 + 0] );
		} else if (key[2] == 't') {
			//temperature
			char str_temp[12];
			double val = (double)(schedules[startAddr + period * 3 + 2]) / getTemperatureFactor();
			dtostrf(val, 4, 1, str_temp);
			snprintf(buf, size, "%s", str_temp );
		}
		//network->log()->verbose(PSTR("getSch %s->%s"), key, buf);
		return String(buf);
	}
    void processSchedulesKeyValue(const char* key, const char* value) {
		//network->log()->verbose(PSTR("Process key '%s', value '%s'"), key, value);
		int period = getSchedulesPeriod(key);
		if (period < 0) return;
		int startAddr = getSchedulesStartAddress(key, period);
		if (startAddr < 0) return;
		//network->log()->verbose(PSTR("Process period: %d, startAddr: %d"), period, startAddr);
		if (key[2] == 'h') {
			//hour
			String timeStr = String(value);
			timeStr = (timeStr.length() == 4 ? "0" + timeStr : timeStr);
			byte hh = timeStr.substring(0, 2).toInt();
			byte mm = timeStr.substring(3, 5).toInt();
			schedulesChanged = schedulesChanged || (schedules[startAddr + period * 3 + 1] != hh);
			schedules[startAddr + period * 3 + 1] = hh;
			schedulesChanged = schedulesChanged || (schedules[startAddr + period * 3 + 0] != mm);
			schedules[startAddr + period * 3 + 0] = mm;
		} else if (key[2] == 't') {
			//temperature
			byte tt = static_cast<byte>(lround(atof(value) * getTemperatureFactor()));
			schedulesChanged = schedulesChanged || (schedules[startAddr + period * 3 + 2] != tt);
			schedules[startAddr + period * 3 + 2] = tt;
		}
    }

    void sendSchedules(AsyncWebServerRequest* request) {
    	WStringStream* response = network->getMQTTResponseStream();
    	WJson json(response);
    	json.beginObject();
    	this->toJsonSchedules(&json, 0);// SCHEDULE_WORKDAY);
    	this->toJsonSchedules(&json, 1);// SCHEDULE_SATURDAY);
    	this->toJsonSchedules(&json, 2);// SCHEDULE_SUNDAY);
    	json.endObject();
		request->send(200, APPLICATION_JSON, response->c_str());
    }

    virtual void toJsonSchedules(WJson* json, byte schedulesDay) {
    	byte startAddr = 0;
		char dayChar = SCHEDULES_DAYS[0];
		switch (schedulesDay) {
		case 1 :
			startAddr = 18;
			dayChar = SCHEDULES_DAYS[1];
			break;
		case 2 :
			startAddr = 36;
			dayChar = SCHEDULES_DAYS[2];
			break;
		}
    	char timeStr[16];
    	char buffer[4];
    	buffer[0] = dayChar;
    	buffer[3] = '\0';
    	for (int i = 0; i < 6; i++) {
    		buffer[1] = SCHEDULES_PERIODS[i];
    		snprintf(timeStr, sizeof(timeStr), "%02d:%02d", schedules[startAddr + i * 3 + 1], schedules[startAddr + i * 3 + 0]);
    		buffer[2] = 'h';
    		json->propertyString(buffer, timeStr);
    		buffer[2] = 't';
    		json->propertyDouble(buffer, (double) schedules[startAddr + i * 3 + 2]	/ getTemperatureFactor());
    	}
    }

	void setOnConfigurationRequest(THandlerFunction onConfigurationRequest) {
		this->onConfigurationRequest = onConfigurationRequest;
	}
	
	void setOnPowerButtonOn(THandlerFunction onPowerButtonOn) {
		this->onPowerButtonOn = onPowerButtonOn;
	}

    void schedulesToMcu() {
    	if (receivedSchedules()) {
    		//Changed schedules from MQTT server, send to mcu
    		//send the changed array to MCU
    		//per unit |MM HH TT|
    		//55 AA 00 06 00 3A 65 00 00 36|
    		//00 06 28|00 08 1E|1E 0B 1E|1E 0D 1E|00 11 2C|00 16 1E|
    		//00 06 28|00 08 28|1E 0B 28|1E 0D 28|00 11 28|00 16 1E|
    		//00 06 28|00 08 28|1E 0B 28|1E 0D 28|00 11 28|00 16 1E|
    		unsigned char scheduleCommand[64];
    		scheduleCommand[0] = 0x55;
    		scheduleCommand[1] = 0xaa;
    		scheduleCommand[2] = 0x00;
    		scheduleCommand[3] = 0x06;
    		scheduleCommand[4] = 0x00;
    		scheduleCommand[5] = 0x3a;
    		scheduleCommand[6] = schedulesDataPoint;
    		scheduleCommand[7] = 0x00;
    		scheduleCommand[8] = 0x00;
    		scheduleCommand[9] = 0x36;
    		for (int i = 0; i < 54; i++) {
    			scheduleCommand[i + 10] = schedules[i];
    		}
    		commandCharsToSerial(64, scheduleCommand);
    		//notify change
    		this->notifySchedules();
			updateCurrentSchedulePeriod();
			updateTargetTemperature();
			updateModeAndAction();
    	}
    }

    String getFanMode() {
        return (fanMode != nullptr ? fanMode->c_str() : FAN_MODE_NONE);
    }

    byte getFanModeAsByte() {
    	if (fanMode != nullptr) {
    	   	if (fanMode->equalsString(FAN_MODE_AUTO)) {
    	   		return 0x00;
    	   	} else if (fanMode->equalsString(FAN_MODE_HIGH)) {
    	   		return 0x01;
    	   	} else if (fanMode->equalsString(FAN_MODE_MEDIUM)) {
    	   		return 0x02;
    	   	} else if (fanMode->equalsString(FAN_MODE_LOW)) {
    	   		return 0x03;
    	   	} else {
    	   		return 0xFF;
    	   	}
    	} else {
    		return 0xFF;
    	}
    }

    void fanModeToMcu(WProperty* property) {
    	if ((fanMode != nullptr) && (!isSuppressingMcuTx())) {
			network->log()->notice(F("fanModeToMcu"));
    		byte dt = this->getFanModeAsByte();
    		if (dt != 0xFF) {
    			//send to device
    		    //auto:   55 aa 00 06 00 05 67 04 00 01 00
    			//low:    55 aa 00 06 00 05 67 04 00 01 03
    			//medium: 55 aa 00 06 00 05 67 04 00 01 02
    			//high:   55 aa 00 06 00 05 67 04 00 01 01
    			unsigned char deviceOnCommand[] = { 0x55, 0xAA, 0x00, 0x06, 0x00, 0x05,
    			                                    0x67, 0x04, 0x00, 0x01, dt};
    			commandCharsToSerial(11, deviceOnCommand);
    		}
    	}
    }

    String getSystemMode() {
    	return (systemMode != nullptr ? systemMode->c_str() : SYSTEM_MODE_NONE);
    }

    byte getSystemModeAsByte() {
    	if (systemMode != nullptr) {
    		if (systemMode->equalsString(SYSTEM_MODE_COOL)) {
    			return 0x00;
    		} else if (systemMode->equalsString(SYSTEM_MODE_HEAT)) {
    			return 0x01;
    		} else if (systemMode->equalsString(SYSTEM_MODE_FAN)) {
    			return 0x02;
    		} else {
    			return 0xFF;
    		}
    	} else {
    		return 0xFF;
    	}
    }

    void systemModeToMcu(WProperty* property) {
    	if ((systemMode != nullptr) && (!isSuppressingMcuTx())) {
			network->log()->notice(F("systemModeToMcu"));
    		byte dt = this->getSystemModeAsByte();
    		if (dt != 0xFF) {
    			//send to device
    			//cooling:     55 AA 00 06 00 05 66 04 00 01 00
    			//heating:     55 AA 00 06 00 05 66 04 00 01 01
    			//ventilation: 55 AA 00 06 00 05 66 04 00 01 02
    			unsigned char deviceOnCommand[] = { 0x55, 0xAA, 0x00, 0x06, 0x00, 0x05,
    												0x66, 0x04, 0x00, 0x01, dt};
    			commandCharsToSerial(11, deviceOnCommand);
				updateCurrentSchedulePeriod();
				updateTargetTemperature();
				updateRelaySimulation();
				updateModeAndAction();
    		}
    	}
    }

	bool isMcuInitialized(){
		return this->mcuInitialized;
	}


	void startMcuInitialize(){
		network->log()->warning(F("startMcuInitialize"));
		this->mcuInitialized=false;
		this->mcuInitializeState=1;
		this->lastMcuInitStepMillis=millis();
		this->mcuInitSawDpInState6=false;
		for (int i = 0; i < STATE_COMPLETE; i++) {
			receivedStates[i] = false;
		}
	}

	void mcuInitialize(unsigned long now = millis()){
		if (!this->receivingDataFromMcu) {
			switch (mcuInitializeState){
			case 1:
				network->log()->notice(F("Query Product Information"));
				//send to device 
				//Query Product Information:   55 aa 00 01 00 00
				{
					unsigned char mcuCommand[] = { 0x55, 0xAA, 0x00, 0x01, 0x00, 0x00 };
					commandCharsToSerial(6, mcuCommand);
				}
				mcuInitializeState++;
				lastMcuInitStepMillis = now;
				break;
			case 2:
				/* wait for answer of 1 */
				if (now - lastMcuInitStepMillis > 3000) {
					network->log()->warning(F("MCU Product Info timeout -> retrying"));
					mcuInitializeState = 1;
				}
				break;
			case 3:
				network->log()->notice(F("Query the MCU working mode."));
				//send to device 
				//Query Product Information:   55 aa 00 02 00 00
				{
					unsigned char mcuCommand[] = { 0x55, 0xAA, 0x00, 0x02, 0x00, 0x00 };
					commandCharsToSerial(6, mcuCommand);
				}
				mcuInitializeState=5; // FIXME HY08WE: no answer from MCU on Working Mode Query 
				lastMcuInitStepMillis = now;
				break;
			case 4:
				/* wait for answer of 3 */
				break;
			case 5:
				network->log()->notice(F("Query all DPs."));
				//send to device 
				//Query Product Information:   55 aa 00 08 00 00
				queryAllDPs();
				mcuInitializeState++;
				lastMcuInitStepMillis = now;
				mcuInitSawDpInState6 = false;
				break;
			case 6:
				/* wait for answer of 5 */
				if (isDeviceStateComplete() || (mcuInitSawDpInState6 && (now - lastMcuInitStepMillis > 1500))) {
					mcuInitializeState = 7;
				} else if (now - lastMcuInitStepMillis > 3000) {
					network->log()->warning(F("MCU queryAllDPs timeout -> retrying"));
					mcuInitializeState = 5;
				}
				break;

			case 7:
				/* all done */
				mcuInitialized=true;
				this->mcuInitializeState=0;
				network->log()->notice(F("mcuInitialized"));
				this->internalStateUpdate = true;
				updateCurrentSchedulePeriod();
				updateTargetTemperature();
				updateRelaySimulation();
				updateModeAndAction();
				updatePreset();
				this->internalStateUpdate = false;
				break;

			}
		}

	}

    bool isDeviceStateComplete() {
    	if (network->isDebug()) {
    		return true;
    	}
    	for (int i = 0; i < STATE_COMPLETE; i++) {
    		if (receivedStates[i] == false) {
    			return false;
    		}
    	}
    	if (getThermostatModel() == MODEL_BAC_002_ALW) {
    		if ((systemMode == nullptr) || systemMode->isNull() || (fanMode == nullptr) || fanMode->isNull()) {
    			return false;
    		}
    	}
    	return true;
    }

    byte getSchedulesDayOffset() {
    	return schedulesDayOffset->getByte();
    }

	static String sanitizeEntityId(const char* input) {
		if (input == nullptr) {
			return String(F("thermostat"));
		}
		String slug;
		bool prevUnderscore = true;
		for (const char* p = input; *p != '\0'; ++p) {
			unsigned char c = static_cast<unsigned char>(*p);
			if ((c >= 'A') && (c <= 'Z')) {
				c = static_cast<unsigned char>(c - 'A' + 'a');
			}
			if (((c >= 'a') && (c <= 'z')) || ((c >= '0') && (c <= '9'))) {
				slug += static_cast<char>(c);
				prevUnderscore = false;
			} else if (!prevUnderscore) {
				slug += '_';
				prevUnderscore = true;
			}
		}
		if ((slug.length() > 0) && (slug.charAt(slug.length() - 1) == '_')) {
			slug = slug.substring(0, slug.length() - 1);
		}
		if (slug.length() == 0) {
			return String(F("thermostat"));
		}
		return slug;
	}

	bool sendMqttHassAutodiscover(bool removeDiscovery){
		if (!hasDevicesWithHassAutodiscoverSupport()) return true;
		network->log()->notice(F("sendMqttHassAutodiscover-%s"), (removeDiscovery ? "remove" : "add"));
		// https://www.home-assistant.io/docs/mqtt/discovery/
		WStringStream* response = network->getMQTTResponseStream();
		if (!response) return false;
		bool ok = true;
		const char* idx = network->getIdx();
		String entity_slug = sanitizeEntityId(idx);
		String mac = network->getMacAddress();
		const char* mqttTopic = network->getMqttTopic();

		String unique_id = (String)idx;
		unique_id.concat(F("_climate"));
		String topic = F("homeassistant/climate/");
		topic.concat(unique_id);
		topic.concat(F("/config"));
		response->flush();
		if (!removeDiscovery){
			double prec = this->temperaturePrecision->getDouble();
			const char* str_temp = (prec >= 0.75) ? "1.0" : "0.5";
			const char* modelName = (getThermostatModel() == MODEL_BAC_002_ALW) ? "BAC-002-ALW" : "BHT-002-GxLW";
			if (getThermostatModel() == MODEL_BHT_002_GBLW ){
				response->printf_P(MQTT_HASS_AUTODISCOVERY_CLIMATE,
					entity_slug.c_str(),
					unique_id.c_str(),
					mac.c_str(),
					idx,
					modelName,
					network->getFirmwareVersion().c_str(),
					network->getDeviceIp().toString().c_str(),
					mqttTopic,
					str_temp
				);
			} else if (getThermostatModel() == MODEL_BAC_002_ALW ){
				response->printf_P(MQTT_HASS_AUTODISCOVERY_AIRCO,
					entity_slug.c_str(),
					unique_id.c_str(),
					mac.c_str(),
					idx,
					modelName,
					network->getFirmwareVersion().c_str(),
					network->getDeviceIp().toString().c_str(),
					mqttTopic,
					str_temp
				);
			}
		}
		if (!network->publishMqtt(topic.c_str(), response, true)) ok = false;
		response->flush();

		if (!publishHassSensor(response, MQTT_HASS_AUTODISCOVERY_SENSOR, "_sensor", entity_slug, mac, mqttTopic, !removeDiscovery)) ok = false;
		if (!publishHassSensor(response, MQTT_HASS_AUTODISCOVERY_SENSORFLOOR, "_floorsensor", entity_slug, mac, mqttTopic,
				!removeDiscovery && (getThermostatModel() == MODEL_BHT_002_GBLW) && this->floorSensor->getBoolean())) ok = false;
		if (!publishHassSensor(response, MQTT_HASS_AUTODISCOVERY_SENSORRSSI, "_rssi", entity_slug, mac, mqttTopic, !removeDiscovery)) ok = false;
		if (!publishHassSensor(response, MQTT_HASS_AUTODISCOVERY_SENSORIP, "_ip", entity_slug, mac, mqttTopic, !removeDiscovery)) ok = false;

		if (!publishHassSwitch(response, "Child Lock", "locked", "_locked", "mdi:lock", "locked", entity_slug, mac, mqttTopic, !removeDiscovery)) ok = false;
		if (!publishHassSwitch(response, "Switch Back to Auto", "switch_back_to_auto", "_switchbacktoauto", "mdi:calendar-sync", "switchBackToAuto", entity_slug, mac, mqttTopic, !removeDiscovery)) ok = false;
		return ok;
	}

	static String jsonEscape(const char* s) {
		String out = "\"";
		if (s) {
			for (const char* p = s; *p != '\0'; ++p) {
				unsigned char c = static_cast<unsigned char>(*p);
				if (c == '"' || c == '\\') {
					out += '\\';
					out += static_cast<char>(c);
				} else if (c >= 0x20) {
					out += static_cast<char>(c);
				}
			}
		}
		out += '"';
		return out;
	}

	static String htmlEscapeAttr(const String& s) {
		String out;
		for (unsigned int i = 0; i < s.length(); i++) {
			char c = s.charAt(i);
			if (c == '&') out += F("&amp;");
			else if (c == '"') out += F("&quot;");
			else if (c == '\'') out += F("&#39;");
			else if (c == '<') out += F("&lt;");
			else if (c == '>') out += F("&gt;");
			else out += c;
		}
		return out;
	}

	static bool parseBoolParam(const String& v) {
		return v == F("1") || v == F("true") || v == F("on");
	}

	static bool getParamVal(AsyncWebServerRequest* request, const char* name, String& out) {
		if (request->hasParam(name, true)) {
			out = request->getParam(name, true)->value();
			return true;
		}
		if (request->hasParam(name, false)) {
			out = request->getParam(name, false)->value();
			return true;
		}
		return false;
	}

	String nextResumePeriod() {
		if (!receivedSchedules()) return F("Waiting for MCU schedules");
		if (!wClock || !wClock->isValidTime()) return F("Waiting for NTP time sync");
		byte weekDay = (wClock->getWeekDay() + getSchedulesDayOffset()) % 7;
		int nowMins = static_cast<int>(wClock->getHours()) * 60 + static_cast<int>(wClock->getMinutes());
		int startAddr = (weekDay == 0 ? 36 : (weekDay == 6 ? 18 : 0));
		int nextP = -1;
		int nextAddr = startAddr;
		for (int i = 0; i < 6; i++) {
			int pMins = static_cast<int>(schedules[startAddr + i * 3 + 1]) * 60 +
			            static_cast<int>(schedules[startAddr + i * 3 + 0]);
			if (pMins > nowMins) {
				nextP = i;
				break;
			}
		}
		if (nextP == -1) {
			byte nextWd = (weekDay + 1) % 7;
			nextAddr = (nextWd == 0 ? 36 : (nextWd == 6 ? 18 : 0));
			nextP = 0;
		}
		int idx = nextAddr + nextP * 3;
		if (idx < 0 || idx + 2 >= 54) return F("Schedule unavailable");
		byte mm = schedules[idx + 0];
		byte hh = schedules[idx + 1];
		double temp = static_cast<double>(schedules[idx + 2]) / getTemperatureFactor();
		char tBuf[12];
		dtostrf(temp, 1, 1, tBuf);
		char dayChar = (nextAddr >= 36 ? SCHEDULES_DAYS[2] : (nextAddr >= 18 ? SCHEDULES_DAYS[1] : SCHEDULES_DAYS[0]));
		char pChar = SCHEDULES_PERIODS[nextP];
		const char* prefix = ecoMode->getBoolean() ? "Eco · Next"
			: (schedulesMode->equalsString(SCHEDULES_MODE_AUTO) ? "Auto · Next" : "Manual · Next");
		char buf[64];
		snprintf(buf, sizeof(buf), "%s %02u:%02u -> %s°C (%c%c)", prefix, hh % 24, mm % 60, tBuf, dayChar, pChar);
		return String(buf);
	}

	String buildStateJson() {
		updateModeAndAction();
		updatePreset();
		double prec = getTemperaturePrecision();
		const char* stepStr = (prec >= 0.75) ? "1.0" : ((prec < 0.2) ? "0.1" : "0.5");
		const char* modelName = (getThermostatModel() == MODEL_BAC_002_ALW) ? "BAC-002-ALW" : "BHT-002-GxLW";
		int minTemp = (getThermostatModel() == MODEL_BAC_002_ALW) ? 10 : 5;
		bool hasFloor = (actualFloorTemperature != nullptr) &&
		                (getThermostatModel() == MODEL_BHT_002_GBLW) &&
		                this->floorSensor->getBoolean();

		char tBuf[16];
		String j = F("{");
		j += F("\"idx\":"); j += jsonEscape(network->getIdx());
		j += F(",\"version\":"); j += jsonEscape(network->getFirmwareVersion().c_str());
		j += F(",\"modelId\":"); j += String(getThermostatModel());
		j += F(",\"model\":"); j += jsonEscape(modelName);
		j += F(",\"mcuId\":"); j += jsonEscape(mcuId->isNull() ? "" : mcuId->c_str());
		j += F(",\"power\":"); j += (deviceOn->getBoolean() ? F("true") : F("false"));
		j += F(",\"mode\":"); j += jsonEscape(mode->isNull() ? "off" : mode->c_str());
		j += F(",\"preset\":"); j += jsonEscape(preset->isNull() ? "none" : preset->c_str());
		j += F(",\"action\":"); j += jsonEscape(action->isNull() ? "off" : action->c_str());
		j += F(",\"state\":"); j += jsonEscape(state->isNull() ? "off" : state->c_str());
		j += F(",\"temperature\":");
		if (actualTemperature->isNull()) j += F("null");
		else { dtostrf(actualTemperature->getDouble(), 1, 1, tBuf); j += tBuf; }
		j += F(",\"targetTemperature\":");
		if (targetTemperature->isNull()) j += F("null");
		else { dtostrf(targetTemperature->getDouble(), 1, 1, tBuf); j += tBuf; }
		j += F(",\"hasFloor\":"); j += (hasFloor ? F("true") : F("false"));
		j += F(",\"floorTemperature\":");
		if (!hasFloor || actualFloorTemperature->isNull()) j += F("null");
		else { dtostrf(actualFloorTemperature->getDouble(), 1, 1, tBuf); j += tBuf; }
		j += F(",\"step\":"); j += stepStr;
		j += F(",\"minTemp\":"); j += String(minTemp);
		j += F(",\"maxTemp\":35");
		j += F(",\"fanMode\":"); j += jsonEscape((fanMode != nullptr && !fanMode->isNull()) ? fanMode->c_str() : "none");
		j += F(",\"schedulesMode\":"); j += jsonEscape(schedulesMode->isNull() ? "off" : schedulesMode->c_str());
		j += F(",\"ecoMode\":"); j += (ecoMode->getBoolean() ? F("true") : F("false"));
		j += F(",\"locked\":"); j += (locked->getBoolean() ? F("true") : F("false"));
		j += F(",\"switchBackToAuto\":"); j += (switchBackToAuto->getBoolean() ? F("true") : F("false"));
		j += F(",\"mcuInit\":"); j += (isMcuInitialized() ? F("true") : F("false"));
		j += F(",\"ip\":"); j += jsonEscape(network->getDeviceIp().toString().c_str());
		j += F(",\"softAp\":"); j += (network->isSoftAP() ? F("true") : F("false"));
		j += F(",\"mqttSupported\":"); j += (network->isSupportingMqtt() ? F("true") : F("false"));
		j += F(",\"mqttConnected\":"); j += (network->isMqttConnected() ? F("true") : F("false"));
		j += F(",\"hassSupported\":"); j += (network->isSupportingMqttHASS() ? F("true") : F("false"));
		j += F(",\"timeSynced\":"); j += ((wClock && wClock->isClockSynced()) ? F("true") : F("false"));
		j += F(",\"nextSchedule\":"); j += jsonEscape(nextResumePeriod().c_str());
		j += F("}");
		return j;
	}

	void sendStateJson(AsyncWebServerRequest* request) {
		request->send(200, "application/json", buildStateJson());
	}

	void handleHttpHomeDashboard(AsyncWebServerRequest* request) {
		if (request->hasHeader("Accept") && request->header("Accept").indexOf("application/json") != -1) {
			sendStateJson(request);
			return;
		}
		AsyncResponseStream* page = request->beginResponseStream("text/html", 4096U);
		String initEsc = htmlEscapeAttr(buildStateJson());
		String idxEsc = htmlEscapeAttr(String(network->getIdx()));
		String verEsc = htmlEscapeAttr(network->getFirmwareVersion());
		page->printf_P(PSTR("<!DOCTYPE html><html lang=\"en\"><head><meta charset=\"utf-8\">"
		                    "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
		                    "<title>%s</title>"
		                    "<link rel=\"stylesheet\" href=\"/css?%s\">"
		                    "<script defer src=\"/js?%s\"></script>"
		                    "</head><body><div id=\"bodyDiv\">"),
			idxEsc.c_str(), verEsc.c_str(), verEsc.c_str());
		page->printf_P(HTTP_HOME_DASHBOARD_TMPL, initEsc.c_str(), idxEsc.c_str());
		page->print(F("</div></body></html>"));
		request->send(page);
	}

	void handleHttpApiControl(AsyncWebServerRequest* request) {
		String v;
		if (getParamVal(request, "power", v)) {
			deviceOn->setBoolean(parseBoolParam(v));
			updateRelaySimulation();
			updateModeAndAction();
			updatePreset();
		}
		if (getParamVal(request, "mode", v)) {
			mode->setString(v.c_str());
			updatePreset();
		}
		if (getParamVal(request, "preset", v)) {
			preset->setString(v.c_str());
		}
		if (getParamVal(request, "fanMode", v) && (fanMode != nullptr)) {
			fanMode->setString(v.c_str());
		}
		if (getParamVal(request, "ecoMode", v)) {
			ecoMode->setBoolean(parseBoolParam(v));
			updateTargetTemperature();
			updateRelaySimulation();
			updateModeAndAction();
			updatePreset();
		}
		if (getParamVal(request, "targetTemperature", v)) {
			double minT = (getThermostatModel() == MODEL_BAC_002_ALW) ? 10.0 : 5.0;
			double prec = getTemperaturePrecision();
			double t = v.toFloat();
			if (t < minT) t = minT;
			if (t > 35.0) t = 35.0;
			if (prec > 0.0) t = round(t / prec) * prec;
			targetTemperature->setDouble(t);
		}
		if (getParamVal(request, "locked", v)) {
			locked->setBoolean(parseBoolParam(v));
		}
		if (getParamVal(request, "switchBackToAuto", v)) {
			switchBackToAuto->setBoolean(parseBoolParam(v));
		}
		notifyState();
		sendStateJson(request);
	}

	void handleHttpApiHassDiscovery(AsyncWebServerRequest* request) {
		if (!network->isSupportingMqtt() || !network->isSupportingMqttHASS()) {
			request->send(400, String(F("application/json")), String(F("{\"ok\":false,\"error\":\"MQTT or HASS autodiscovery is disabled\"}")));
			return;
		}
		String remVal;
		bool remove = getParamVal(request, "remove", remVal) && parseBoolParam(remVal);
		bool ok = sendMqttHassAutodiscover(remove);
		String body = F("{\"ok\":");
		body += (ok ? F("true") : F("false"));
		body += F(",\"removed\":");
		body += (remove ? F("true") : F("false"));
		if (!ok) body += F(",\"error\":\"MQTT publish failed\"");
		body += F("}");
		request->send(ok ? 200 : 502, String(F("application/json")), body);
	}

	void webserverInitHook(AsyncWebServer* webServer) {
#ifndef MINIMAL
		webServer->on("/css", HTTP_GET, [this](AsyncWebServerRequest* request) {
			network->replyStatic(request, String(F("text/css")), GMG_STYLE_CSS_GZ, GMG_STYLE_CSS_GZ_LEN, true);
		});
		webServer->on("/js", HTTP_GET, [this](AsyncWebServerRequest* request) {
			network->replyStatic(request, String(F("application/javascript")), GMG_COMMON_JS_GZ, GMG_COMMON_JS_GZ_LEN, true);
		});
		webServer->on("/ui/home.js", HTTP_GET, [this](AsyncWebServerRequest* request) {
			network->replyStatic(request, String(F("application/javascript")), GMG_HOME_JS_GZ, GMG_HOME_JS_GZ_LEN, true);
		});
		webServer->on("/ui/schedules.js", HTTP_GET, [this](AsyncWebServerRequest* request) {
			network->replyStatic(request, String(F("application/javascript")), GMG_SCHEDULES_JS_GZ, GMG_SCHEDULES_JS_GZ_LEN, true);
		});
		webServer->on("/ui/weblog.js", HTTP_GET, [this](AsyncWebServerRequest* request) {
			network->replyStatic(request, String(F("application/javascript")), GMG_WEBLOG_JS_GZ, GMG_WEBLOG_JS_GZ_LEN, true);
		});
		webServer->on("/config", HTTP_GET, [this](AsyncWebServerRequest* request) {
			handleHttpHomeDashboard(request);
		});
		webServer->on("/api/state", HTTP_GET, [this](AsyncWebServerRequest* request) {
			sendStateJson(request);
		});
		webServer->on("/api/control", HTTP_POST, [this](AsyncWebServerRequest* request) {
			handleHttpApiControl(request);
		});
		webServer->on("/api/hassdiscovery", HTTP_POST, [this](AsyncWebServerRequest* request) {
			handleHttpApiHassDiscovery(request);
		});
#endif
		this->bindWebServerCalls(webServer);
	}

protected:

    byte getThermostatModel() {
    	return this->thermostatModel->getByte();
    }

    bool isSupportingHeatingRelay() {
        return this->supportingHeatingRelay->getBoolean();
    }

    bool isSupportingCoolingRelay() {
        return this->supportingCoolingRelay->getBoolean();
    }

	float getTemperaturePrecision() {
		return this->temperaturePrecision->getDouble();
	}
	float getTemperatureFactor() {
		return static_cast<float>(1 / this->temperaturePrecision->getDouble());
	}

private:
    WClock *wClock;
    int receiveIndex;
    int commandLength;
	unsigned long lastHeartBeat;
	unsigned long lastTimeRequested;
	unsigned long lastTimeSent;
    unsigned char receivedCommand[1024];
    boolean receivingDataFromMcu;
    bool internalStateUpdate;
    double targetTemperatureManualMode;
    WProperty* deviceOn;
    WProperty* state;
    WProperty* targetTemperature;
    WProperty* actualTemperature;
    WProperty* actualFloorTemperature;
	WProperty* mode;
	WProperty* preset;
	WProperty* action;
	WProperty* schedulesMode;
	WProperty* holdState;
    WProperty* systemMode;
    WProperty* fanMode;
    WProperty* ecoMode;
    WProperty* locked;
	WProperty *becaBits1;
	WProperty *becaBits2;
    byte schedules[54];
    boolean receivedStates[STATE_COMPLETE];
    byte schedulesDataPoint;
    WProperty* thermostatModel;
    WProperty *supportingHeatingRelay;
	WProperty *supportingCoolingRelay;
	WProperty *deadzoneTemp;
	WProperty *temperaturePrecision;
	WProperty *switchBackToAuto;
	WProperty *floorSensor;
    WProperty* ntpServer;
    WProperty* schedulesDayOffset;
	WProperty *mcuId;
    THandlerFunction onConfigurationRequest;
	THandlerFunction onPowerButtonOn;
    unsigned long lastNotify, lastScheduleNotify, lastLongLoop, lastSerialByteMillis, lastMcuInitStepMillis;
    bool schedulesChanged;
    bool schedulesPendingMqttNotify;
	int currentSchedulePeriod;
	bool timeIsRequested, timeIsRequestedLocaltime, timeIsRequestedSendZeroSecs;

	bool mcuInitialized;
	bool mcuInitSawDpInState6;
	int mcuInitializeState;

    bool isSuppressingMcuTx() const {
    	return this->receivingDataFromMcu || this->internalStateUpdate;
    }

	bool publishHassSensor(WStringStream* response, PGM_P tmpl, const char* suffix,
			const String& entitySlug, const String& mac, const char* mqttTopic, bool publishPayload) {
		String unique_id = (String)network->getIdx() + suffix;
		String topic = F("homeassistant/sensor/");
		topic.concat(unique_id);
		topic.concat(F("/config"));
		response->flush();
		if (publishPayload) {
			response->printf_P(tmpl,
				entitySlug.c_str(),
				unique_id.c_str(),
				mac.c_str(),
				mqttTopic
			);
		}
		bool sent = network->publishMqtt(topic.c_str(), response, true);
		response->flush();
		return sent;
	}

	bool publishHassSwitch(WStringStream* response, const char* name, const char* slugSuffix, const char* uidSuffix,
			const char* icon, const char* propId, const String& entitySlug, const String& mac, const char* mqttTopic, bool publishPayload) {
		String unique_id = (String)network->getIdx() + uidSuffix;
		String topic = F("homeassistant/switch/");
		topic.concat(unique_id);
		topic.concat(F("/config"));
		response->flush();
		if (publishPayload) {
			response->printf_P(MQTT_HASS_AUTODISCOVERY_SWITCH,
				name,
				entitySlug.c_str(),
				slugSuffix,
				unique_id.c_str(),
				icon,
				mac.c_str(),
				mqttTopic,
				propId,
				propId
			);
		}
		bool sent = network->publishMqtt(topic.c_str(), response, true);
		response->flush();
		return sent;
	}

    void resyncReceiveBuffer() {
    	for (int i = 1; i <= receiveIndex; i++) {
    		if ((i + 1 <= receiveIndex) && (receivedCommand[i] == COMMAND_START[0]) && (receivedCommand[i + 1] == COMMAND_START[1])) {
    			int remaining = receiveIndex - i + 1;
    			memmove(receivedCommand, &receivedCommand[i], remaining);
    			receiveIndex = remaining - 1;
    			commandLength = -1;
    			return;
    		}
    	}
    	if ((receiveIndex >= 1) && (receivedCommand[receiveIndex] == COMMAND_START[0])) {
    		receivedCommand[0] = COMMAND_START[0];
    		receiveIndex = 0;
    		commandLength = -1;
    		return;
    	}
    	resetAll();
    }

    void processReceiveBuffer(unsigned long now) {
    	while (receiveIndex >= 0) {
    		if (receiveIndex == 0) {
    			if (receivedCommand[0] != COMMAND_START[0]) {
    				resetAll();
    			}
    			return;
    		}
    		if (receiveIndex == 1) {
    			if (receivedCommand[1] != COMMAND_START[1]) {
    				if (receivedCommand[1] == COMMAND_START[0]) {
    					receivedCommand[0] = COMMAND_START[0];
    					receiveIndex = 0;
    					commandLength = -1;
    				} else {
    					resetAll();
    				}
    			}
    			return;
    		}
    		if ((receiveIndex >= 5) && (commandLength == -1)) {
    			commandLength = (receivedCommand[4] * 0x100) + receivedCommand[5];
    			if ((commandLength < 0) || (commandLength > (int)sizeof(receivedCommand) - 7)) {
    				resyncReceiveBuffer();
    				continue;
    			}
    		}
    		if ((commandLength > -1) && (receiveIndex >= (6 + commandLength))) {
    			int frameEnd = 6 + commandLength;
    			int expChecksum = 0;
    			for (int i = 0; i < frameEnd; i++) {
    				expChecksum += receivedCommand[i];
    			}
    			expChecksum = expChecksum % 0x100;
    			if (expChecksum == receivedCommand[frameEnd]) {
    				logIncomingCommand("processSerial", LOG_LEVEL_VERBOSE);
    				processSerialCommand(now);
    				if (receiveIndex == frameEnd) {
    					resetAll();
    					return;
    				}
    				int remaining = receiveIndex - frameEnd;
    				memmove(receivedCommand, &receivedCommand[frameEnd + 1], remaining);
    				receiveIndex = remaining - 1;
    				commandLength = -1;
    				continue;
    			} else {
    				resyncReceiveBuffer();
    				continue;
    			}
    		}
    		return;
    	}
    }

    int getIndex(unsigned char c) {
    	const char HEX_DIGITS[] = { '0', '1', '2', '3', '4', '5', '6', '7', '8',
    			'9', 'a', 'b', 'c', 'd', 'e', 'f' };
    	int result = -1;
    	for (int i = 0; i < 16; i++) {
    		if (c == HEX_DIGITS[i]) {
    			result = i;
    			break;
    		}
    	}
    	return result;
    }

    byte getDayOfWeek(unsigned long epochTime) {
    	byte dayOfWeek = wClock->getWeekDay(epochTime);
    	//make sunday a seven
    	dayOfWeek = (dayOfWeek == 0 ? 7 : dayOfWeek);
    	return dayOfWeek;
    }

    byte getDayOfWeek() {
    	unsigned long epochTime = wClock->getEpochTimeLocal();
    	epochTime = epochTime + (getSchedulesDayOffset() * 86400UL);
    	return getDayOfWeek(epochTime);
    }

    bool isWeekend() {
    	byte dayOfWeek = getDayOfWeek();
    	return ((dayOfWeek == 6) || (dayOfWeek == 7));
    }

	void logIncomingCommand(const char * message, int logLevel=LOG_LEVEL_TRACE){
		network->log()->printLevel(logLevel, F("MCU: %s;%s"), message,
		this->getIncomingCommandAsString().c_str());
	}

    void processSerialCommand(unsigned long now) {
    	if (commandLength > -1) {
			bool knownCommand = false;
    		//unknown
    		//55 aa 00 00 00 00
    		this->receivingDataFromMcu = true;
			// header 
			if (receivedCommand[0] == 0x55 && receivedCommand[1] == 0xaa) {
				//version
				if (receivedCommand[2] == 0x00 || receivedCommand[2] == 0x01 || receivedCommand[2] == 0x03 ){
					if (receivedCommand[3] == 0x00) {
						if (this->commandLength >= 1) {
							switch (receivedCommand[6]) {
							case 0x00:
							case 0x01:
								knownCommand = true;
								//ignore, heartbeat MCU
								//55 aa 01 00 00 01 01
								//55 aa 01 00 00 01 00
								if (receivedCommand[6] == 0x00){
									network->log()->notice(F("MCU sent first heart beat"));
									if (isMcuInitialized()) {
										if (network->isSoftAPDesired()) {
											reportNetworkToMcu(mcuNetworkMode::MCU_NETWORKMODE_SMARTCONFIG);
										} else if (network->isStation()) {
											if (network->isWifiConnected()) {
												reportNetworkToMcu((network->isSupportingMqtt() && !network->isMqttConnected())
													? mcuNetworkMode::MCU_NETWORKMODE_CONNECTED
													: mcuNetworkMode::MCU_NETWORKMODE_CONNECTEDCLOUD);
											} else {
												reportNetworkToMcu(mcuNetworkMode::MCU_NETWORKMODE_NOTCONNECTED);
											}
										}
										if (wClock->isClockSynced()) {
											sendActualTimeToBecaRequested(timeIsRequestedLocaltime);
										}
										queryAllDPs();
									}
								}
								break;
							//default:
								//notifyUnknownCommand();
							}
						}
					} else if (receivedCommand[3] == 0x02) {
						//ignore, MCU response to working mode
						//55 aa 01 02 00 00
						network->log()->trace(F("MCU working mode %d %d"), receivedCommand[4] , receivedCommand[5] );
						if (mcuInitializeState==4) mcuInitializeState++;
						knownCommand = true;
					} else if (receivedCommand[3] == 0x03) {
						//ignore, MCU response to wifi state
						//55 aa 01 03 00 00
						network->log()->trace(F("MCU wifi state response"));
						knownCommand = true;
					} else if (receivedCommand[3] == 0x04) {
						//Setup initialization request
						// long press DOWN-button during state off
						// long press DOWN+POWER-buttons during state on
						// in second mode no WifiModeCommands (reportNetworkToMcu) are accepted
						//received: 55 aa 01 04 00 00
						
						knownCommand = true;
						network->log()->trace(F("MCU sent wifi reset"));
						unsigned char configCommand[] = { 0x55, 0xAA, 0x00, 0x04, 0x00,
								0x00 };
						commandCharsToSerial(6, configCommand);
						reportNetworkToMcu(mcuNetworkMode::MCU_NETWORKMODE_SMARTCONFIG);
						if (onConfigurationRequest) {
							onConfigurationRequest();
						}
					} else if (receivedCommand[3] == 0x05) {
						// select AP mode
						//received: 55 aa 01 05 00 01 XX   ( 00 = smartconfig, 01 = AP mode)
						// not currently sent my MCU
						if (this->commandLength >= 1) {
							knownCommand = true;
							network->log()->trace(F("MCU requests wifi mode %d"), receivedCommand[6] );
							unsigned char configCommand[] = { 0x55, 0xAA, 0x00, 0x05, 0x00,
									0x00 };
							commandCharsToSerial(6, configCommand);
							reportNetworkToMcu(receivedCommand[6] == 0x01 ? mcuNetworkMode::MCU_NETWORKMODE_APCONFIG : mcuNetworkMode::MCU_NETWORKMODE_SMARTCONFIG);
							if (onConfigurationRequest) {
								onConfigurationRequest();
							}
						}
					} else if (receivedCommand[3] == 0x07) {
						if (this->commandLength >= 1) {
						bool changed = false;
						bool newChanged = false;
						bool schedulesChanged = false;
						bool newB;
						float newValue;
						byte newByte;
						int cmdLen = this->commandLength;
						//Status report from MCU
						switch (receivedCommand[6]) {
						case 0x01:
							if (cmdLen == 0x05) {
								//device On/Off
								//55 aa 00 06 00 05 01 01 00 01 00|01
								newB = (receivedCommand[10] == 0x01);
								newChanged = (deviceOn->isNull() || (newB != deviceOn->getBoolean()));
								changed = (changed || newChanged);
								deviceOn->setBoolean(newB);
								receivedStates[0] = true;
								if (newChanged || mode->isNull()) {
									updateRelaySimulation();
									updateModeAndAction();
								}
								logIncomingCommand("deviceOn_x01", (newChanged ? LOG_LEVEL_TRACE : LOG_LEVEL_VERBOSE));
								knownCommand = true;
								if (newChanged && newB && onPowerButtonOn) onPowerButtonOn();
							}
							break;
						case 0x02:
							if (cmdLen == 0x08) {
								//target Temperature for manual mode
								//e.g. 24.5C: 55 aa 01 07 00 08 02 02 00 04 00 00 00 31
								newValue = static_cast<float>(receivedCommand[13] / getTemperatureFactor());
								newChanged = (targetTemperature->isNull() || !WProperty::isEqual(targetTemperatureManualMode, newValue, 0.01));
								changed = (changed || newChanged);
								targetTemperatureManualMode = newValue;
								receivedStates[1] = true;
								if (changed) updateTargetTemperature();
								logIncomingCommand(((String)"targetTemperature_x02:"+(String)targetTemperatureManualMode+"/"+(String)newValue).c_str(), (newChanged ? LOG_LEVEL_TRACE : LOG_LEVEL_VERBOSE));
								knownCommand = true;
							}
							break;

						case 0x03:
							if (cmdLen == 0x08) {
								//actual Temperature
								//e.g. 23C: 55 aa 01 07 00 08 03 02 00 04 00 00 00 2e
								newValue = static_cast<float>(static_cast<int8_t>(receivedCommand[13]) / getTemperatureFactor());
								newChanged = (actualTemperature->isNull() || !actualTemperature->equalsDouble(newValue));
								changed = (changed || newChanged);
								actualTemperature->setDouble(newValue);
								receivedStates[2] = true;
								logIncomingCommand("actualTemperature_x03", (newChanged ? LOG_LEVEL_TRACE : LOG_LEVEL_VERBOSE));
								knownCommand = true;
							}
							break;
						case 0x04:
							if (cmdLen == 0x05) {
								//manualMode?
								newB = (receivedCommand[10] == 0x01);
								newChanged = (schedulesMode->isNull() || (!newB && schedulesMode->equalsString(SCHEDULES_MODE_OFF)) || (newB && schedulesMode->equalsString(SCHEDULES_MODE_AUTO)));
								changed = (changed || newChanged);
								schedulesMode->setString(newB ? SCHEDULES_MODE_OFF : SCHEDULES_MODE_AUTO);
								if (newChanged){
									network->log()->trace(F("Manual Mode newChanged to %s"), (newB ? "on" : "off"));
									holdFromScheduler();
									updateCurrentSchedulePeriod();
									updateTargetTemperature();
									updateRelaySimulation();
									updateModeAndAction();
									updatePreset();
								}
								receivedStates[3] = true;
								logIncomingCommand("manualMode_x04", (newChanged ? LOG_LEVEL_TRACE : LOG_LEVEL_VERBOSE));
								knownCommand = true;
							}
							break;
						case 0x05:
							if (cmdLen == 0x05) {
								//ecoMode
								newB = (receivedCommand[10] == 0x01);
								newChanged = (ecoMode->isNull() || (newB != ecoMode->getBoolean()));
								changed = (changed || newChanged);
								ecoMode->setBoolean(newB);
								if (newChanged) {
									holdFromScheduler();
									updatePreset();
									updateTargetTemperature();
									updateRelaySimulation();
									updateModeAndAction();
								}
								receivedStates[4] = true;
								logIncomingCommand("ecoMode_x05", (newChanged ? LOG_LEVEL_TRACE : LOG_LEVEL_VERBOSE));
								knownCommand = true;
							}
							break;
						case 0x06:
							if (cmdLen == 0x05) {
								//locked
								newB = (receivedCommand[10] == 0x01);
								newChanged = (locked->isNull() || (newB != locked->getBoolean()));
								changed = (changed || newChanged);
								locked->setBoolean(newB);
								receivedStates[5] = true;
								logIncomingCommand("locked_x06", (newChanged ? LOG_LEVEL_TRACE : LOG_LEVEL_VERBOSE));
								knownCommand = true;
							}
							break;
						case 0x65: //MODEL_BHT_002_GBLW
						case 0x68: //MODEL_BAC_002_ALW
							if (cmdLen == 0x3A) {
								//schedules 0x65 at heater model, 0x68 at fan model, example
								//55 AA 00 06 00 3A 65 00 00 36
								//00 07 28 00 08 1E 1E 0B 1E 1E 0D 1E 00 11 2C 00 16 1E
								//00 06 28 00 08 28 1E 0B 28 1E 0D 28 00 11 28 00 16 1E
								//00 06 28 00 08 28 1E 0B 28 1E 0D 28 00 11 28 00 16 1E
								this->schedulesDataPoint = receivedCommand[6];
								//this->thermostatModel->setByte(this->schedulesDataPoint == 0x65 ? MODEL_BHT_002_GBLW : MODEL_BAC_002_ALW);
								for (int i = 0; i < 54; i++) {
									newByte = receivedCommand[i + 10];
									schedulesChanged = (newChanged=((schedulesChanged) || (newByte != schedules[i])));
									schedules[i] = newByte;
								}
								logIncomingCommand(getThermostatModel() == MODEL_BHT_002_GBLW ? "schedules_x65" : "schedules_x68", (newChanged ? LOG_LEVEL_TRACE : LOG_LEVEL_VERBOSE));
								if (schedulesChanged){
									updateCurrentSchedulePeriod();
									updateTargetTemperature();
									updateRelaySimulation();
									updateModeAndAction();
								}
								knownCommand = true;
							} else if (cmdLen == 0x05) {
								//Unknown permanently sent from MCU
								//55 aa 01 07 00 05 68 01 00 01 01
								knownCommand = true;
							}
							break;
						case 0x66:
							if (cmdLen == 0x08) {
								//MODEL_BHT_002_GBLW - actualFloorTemperature
								//55 aa 01 07 00 08 66 02 00 04 00 00 00 00
								newValue = static_cast<float>(static_cast<int8_t>(receivedCommand[13]) / getTemperatureFactor());
								if (actualFloorTemperature != nullptr) {
									newChanged = (actualFloorTemperature->isNull() || !actualFloorTemperature->equalsDouble(newValue));
									changed = (changed || newChanged);
									actualFloorTemperature->setDouble(newValue);
								}
								logIncomingCommand("actualFloorTemperature_x66", (newChanged ? LOG_LEVEL_TRACE : LOG_LEVEL_VERBOSE));
								knownCommand = true;
							} else if (cmdLen == 0x05) {
								//MODEL_BAC_002_ALW - systemMode
								//cooling:     55 AA 00 06 00 05 66 04 00 01 00
								//heating:     55 AA 00 06 00 05 66 04 00 01 01
								//ventilation: 55 AA 00 06 00 05 66 04 00 01 02
								//this->thermostatModel->setByte(MODEL_BAC_002_ALW);
								if (systemMode != nullptr) {
									newChanged = (systemMode->isNull() || (receivedCommand[10] != this->getSystemModeAsByte()));
									changed = (changed || newChanged);
									switch (receivedCommand[10]) {
									case 0x00 :
										systemMode->setString(SYSTEM_MODE_COOL);
										break;
									case 0x01 :
										systemMode->setString(SYSTEM_MODE_HEAT);
										break;
									case 0x02 :
										systemMode->setString(SYSTEM_MODE_FAN);
										break;
									}
									if (newChanged) {
										updateTargetTemperature();
										updateRelaySimulation();
										updateModeAndAction();
									}
								}
								logIncomingCommand("systemMode_x66", (newChanged ? LOG_LEVEL_TRACE : LOG_LEVEL_VERBOSE));
								knownCommand = true;
							}
							break;
						case 0x67:
							if (cmdLen == 0x05) {
								//fanSpeed
								//auto   - 55 aa 01 07 00 05 67 04 00 01 00
								//low    - 55 aa 01 07 00 05 67 04 00 01 03
								//medium - 55 aa 01 07 00 05 67 04 00 01 02
								//high   - 55 aa 01 07 00 05 67 04 00 01 01
								if (fanMode != nullptr) {
									newChanged = (fanMode->isNull() || (receivedCommand[10] != this->getFanModeAsByte()));
									changed = (changed || newChanged);
									switch (receivedCommand[10]) {
									case 0x00 :
										fanMode->setString(FAN_MODE_AUTO);
										break;
									case 0x03 :
										fanMode->setString(FAN_MODE_LOW);
										break;
									case 0x02 :
										fanMode->setString(FAN_MODE_MEDIUM);
										break;
									case 0x01 :
										fanMode->setString(FAN_MODE_HIGH);
										break;
									}
								}
								logIncomingCommand("fanSpeed_x67", (newChanged ? LOG_LEVEL_TRACE : LOG_LEVEL_VERBOSE));
								knownCommand = true;
							}
							break;
						}
						if (knownCommand) {
							if (changed) {
								network->log()->notice(F("ReceivedSerial/Changed"));
								notifyState();
							} else if (schedulesChanged) {
								network->log()->notice(F("ReceivedSerial/schedulesChanged"));
								notifySchedules();
							}
							if (mcuInitializeState == 6) {
								mcuInitSawDpInState6 = true;
								if (isDeviceStateComplete() || (now - lastMcuInitStepMillis > 1500)) {
									mcuInitializeState = 7;
								}
							}
						}
						}
					} else if (receivedCommand[3] == 0x01) {
						// Product ID Answer
						// 55 aa 01 01 00 15
						// HE AD VR CM LENGT 
						network->log()->notice(F("Product ID Answer from MCU (commandLength: %d)"), commandLength);
						logIncomingCommand("productId" , LOG_LEVEL_NOTICE);
						knownCommand=true;
						if (this->commandLength >= 1){
							char buf[256];
							size_t copyLen = static_cast<size_t>(this->commandLength);
							if (copyLen >= sizeof(buf)) {
								copyLen = sizeof(buf) - 1;
							}
							for (size_t i = 0; i < copyLen; i++){
								buf[i] = receivedCommand[6 + i];
							}
							buf[copyLen] = '\0';
							this->mcuId->setString(buf); 
							if (mcuInitializeState == 2) {
								mcuInitializeState++;
								lastMcuInitStepMillis = now;
							}
							network->log()->notice(F("Product ID: '%s'"), buf);

						}
					} else if (receivedCommand[3] == 0x0C) {
						//Request for time sync from MCU : 55 aa 01 0c 00 00
						network->log()->notice(F("Request for GMT time sync from MCU"));
						if (wClock->isClockSynced()) {
							this->sendActualTimeToBeca(false);
						} else {
							this->sendActualTimeToBecaRequested(false);
						}
						lastTimeRequested=now;
						knownCommand=true;
					} else if (receivedCommand[3] == 0x1C) {
						//Request for time sync from MCU : 55 aa 01 1c 00 00
						network->log()->notice(F("Request for local time sync from MCU"));
						if (wClock->isClockSynced()) {
							this->sendActualTimeToBeca(true);
						} else {
							this->sendActualTimeToBecaRequested(true);
						}
						lastTimeRequested=now;
						knownCommand=true;
					}

				} //55 aa 00|01
			} // 55 aa
			this->receivingDataFromMcu = false;
			if (!knownCommand){
				logIncomingCommand("unknown", LOG_LEVEL_WARNING);
			}
    	} // command length

		
    }

    void deviceOnToMcu(WProperty* property) {
    	if (!isSuppressingMcuTx()) {
       		//55 AA 00 06 00 05 01 01 00 01 01
       		byte dt = (this->deviceOn->getBoolean() ? 0x01 : 0x00);
       		unsigned char deviceOnCommand[] = { 0x55, 0xAA, 0x00, 0x06, 0x00, 0x05,
       		                                    0x01, 0x01, 0x00, 0x01, dt};
       		commandCharsToSerial(11, deviceOnCommand);
       		//notifyState();
     	}
    }
	/* gets called:
	 * If MCU sends changed manualTemperature
	 * If MCU sends mode Change
	 * If Scheduler Period Changed
	 */
    void updateTargetTemperature() {
		if (ecoMode->getBoolean()) {
			targetTemperature->setSuppressOnChange();
			if (getThermostatModel() == MODEL_BAC_002_ALW && this->systemMode != nullptr &&
			 (this->systemMode->equalsString(SYSTEM_MODE_COOL) || this->systemMode->equalsString(SYSTEM_MODE_FAN))){
				targetTemperature->setDouble(ECOMODETEMP_COOL);
			} else {
				targetTemperature->setDouble(ECOMODETEMP);
			}
			updateRelaySimulation();
		} else if (schedulesMode->equalsString(SCHEDULES_MODE_AUTO) && (this->currentSchedulePeriod != -1)) {
			double temp = (double) schedules[this->currentSchedulePeriod + 2] / getTemperatureFactor();
			char dayChar = (currentSchedulePeriod>=36 ? SCHEDULES_DAYS[2] : (currentSchedulePeriod>=18 ? SCHEDULES_DAYS[1] : SCHEDULES_DAYS[0]));
			char periodChar = SCHEDULES_PERIODS[(this->currentSchedulePeriod % 18) / 3];
			char strTemp[12];
			dtostrf(temp, 1, 1, strTemp);
			network->log()->notice(F("We take temperature from period '%c%c', Schedule temperature is %s"), dayChar, periodChar, strTemp);
			targetTemperature->setSuppressOnChange();
			targetTemperature->setDouble(temp);
			updateRelaySimulation();
		} else if (receivedStates[1]) {
			targetTemperature->setSuppressOnChange();
			targetTemperature->setDouble(targetTemperatureManualMode);
			updateRelaySimulation();
		}
	}

	void updateCurrentSchedulePeriod() {
		if ((receivedSchedules()) && (wClock->isValidTime())) {
    		byte weekDay = wClock->getWeekDay();
    		weekDay += getSchedulesDayOffset();
    		weekDay = weekDay % 7;
    		int startAddr = (weekDay == 0 ? 36 : (weekDay == 6 ? 18 : 0));
    		int period = 0;
    		if (wClock->isTimeEarlierThan(schedules[startAddr + period * 3 + 1], schedules[startAddr + period * 3 + 0])) {
    			//Jump back to day before and last schedule of day
    			weekDay = (weekDay + 6) % 7;
    			startAddr = (weekDay == 0 ? 36 : (weekDay == 6 ? 18 : 0));
    			period = 5;
    		} else {
    			//check the schedules in same day
    			for (int i = 1; i < 6; i++) {
    				if (i < 5) {
    					if (wClock->isTimeBetween(schedules[startAddr + i * 3 + 1], schedules[startAddr + i * 3 + 0],
    							                  schedules[startAddr + (i + 1) * 3 + 1], schedules[startAddr + (i + 1) * 3 + 0])) {
    						period = i;
    						break;
    					}
    				} else if (wClock->isTimeLaterThan(schedules[startAddr + 5 * 3 + 1], schedules[startAddr + 5 * 3 + 0])) {
    					period = 5;
    				}
    			}
    		}


			int newPeriod = startAddr + period * 3;
			if (/*(getThermostatModel() != MODEL_ET_81_W) && */ (this->switchBackToAuto->getBoolean()) &&
				(this->currentSchedulePeriod > -1) && (newPeriod != this->currentSchedulePeriod) &&
				(this->schedulesMode->equalsString(SCHEDULES_MODE_OFF))) {
				network->log()->notice(PSTR("Changed automatically back to Schedule from Manual"));
				this->schedulesMode->setString(SCHEDULES_MODE_AUTO);
			}
			if (this->currentSchedulePeriod!=newPeriod){
				this->currentSchedulePeriod = newPeriod;
				network->log()->notice(PSTR("SchedulePeriod Changed"));
				updateTargetTemperature();
			}
    	} else {
			this->currentSchedulePeriod = -1;
    	}
    }

    void onChangeTargetTemperature(WProperty* property) {
		if (isSuppressingMcuTx()) return;
		network->log()->trace(PSTR("Got new targetTemperature"));
		double newTarget = this->targetTemperature->getDouble();
		bool tempChanged = !WProperty::isEqual(targetTemperatureManualMode, newTarget, 0.01);
		bool wasAuto = schedulesMode->equalsString(SCHEDULES_MODE_AUTO);
		if (wasAuto){
			network->log()->trace(PSTR("Got new targetTemperature: Switching from Schedule to Manual"));
			targetTemperatureManualMode = newTarget;
			schedulesMode->setString(SCHEDULES_MODE_OFF);
		}
		if (schedulesMode->equalsString(SCHEDULES_MODE_OFF)){
			// only set targetTemperatureManualMode and targetTemperatureManualModeToMcu() if current mode is Manual
			if (wasAuto || tempChanged) {
				targetTemperatureManualMode = newTarget;
				char strTemp[12];
				dtostrf(targetTemperatureManualMode, 1, 1, strTemp);
				network->log()->trace(F("onChangeTargetTemperature, temp: %s"), strTemp);
				targetTemperatureManualModeToMcu();
			} else {
				char strTemp[12];
				dtostrf(newTarget, 1, 1, strTemp);
				network->log()->trace(F("setTargetTemperatureNoChange, temp: %s"), strTemp);
			}
		}
		updateRelaySimulation();
    }

    void targetTemperatureManualModeToMcu() {
    	if (!isSuppressingMcuTx()) {
    		char strTemp[12];
    		dtostrf(targetTemperatureManualMode, 1, 1, strTemp);
    		network->log()->notice(F("Set target Temperature (manual mode) to %s"), strTemp);
    	    //55 AA 00 06 00 08 02 02 00 04 00 00 00 2C
			long rounded = lround(targetTemperatureManualMode * getTemperatureFactor());
			byte dt = static_cast<byte>(constrain(rounded, 0L, 255L));
    	    unsigned char setTemperatureCommand[] = { 0x55, 0xAA, 0x00, 0x06, 0x00, 0x08,
    	    		0x02, 0x02, 0x00, 0x04,
					0x00, 0x00, 0x00, dt};
    	    commandCharsToSerial(14, setTemperatureCommand);
    	}
    }

	void onChangeActualTemperature(WProperty *property) {
		updateRelaySimulation();
	}

	void updateRelaySimulation() {
		if (!actualTemperature || !targetTemperature || !deadzoneTemp || !state) return;
		if (actualTemperature->isNull() || targetTemperature->isNull()) return;
		if (!this->deviceOn->getBoolean()) {
			if (!isSupportingHeatingRelay() && !isSupportingCoolingRelay()) {
				this->state->setString(STATE_OFF);
			}
			updateModeAndAction();
			return;
		}
		float actual = actualTemperature->getDouble();
		float target = targetTemperature->getDouble();
		int dz = deadzoneTemp->getByte();
		bool isHeating = false;
		bool isCooling = false;
		if (getThermostatModel() == MODEL_BHT_002_GBLW){
			isHeating = true;
		} else if (getThermostatModel() == MODEL_BAC_002_ALW){
			if (!systemMode || systemMode->isNull()) return;
			if (this->systemMode->equalsString(SYSTEM_MODE_FAN)) {
				if (!isSupportingHeatingRelay() && !isSupportingCoolingRelay()) {
					this->state->setString(STATE_FAN);
				}
				updateModeAndAction();
				return;
			} else if (this->systemMode->equalsString(SYSTEM_MODE_HEAT)){
				isHeating = true;
			} else if (this->systemMode->equalsString(SYSTEM_MODE_COOL)){
				isCooling = true;
			}
		}
		if (!isSupportingHeatingRelay() && isHeating){
			if (actual >= target){
				if (!this->state->equalsString(STATE_OFF)) {
					network->log()->notice(F("RelaySimulation: State OFF"));
					this->state->setString(STATE_OFF);
				}
			} else if (actual <= (target - dz)){
				if (!this->state->equalsString(STATE_HEATING)) {
					network->log()->notice(F("RelaySimulation: State HEATING"));
					this->state->setString(STATE_HEATING);
				}
			} else if (this->state->isNull()) {
				this->state->setString(STATE_OFF);
			}
			updateModeAndAction();
		} else if (!isSupportingCoolingRelay() && isCooling){
			if (actual <= target){
				if (!this->state->equalsString(STATE_OFF)) {
					network->log()->notice(F("RelaySimulation: State OFF"));
					this->state->setString(STATE_OFF);
				}
			} else if (actual >= (target + dz)){
				if (!this->state->equalsString(STATE_COOLING)) {
					network->log()->notice(F("RelaySimulation: State COOLING"));
					this->state->setString(STATE_COOLING);
				}
			} else if (this->state->isNull()) {
				this->state->setString(STATE_OFF);
			}
			updateModeAndAction();
		} else {
			updateModeAndAction();
		}
	}

    void schedulesModeToMcu(WProperty* property) {
    	if (!isSuppressingMcuTx()) {
			network->log()->trace(F("schedulesModeToMcu %s"), property->c_str());
			if (!schedulesMode->equalsString(SCHEDULES_MODE_OFF) && !schedulesMode->equalsString(SCHEDULES_MODE_AUTO)) {
				// correct to valid value
				this->schedulesMode->setSuppressOnChange();
				this->schedulesMode->setString(SCHEDULES_MODE_AUTO);
			}
        	//55 AA 00 06 00 05 04 04 00 01 01
        	byte dt = (schedulesMode->equalsString(SCHEDULES_MODE_OFF) ? 0x01 : 0x00);
        	unsigned char deviceOnCommand[] = { 0x55, 0xAA, 0x00, 0x06, 0x00, 0x05,
        	                                    0x04, 0x04, 0x00, 0x01, dt};
        	commandCharsToSerial(11, deviceOnCommand);
			holdStateRequest(property);
			updateCurrentSchedulePeriod();
			updateTargetTemperature();
			updateModeAndAction();
        }
    }

	void holdStateToScheduleMode(WProperty* property) {
		if (isSuppressingMcuTx()) return;
		if (holdState->equalsString(HOLD_STATE_MANUAL)){
			this->ecoMode->setBoolean(false);
			this->schedulesMode->setString(SCHEDULES_MODE_OFF);
		} else if (holdState->equalsString(HOLD_STATE_SCHEDULER)){
			this->ecoMode->setBoolean(false);
			this->schedulesMode->setString(SCHEDULES_MODE_AUTO);
		} else if (holdState->equalsString(HOLD_STATE_OFF)){
			this->ecoMode->setBoolean(false);
		} else if (holdState->equalsString(HOLD_STATE_ECO)){
			this->ecoMode->setBoolean(true);
		} else {
			// correct to valid value
			this->ecoMode->setBoolean(false);
			this->holdState->setSuppressOnChange();
			this->holdState->setString(HOLD_STATE_SCHEDULER);
			this->schedulesMode->setString(SCHEDULES_MODE_AUTO);
		}
	}

	void holdStateRequest(WProperty* property) {
		if (ecoMode->getBoolean()){
			this->holdState->setSuppressOnChange();
			this->holdState->setString(HOLD_STATE_ECO);
		} else if (schedulesMode->equalsString(SCHEDULES_MODE_OFF)){
			this->holdState->setSuppressOnChange();
			this->holdState->setString(HOLD_STATE_MANUAL);
		} else {
			this->holdState->setSuppressOnChange();
			this->holdState->setString(HOLD_STATE_SCHEDULER);
		}
	}

	void holdFromScheduler(){
		this->holdState->setSuppressOnChange();
		if (ecoMode->getBoolean()){
			//if ecoMode is On we must not return an holdState
			holdState->setString(HOLD_STATE_ECO);
		} else if (schedulesMode->equalsString(SCHEDULES_MODE_OFF)){
			holdState->setString(HOLD_STATE_MANUAL);
		} else {
			holdState->setString(HOLD_STATE_SCHEDULER);
		}
	}

    void ecoModeToMcu(WProperty* property) {
       	if (!isSuppressingMcuTx()) {
       		//55 AA 00 06 00 05 05 01 00 01 01
       		byte dt = (this->ecoMode->getBoolean() ? 0x01 : 0x00);
       		unsigned char deviceOnCommand[] = { 0x55, 0xAA, 0x00, 0x06, 0x00, 0x05,
       		                                    0x05, 0x01, 0x00, 0x01, dt};
       		commandCharsToSerial(11, deviceOnCommand);
			holdFromScheduler();
       	}
    }
 	void modeToMcu(WProperty* property) {
		if (isSuppressingMcuTx()) return;
		network->log()->trace(F("modeToMcu %s"), property->c_str());
		if (getThermostatModel() == MODEL_BHT_002_GBLW) {
			if (this->mode->equalsString(MODE_OFF)){
				this->deviceOn->setBoolean(false);
			} else if (this->mode->equalsString(MODE_AUTO)){
				this->deviceOn->setBoolean(true);
				this->schedulesMode->setString(SCHEDULES_MODE_AUTO);
			} else if (this->mode->equalsString(MODE_HEAT)){
				this->deviceOn->setBoolean(true);
				this->schedulesMode->setString(SCHEDULES_MODE_OFF);
			} else {
				network->log()->warning(F("modeToMcu unknown mode %s"), property->c_str());
			}
			bool prevInternal = this->internalStateUpdate;
			this->internalStateUpdate = true;
			updateRelaySimulation();
			updateModeAndAction();
			this->internalStateUpdate = prevInternal;
		} else if (getThermostatModel() == MODEL_BAC_002_ALW){		
			if (this->mode->equalsString(MODE_OFF)){
				this->deviceOn->setBoolean(false);
				bool prevInternal = this->internalStateUpdate;
				this->internalStateUpdate = true;
				updateRelaySimulation();
				updateModeAndAction();
				this->internalStateUpdate = prevInternal;
			} else if (this->mode->equalsString(MODE_AUTO)){
				// not supported on BAC-002-ALW: restore mode
				bool prevInternal = this->internalStateUpdate;
				this->internalStateUpdate = true;
				updateModeAndAction();
				this->internalStateUpdate = prevInternal;
			} else if (this->mode->equalsString(MODE_HEAT)){
				this->deviceOn->setBoolean(true);
				this->systemMode->setString(SYSTEM_MODE_HEAT);
				bool prevInternal = this->internalStateUpdate;
				this->internalStateUpdate = true;
				updateRelaySimulation();
				updateModeAndAction();
				this->internalStateUpdate = prevInternal;
			} else if (this->mode->equalsString(MODE_COOL)){
				this->deviceOn->setBoolean(true);
				this->systemMode->setString(SYSTEM_MODE_COOL);
				bool prevInternal = this->internalStateUpdate;
				this->internalStateUpdate = true;
				updateRelaySimulation();
				updateModeAndAction();
				this->internalStateUpdate = prevInternal;
			} else if (this->mode->equalsString(MODE_FAN)){
				this->deviceOn->setBoolean(true);
				this->systemMode->setString(SYSTEM_MODE_FAN);
				bool prevInternal = this->internalStateUpdate;
				this->internalStateUpdate = true;
				updateRelaySimulation();
				updateModeAndAction();
				this->internalStateUpdate = prevInternal;
			} else {
				network->log()->warning(F("modeToMcu unknown mode %s"), property->c_str());
				bool prevInternal = this->internalStateUpdate;
				this->internalStateUpdate = true;
				updateModeAndAction();
				this->internalStateUpdate = prevInternal;
			}
		}
	}


	void presetToMcu(WProperty* property) {
		if (isSuppressingMcuTx()) return;
		network->log()->trace(F("presetToMcu %s"), property->c_str());
		if (this->mode->equalsString(MODE_OFF)){
			bool prevInternal = this->internalStateUpdate;
			this->internalStateUpdate = true;
			updatePreset();
			this->internalStateUpdate = prevInternal;
			return;
		} else if (this->preset->equalsString(PRESET_AWAY)){
			this->ecoMode->setBoolean(true);
		} else if (getThermostatModel() == MODEL_BAC_002_ALW && this->preset->equalsString(PRESET_SCHEDULER)){
			this->ecoMode->setBoolean(false);
			this->schedulesMode->setString(SCHEDULES_MODE_AUTO);
			this->holdState->setSuppressOnChange();
			this->holdState->setString(HOLD_STATE_SCHEDULER);
		} else {
			this->ecoMode->setBoolean(false);
			if (getThermostatModel() == MODEL_BAC_002_ALW){
				this->schedulesMode->setString(SCHEDULES_MODE_OFF);
				this->holdState->setSuppressOnChange();
				this->holdState->setString(HOLD_STATE_MANUAL);
			}
		}
		bool prevInternal = this->internalStateUpdate;
		this->internalStateUpdate = true;
		updateCurrentSchedulePeriod();
		updateTargetTemperature();
		updateRelaySimulation();
		updateModeAndAction();
		this->internalStateUpdate = prevInternal;
	}

    void updateModeAndAction() {
		bool prevInternal = this->internalStateUpdate;
		this->internalStateUpdate = true;
		if (!this->deviceOn->getBoolean()){
			this->mode->setSuppressOnChange();
			this->mode->setString(MODE_OFF);
		} else {
			if (getThermostatModel() == MODEL_BHT_002_GBLW){
				this->mode->setSuppressOnChange();
				if (this->schedulesMode->equalsString(SCHEDULES_MODE_AUTO)){
					this->mode->setString(MODE_AUTO);
				} else {
					this->mode->setString(MODE_HEAT);
				}
			} else if (getThermostatModel() == MODEL_BAC_002_ALW){
				if (this->systemMode != nullptr) {
					if (this->systemMode->equalsString(SYSTEM_MODE_HEAT)){
						this->mode->setSuppressOnChange();
						this->mode->setString(MODE_HEAT);
					} else if (this->systemMode->equalsString(SYSTEM_MODE_COOL)){
						this->mode->setSuppressOnChange();
						this->mode->setString(MODE_COOL);
					} else if (this->systemMode->equalsString(SYSTEM_MODE_FAN)){
						this->mode->setSuppressOnChange();
						this->mode->setString(MODE_FAN);
					}
				}
			}
		}

		// mode to action
		this->action->setSuppressOnChange();
		if (this->mode->isNull() || this->mode->equalsString(MODE_OFF)) {
			this->action->setString(ACTION_OFF);
		} else if (getThermostatModel() == MODEL_BAC_002_ALW) {
			if (this->state->isNull() || this->state->equalsString(STATE_OFF)){
				this->action->setString(ACTION_IDLE);
			} else if (this->systemMode != nullptr && this->systemMode->equalsString(SYSTEM_MODE_HEAT)){
				this->action->setString(ACTION_HEATING);
			} else if (this->systemMode != nullptr && this->systemMode->equalsString(SYSTEM_MODE_COOL)){
				this->action->setString(ACTION_COOLING);
			} else if (this->systemMode != nullptr && this->systemMode->equalsString(SYSTEM_MODE_FAN)){
				this->action->setString(ACTION_FAN);
			} 
		} else if (getThermostatModel() == MODEL_BHT_002_GBLW){
			if (this->state->isNull() || this->state->equalsString(STATE_OFF)){
				this->action->setString(ACTION_IDLE);
			} else {
				this->action->setString(ACTION_HEATING);
			}
		}
		this->internalStateUpdate = prevInternal;
	}


	void updatePreset() {
		this->preset->setSuppressOnChange();
		if (this->ecoMode->getBoolean()){
			this->preset->setString(PRESET_AWAY);
		} else if (getThermostatModel() == MODEL_BAC_002_ALW && this->schedulesMode->equalsString(SCHEDULES_MODE_AUTO)){
			this->preset->setString(PRESET_SCHEDULER);
		} else {
			this->preset->setString(PRESET_NONE);
		}
	}

    void lockedToMcu(WProperty* property) {
       	if (!isSuppressingMcuTx()) {
       		//55 AA 00 06 00 05 06 01 00 01 01
       		byte dt = (this->locked->getBoolean() ? 0x01 : 0x00);
       		unsigned char deviceOnCommand[] = { 0x55, 0xAA, 0x00, 0x06, 0x00, 0x05,
       		                                    0x06, 0x01, 0x00, 0x01, dt};
       		commandCharsToSerial(11, deviceOnCommand);
       		//notifyState();
       	}
    }

    bool receivedSchedules() {
    	return ((network->isDebug()) || (this->schedulesDataPoint != 0x00));
    }

    void notifyState() {
    	lastNotify = 0;
    }

    void notifySchedules() {
    	schedulesPendingMqttNotify = true;
    }

    void resetAll() {
       	receiveIndex = -1;
       	commandLength = -1;
    }



	void saveSettings(WProperty* property) {
		network->log()->trace(F("saveSettings"));
		byte bb1 = this->becaBits1->getByte();
		if (this->switchBackToAuto->getBoolean()) {
			bb1 &= ~BECABITS1_SWITCHBACKOFF;
		} else {
			bb1 |= BECABITS1_SWITCHBACKOFF;
		}
		this->becaBits1->setByte(bb1);
		network->getSettings()->save();
	}

	bool hasDevicesWithHassAutodiscoverSupport(byte device){
		for (unsigned int i=0; i<sizeof(devicesWithHassAutodiscoverSupport); i++){
			if (devicesWithHassAutodiscoverSupport[i]==device) return true;
		}
		return false;
	}

	bool hasDevicesWithHassAutodiscoverSupport(){
		return hasDevicesWithHassAutodiscoverSupport(getThermostatModel());
	}

	bool hasInfoPage() {
		return true;
	}

	void printInfoPage(AsyncResponseStream* page) {

		htmlTableRowTitle(page, F("MCU-Initialized:"));
		page->print((this->isMcuInitialized() ? "Yes" : "No"));
		htmlTableRowEnd(page);

		htmlTableRowTitle(page, F("MCU-ID:"));
		char * mcuid=htmlEscape(this->mcuId->c_str());
		page->print(mcuid);
		free(mcuid);
		htmlTableRowEnd(page);

		htmlTableRowTitle(page, F("Device On:"));
		page->print((deviceOn->getBoolean() ? "Device On" : "Device Off"));
		htmlTableRowEnd(page);

		htmlTableRowTitle(page, F("Current Temperature:"));
		page->print(actualTemperature->getDouble());
		htmlTableRowEnd(page);

		if (getThermostatModel() == MODEL_BHT_002_GBLW && this->floorSensor->getBoolean()){
			htmlTableRowTitle(page, F("Current Floor-Temperature:"));
			page->print(actualFloorTemperature->getDouble());
			htmlTableRowEnd(page);
		}

		htmlTableRowTitle(page, F("Target Temperature:"));
		page->print(targetTemperature->getDouble());
		htmlTableRowEnd(page);

		htmlTableRowTitle(page, F("Current Mode:"));
		page->print(mode->c_str());
		htmlTableRowEnd(page);

		htmlTableRowTitle(page, F("Schedules Mode:"));
		page->print(schedulesMode->c_str());
		htmlTableRowEnd(page);

		htmlTableRowTitle(page, F("Eco Mode:"));
		page->print((ecoMode->getBoolean() ? "Eco On" : "Eco Off"));
		htmlTableRowEnd(page);

		htmlTableRowTitle(page, F("Hold State:"));
		page->print(holdState->c_str());
		htmlTableRowEnd(page);

		if (getThermostatModel() == MODEL_BAC_002_ALW){
			htmlTableRowTitle(page, F("BAC-System Mode:"));
			page->print(systemMode->c_str());
			htmlTableRowEnd(page);

			htmlTableRowTitle(page, F("Fan Mode:"));
			page->print(fanMode->c_str());
			htmlTableRowEnd(page);
		}

		htmlTableRowTitle(page, F("Current Action:"));
		page->print(action->c_str());
		htmlTableRowEnd(page);

		if ((isSupportingHeatingRelay()) || (isSupportingCoolingRelay())) {
			htmlTableRowTitle(page, F("Current State:"));
			page->print(state->c_str());
			htmlTableRowEnd(page);
		}


		htmlTableRowTitle(page, F("Last Heartbeat:"));
		if (lastHeartBeat>0){
			page->print((millis() - lastHeartBeat) / 1000);
			page->print(" seconds ago");
		} else {
			page->print("no pulse");
		}
		htmlTableRowEnd(page);

		htmlTableRowTitle(page, F("Last Time Request:"));
		if (lastTimeRequested>0){
			page->print((millis() - lastTimeRequested) / 1000);
			page->print(" seconds ago");
		} else {
			page->print("never requested");
		}
		htmlTableRowEnd(page);

		htmlTableRowTitle(page, F("Last Time Sent:"));
		if (lastTimeSent>0){
			page->print((millis() - lastTimeSent) / 1000);
			page->print(" seconds ago");
		} else {
			page->print("never requested");
		}
		htmlTableRowEnd(page);

		htmlTableRowTitle(page, F("Keypad Lock:"));
		page->print(locked->getBoolean() ? F("Locked") : F("Unlocked"));
		htmlTableRowEnd(page);

		htmlTableRowTitle(page, F("Switch Back to Auto:"));
		page->print(switchBackToAuto->getBoolean() ? F("Enabled") : F("Disabled"));
		htmlTableRowEnd(page);

		htmlTableRowTitle(page, F("MQTT Status:"));
		if (!network->isSupportingMqtt()) {
			page->print(F("Disabled"));
		} else {
			page->print(network->isMqttConnected() ? F("Connected") : F("Disconnected"));
		}
		htmlTableRowEnd(page);

		htmlTableRowTitle(page, F("MQTT Base Topic:"));
		page->print(network->isSupportingMqtt() ? network->getMqttTopic() : "-");
		htmlTableRowEnd(page);
	}
};


#endif
