// Copyright (c) Johan Böhlin
// SPDX-License-Identifier: MIT

#include "credentials.h"
#include <HaBridge.h>
#include <HaDeviceInformation.h>
#include <MQTTRemote.h>
#include <driver/gpio.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <functional>
#include <nlohmann/json.hpp>

#include <entities/HaEntityActuator.h>
#include <entities/HaEntityAlarmControlPanel.h>
#include <entities/HaEntityAtmosphericPressure.h>
#include <entities/HaEntityBattery.h>
#include <entities/HaEntityBinarySensor.h>
#include <entities/HaEntityBoolean.h>
#include <entities/HaEntityBrightness.h>
#include <entities/HaEntityButton.h>
#include <entities/HaEntityCamera.h>
#include <entities/HaEntityCarbonDioxide.h>
#include <entities/HaEntityCarbonMonoxide.h>
#include <entities/HaEntityClimate.h>
#include <entities/HaEntityCover.h>
#include <entities/HaEntityCurrent.h>
#include <entities/HaEntityDate.h>
#include <entities/HaEntityDateTime.h>
#include <entities/HaEntityDeviceTracker.h>
#include <entities/HaEntityDeviceTrigger.h>
#include <entities/HaEntityDistance.h>
#include <entities/HaEntityDoor.h>
#include <entities/HaEntityEnergy.h>
#include <entities/HaEntityEvent.h>
#include <entities/HaEntityFan.h>
#include <entities/HaEntityHumidifier.h>
#include <entities/HaEntityHumidity.h>
#include <entities/HaEntityIlluminance.h>
#include <entities/HaEntityImage.h>
#include <entities/HaEntityInfrared.h>
#include <entities/HaEntityJson.h>
#include <entities/HaEntityLawnMower.h>
#include <entities/HaEntityLight.h>
#include <entities/HaEntityLock.h>
#include <entities/HaEntityMoisture.h>
#include <entities/HaEntityMoistureDetected.h>
#include <entities/HaEntityMotion.h>
#include <entities/HaEntityNotify.h>
#include <entities/HaEntityNumber.h>
#include <entities/HaEntityParticulateMatter.h>
#include <entities/HaEntityPower.h>
#include <entities/HaEntityScene.h>
#include <entities/HaEntitySelect.h>
#include <entities/HaEntitySensor.h>
#include <entities/HaEntitySignalStrength.h>
#include <entities/HaEntitySiren.h>
#include <entities/HaEntitySound.h>
#include <entities/HaEntityString.h>
#include <entities/HaEntitySwitch.h>
#include <entities/HaEntityTag.h>
#include <entities/HaEntityTemperature.h>
#include <entities/HaEntityText.h>
#include <entities/HaEntityTime.h>
#include <entities/HaEntityTimestamp.h>
#include <entities/HaEntityUnitConcentration.h>
#include <entities/HaEntityUpdate.h>
#include <entities/HaEntityVacuum.h>
#include <entities/HaEntityValve.h>
#include <entities/HaEntityVolatileOrganicCompounds.h>
#include <entities/HaEntityVoltage.h>
#include <entities/HaEntityWaterHeater.h>
#include <entities/HaEntityWeight.h>

#define TAG "example"

// Information about this device.
// All these keys will be added to a "device" key in the Home Assistant configuration for each entity.
// We call setupJsonForThisDevice() from app_main() to populate the Json document.
nlohmann::json _json_this_device_doc;
void setupJsonForThisDevice() {
  HaDeviceInformation::populateDeviceJson(_json_this_device_doc, "Livingroom",
                                          "my_hardware_" + std::string(mqtt_client_id),
                                          {.configuration_http_port = 80, .include_serial_number = true});
}

// Setup MQTT
MQTTRemote _mqtt_remote(mqtt_client_id, mqtt_host, 1883, mqtt_username, mqtt_password,
                        {.rx_buffer_size = 256, .tx_buffer_size = 1024, .task_size = 8192, .keep_alive_s = 10});

// Create the Home Assistant bridge. This is shared across all entities.
// We only have one per device/hardware. In our example, the name of our device is "livingroom".
// See constructor of HaBridge for more documentation.
bool verbose = false;
// This is optional, only here for the sake of integration tests.
auto availability_topic = [](IMQTTRemote &remote) { return remote.clientId() + "/my_custom_status_path"; };
// This is optional, only here for the sake of integration tests.
auto unique_id = [](IMQTTRemote &remote, std::string &node_id) {
  return remote.clientId() + "_custom_extras_" + node_id;
};
HaBridge ha_bridge(_mqtt_remote, "livingroom", _json_this_device_doc, verbose, availability_topic, unique_id);

// All entities.
homeassistantentities::Switch::Outlet _outlet_class;
HaEntityActuator _ha_entity_actuator(ha_bridge, "actuator outlet", "desk",
                                     HaEntityActuator::Configuration{
                                         .device_class = _outlet_class,
                                         .with_attributes = true,
                                     });
HaEntityAtmosphericPressure _ha_entity_atm(ha_bridge, "pressure", std::nullopt,
                                           HaEntityAtmosphericPressure::Configuration{.force_update = false});
HaEntityBattery _ha_entity_battery(ha_bridge, "battery", std::nullopt,
                                   {.with_attributes = true, .force_update = false});
homeassistantentities::BinarySensor::Window _window;
HaEntityBinarySensor _ha_entity_binary_sensor(ha_bridge, "window", std::nullopt,
                                              {.device_class = _window, .with_attributes = true});
HaEntityBoolean _ha_entity_bool(ha_bridge, "bool", std::nullopt, {.with_attributes = true, .force_update = false});
HaEntityBrightness _ha_entity_bright(ha_bridge, "brightness", std::nullopt, {.force_update = false});
HaEntityButton _ha_entity_button(ha_bridge, "button", "", {.device_class = homeassistantentities::Button::Identify{}});
HaEntityCarbonDioxide _ha_entity_carbon_dioxide(ha_bridge, "Carbon dioxide");
HaEntityCarbonMonoxide _ha_entity_carbon_monoxide(ha_bridge, "Carbon monoxide");
HaEntityCover _ha_entity_cover(ha_bridge, "cover", "left_window",
                               {.device_class = homeassistantentities::Cover::Shade{}, .with_tilt = true});
HaEntityCurrent _ha_entity_current(ha_bridge, "current", std::nullopt,
                                   {.unit = HaEntityCurrent::Unit::mA, .force_update = false});
HaEntityDeviceTrigger _ha_entity_device_trigger(ha_bridge, "device_trigger",
                                                {.type = "button_short_press", .subtype = "button_1"});
HaEntityDistance _ha_entity_distance(ha_bridge, "distance", std::nullopt, {.unit = HaEntityDistance::Unit::cm});
HaEntityDoor _ha_entity_door(ha_bridge, "door", "");
HaEntityEnergy _ha_entity_energy(ha_bridge, "energy");
HaEntityEvent _ha_entity_event(ha_bridge, "event", "party",
                               {.event_types = {"button_press"}, .device_class = HaEntityEvent::DeviceClass::Button});
HaEntityFan _ha_entity_fan(ha_bridge, "fan", "ceiling",
                           {.with_direction = true,
                            .with_oscillation = true,
                            .with_speed = true,
                            .speed_range_min = 1,
                            .speed_range_max = 100,
                            .presets = {"eco", "boost"},
                            .retain = false});
HaEntityHumidity _ha_entity_humidity(ha_bridge, "humidity", std::nullopt, {.force_update = false});
HaEntityIlluminance _ha_entity_illuminance(ha_bridge, "illuminance");
HaEntityJson _ha_entity_json(ha_bridge, "json", std::nullopt, {.force_update = false});
HaEntityLight _ha_entity_light(ha_bridge, "light", "roof",
                               {.with_brightness = true,
                                .with_color_temperature = HaEntityLight::Configuration::ColorTemperature::Kelvin,
                                .with_rgb_color = true,
                                .effects = {"colorloop"},
                                .retain = false});
HaEntityLock _ha_entity_lock(ha_bridge, "lock", std::nullopt, {.with_open = true});
HaEntityMoisture _ha_entity_moisture(ha_bridge, "moisture");
HaEntityMoistureDetected _ha_entity_moisture_detected(ha_bridge, "moisture detected");
HaEntityMotion _ha_entity_motion(ha_bridge, "motion");
HaEntityNumber _ha_entity_number(
    ha_bridge, "number", "danceability",
    {.min_value = 0, .max_value = 100, .step = 0.1f, .unit = "ms", .device_class = "duration", .retain = false});
HaEntityParticulateMatter _ha_entity_particulate_matter(ha_bridge, "Particulate matter", std::nullopt,
                                                        {.size = HaEntityParticulateMatter::Size::pm25});
HaEntityPower _ha_entity_power(ha_bridge, "power", std::nullopt,
                               {.unit = HaEntityPower::Unit::W, .force_update = false});
HaEntitySelect _ha_entity_select(ha_bridge, "select", "playlist", {.options = {"option1", "option2"}, .retain = false});
HaEntitySound _ha_entity_sound(ha_bridge, "sound", "");
homeassistantentities::Sensor::Precipitation _precipitation;
HaEntitySensor _ha_entity_sensor(ha_bridge, "sensor", std::nullopt,
                                 HaEntitySensor::Configuration{
                                     .device_class = _precipitation,
                                     .unit_of_measurement = homeassistantentities::Sensor::Precipitation::Unit::mm,
                                     .with_attributes = false,
                                     .force_update = false});
HaEntityString _ha_entity_string(ha_bridge, "string", std::nullopt, {.with_attributes = true, .force_update = false});
HaEntitySwitch _ha_entity_switch(ha_bridge, "switch", "party", {.retain = false});
HaEntityTemperature _ha_entity_temperature(ha_bridge, "temperature", std::nullopt,
                                           {.unit = HaEntityTemperature::Unit::C, .force_update = false});
HaEntityText _ha_entity_text(
    ha_bridge, "text", "billboard",
    {.min_text_length = 0, .max_text_length = 255, .with_state_topic = true, .is_password = false, .retain = false});
HaEntityTimestamp _ha_entity_timestamp(ha_bridge, "timestamp", std::nullopt,
                                       {.with_attributes = false, .force_update = false});
HaEntityUnitConcentration _ha_entity_unit_concentration(ha_bridge, "concentration", std::nullopt,
                                                        {.unit = HaEntityUnitConcentration::Unit::mL});
HaEntityUpdate _ha_entity_update(ha_bridge, "firmware");
HaEntityValve _ha_entity_valve(ha_bridge, "water valve", "main",
                               {.device_class = homeassistantentities::Valve::Water{}, .reports_position = true});
HaEntityVolatileOrganicCompounds _ha_entity_volatile_organic_compounds(
    ha_bridge, "volatile organic compounds", std::nullopt,
    {.unit = HaEntityVolatileOrganicCompounds::Unit::Concentration, .force_update = false});
HaEntityVoltage _ha_entity_voltage(ha_bridge, "voltage", std::nullopt,
                                   {.unit = HaEntityVoltage::Unit::mV, .force_update = false});
HaEntityWeight _ha_entity_weight(ha_bridge, "weight", std::nullopt,
                                 {.unit = HaEntityWeight::Unit::kg, .force_update = false});
HaEntitySignalStrength _ha_entity_signal_strength(ha_bridge, "signal_strength", std::nullopt,
                                                  {.unit = HaEntitySignalStrength::Unit::dBm, .force_update = false});
HaEntityAlarmControlPanel _ha_entity_alarm(ha_bridge, "alarm");
HaEntityCamera _ha_entity_camera(ha_bridge, "camera");
HaEntityClimate _ha_entity_climate(ha_bridge, "climate");
HaEntityDate _ha_entity_date(ha_bridge, "date");
HaEntityDateTime _ha_entity_datetime(ha_bridge, "datetime");
HaEntityDeviceTracker _ha_entity_tracker(ha_bridge, "tracker");
HaEntityHumidifier _ha_entity_humidifier(ha_bridge, "humidifier");
HaEntityImage _ha_entity_image(ha_bridge, "image");
HaEntityInfrared _ha_entity_infrared(ha_bridge, "infrared");
HaEntityLawnMower _ha_entity_mower(ha_bridge, "lawn_mower");
HaEntityNotify _ha_entity_notify(ha_bridge, "notify");
HaEntityScene _ha_entity_scene(ha_bridge, "scene");
HaEntitySiren _ha_entity_siren(ha_bridge, "siren");
HaEntityTag _ha_entity_tag(ha_bridge, "tag");
HaEntityTime _ha_entity_time(ha_bridge, "time");
HaEntityVacuum _ha_entity_vacuum(ha_bridge, "vacuum");
HaEntityWaterHeater _ha_entity_water_heater(ha_bridge, "water_heater");

void haStateTask(void *pvParameters) {
  nlohmann::json jsn;
  jsn["hello"] = "world";

  while (1) {
    _ha_entity_actuator.publish("ON", {{"load_w", 42}});
    _ha_entity_atm.publish(1001.5);
    _ha_entity_battery.publish(87.0, {{"battery_type", "CR2032"}});
    _ha_entity_binary_sensor.publish(true, {{"attr1", "value1"}});
    _ha_entity_bool.publish(true);
    _ha_entity_bool.publishAttributes({{"attr1", "value1"}, {"attr2", "value2"}});
    _ha_entity_bright.publish(55.0);
    _ha_entity_carbon_dioxide.publish(55.0);
    _ha_entity_carbon_monoxide.publish(1.2);
    _ha_entity_cover.publish(HaEntityCover::State::Opening, 50);
    _ha_entity_cover.publishTilt(30);
    _ha_entity_current.publish(10);
    _ha_entity_device_trigger.publish();
    _ha_entity_distance.publish(120.5);
    _ha_entity_door.publish(true);
    _ha_entity_energy.publish(12.34);
    _ha_entity_event.publish("button_press", {{"attr1", "value1"}, {"attr2", "value2"}});
    _ha_entity_fan.publish(true);
    _ha_entity_fan.publishSpeed(50);
    _ha_entity_fan.publishPreset("eco");
    _ha_entity_fan.publishDirection("forward");
    _ha_entity_fan.publishOscillation(true);
    _ha_entity_humidity.publish(55.0);
    _ha_entity_illuminance.publish(350.0);
    _ha_entity_json.publish(jsn);
    _ha_entity_light.publish(true);
    _ha_entity_light.publishBrightness(255);
    _ha_entity_light.publishColorTemperature(3000);
    _ha_entity_light.publishEffect("colorloop");
    _ha_entity_light.publishRgb(255, 255, 255);
    _ha_entity_lock.publish(true);
    _ha_entity_moisture.publish(41.5);
    _ha_entity_moisture_detected.publish(true);
    _ha_entity_motion.publish(true);
    _ha_entity_number.publish(55.0f);
    _ha_entity_particulate_matter.publish(55.0);
    _ha_entity_power.publish(10);
    _ha_entity_select.publish("option1");
    _ha_entity_sensor.publish(55.0);
    _ha_entity_sound.publish(true);
    _ha_entity_string.publish("string", {{"attr1", "value1"}, {"attr2", "value2"}});
    _ha_entity_switch.publish(true);
    _ha_entity_temperature.publish(55.0);
    _ha_entity_text.publish("text");
    _ha_entity_timestamp.publish("2025-05-06T15:43:00Z");
    _ha_entity_unit_concentration.publish(55.0);
    _ha_entity_update.publish({.installed_version = "1.0.0", .latest_version = "1.1.0", .title = "Livingroom FW"});
    _ha_entity_valve.publish(HaEntityValve::State::Opening, 60);
    _ha_entity_volatile_organic_compounds.publish(55.0);
    _ha_entity_voltage.publish(55.0);
    _ha_entity_weight.publish(55.0);
    _ha_entity_signal_strength.publish(-67);
    _ha_entity_alarm.publish(HaEntityAlarmControlPanel::State::Disarmed);
    const uint8_t dummy_cam_img[] = {0xFF, 0xD8, 0xFF, 0xD9};
    _ha_entity_camera.publishImage(dummy_cam_img, sizeof(dummy_cam_img));
    _ha_entity_climate.publishMode(HaEntityClimate::Mode::Heat);
    _ha_entity_climate.publishCurrentTemperature(21.5);
    _ha_entity_climate.publishTargetTemperature(22.0);
    _ha_entity_climate.publishAction(HaEntityClimate::Action::Heating);
    _ha_entity_date.publish("2026-11-07");
    _ha_entity_datetime.publish("2026-11-07T12:00:00");
    _ha_entity_tracker.publishLocation(59.3293, 18.0686, 10.0, 95);
    _ha_entity_humidifier.publish(true);
    _ha_entity_humidifier.publishCurrentHumidity(45);
    _ha_entity_humidifier.publishTargetHumidity(50);
    _ha_entity_humidifier.publishAction(HaEntityHumidifier::Action::Humidifying);
    _ha_entity_image.publishUrl("https://placehold.co/600x400.png");
    _ha_entity_infrared.publish("{\"protocol\":\"NEC\",\"address\":0x00,\"command\":0x10}");
    _ha_entity_mower.publish(HaEntityLawnMower::Activity::Mowing);
    _ha_entity_siren.publish(false);
    _ha_entity_tag.publishTag("TAG_A1B2C3D4");
    _ha_entity_time.publish("12:30:00");
    _ha_entity_vacuum.publish(HaEntityVacuum::State::Docked);
    _ha_entity_vacuum.publishBattery(100);
    _ha_entity_water_heater.publishCurrentTemperature(55.0);
    _ha_entity_water_heater.publishTargetTemperature(60.0);
    _ha_entity_water_heater.publishMode("eco");
    vTaskDelay(10000 / portTICK_PERIOD_MS);
  }
}

extern "C" {
void app_main();
}

void publishAllConfigurations() {
  _ha_entity_actuator.publishConfiguration();
  _ha_entity_atm.publishConfiguration();
  _ha_entity_battery.publishConfiguration();
  _ha_entity_binary_sensor.publishConfiguration();
  _ha_entity_bool.publishConfiguration();
  _ha_entity_bright.publishConfiguration();
  _ha_entity_button.publishConfiguration();
  _ha_entity_carbon_dioxide.publishConfiguration();
  _ha_entity_carbon_monoxide.publishConfiguration();
  _ha_entity_cover.publishConfiguration();
  _ha_entity_current.publishConfiguration();
  _ha_entity_device_trigger.publishConfiguration();
  _ha_entity_distance.publishConfiguration();
  _ha_entity_door.publishConfiguration();
  _ha_entity_energy.publishConfiguration();
  _ha_entity_event.publishConfiguration();
  _ha_entity_fan.publishConfiguration();
  _ha_entity_humidity.publishConfiguration();
  _ha_entity_illuminance.publishConfiguration();
  _ha_entity_json.publishConfiguration();
  _ha_entity_light.publishConfiguration();
  _ha_entity_lock.publishConfiguration();
  _ha_entity_moisture.publishConfiguration();
  _ha_entity_moisture_detected.publishConfiguration();
  _ha_entity_motion.publishConfiguration();
  _ha_entity_number.publishConfiguration();
  _ha_entity_particulate_matter.publishConfiguration();
  _ha_entity_power.publishConfiguration();
  _ha_entity_select.publishConfiguration();
  _ha_entity_sensor.publishConfiguration();
  _ha_entity_sound.publishConfiguration();
  _ha_entity_string.publishConfiguration();
  _ha_entity_switch.publishConfiguration();
  _ha_entity_temperature.publishConfiguration();
  _ha_entity_text.publishConfiguration();
  _ha_entity_timestamp.publishConfiguration();
  _ha_entity_unit_concentration.publishConfiguration();
  _ha_entity_update.publishConfiguration();
  _ha_entity_valve.publishConfiguration();
  _ha_entity_volatile_organic_compounds.publishConfiguration();
  _ha_entity_voltage.publishConfiguration();
  _ha_entity_weight.publishConfiguration();
  _ha_entity_signal_strength.publishConfiguration();
  _ha_entity_alarm.publishConfiguration();
  _ha_entity_camera.publishConfiguration();
  _ha_entity_climate.publishConfiguration();
  _ha_entity_date.publishConfiguration();
  _ha_entity_datetime.publishConfiguration();
  _ha_entity_tracker.publishConfiguration();
  _ha_entity_humidifier.publishConfiguration();
  _ha_entity_image.publishConfiguration();
  _ha_entity_infrared.publishConfiguration();
  _ha_entity_mower.publishConfiguration();
  _ha_entity_notify.publishConfiguration();
  _ha_entity_scene.publishConfiguration();
  _ha_entity_siren.publishConfiguration();
  _ha_entity_tag.publishConfiguration();
  _ha_entity_time.publishConfiguration();
  _ha_entity_vacuum.publishConfiguration();
  _ha_entity_water_heater.publishConfiguration();
}

void app_main(void) {
  setupJsonForThisDevice();
  ha_bridge.setOrigin(
      HaDeviceInformation::detectOriginInfo("AllEntitiesExample", "https://github.com/Johboh/HomeAssistantEntities"));

  // TODO (you): You need to connect to WiFi here first.
  // For a simple one line utility, see https://github.com/johboh/ConnectionHelper
  // Once connected to wifi, continue with below.

  // Connect to WIFI
  auto connected = true; // TODO (you): You need to connect to WiFi here first.
  if (connected) {
    // Connected to WIFI.

    // Register for callbacks.
    _ha_entity_actuator.onCommand([](const std::string &cmd) {});
    _ha_entity_alarm.onCommand([](HaEntityAlarmControlPanel::Command cmd, const std::string &code) {});
    _ha_entity_button.onCommand([]() {});
    _ha_entity_climate.onMode([](HaEntityClimate::Mode mode) {});
    _ha_entity_climate.onTargetTemperature([](double temp) {});
    _ha_entity_cover.onCommand([](HaEntityCover::Action action) {});
    _ha_entity_cover.onPosition([](uint8_t position) {});
    _ha_entity_cover.onTilt([](uint8_t tilt) {});
    _ha_entity_date.onCommand([](const std::string &date) {});
    _ha_entity_datetime.onCommand([](const std::string &dt) {});
    _ha_entity_fan.onCommand([](bool on) {});
    _ha_entity_fan.onSpeed([](uint32_t speed) {});
    _ha_entity_fan.onPreset([](std::string preset) {});
    _ha_entity_fan.onDirection([](std::string direction) {});
    _ha_entity_fan.onOscillation([](bool oscillation) {});
    _ha_entity_humidifier.onCommand([](bool on) {});
    _ha_entity_humidifier.onTargetHumidity([](uint8_t target) {});
    _ha_entity_infrared.onCommand([](const std::string &code) {});
    _ha_entity_light.onCommand([](bool on) {});
    _ha_entity_light.onBrightness([](uint8_t brightness) {});
    _ha_entity_light.onColorTemperature([](uint16_t color_temp) {});
    _ha_entity_light.onRgb([](HaEntityLight::RGB rgb) {});
    _ha_entity_light.onEffect([](std::string effect) {});
    _ha_entity_lock.onCommand([](HaEntityLock::Action action) {});
    _ha_entity_mower.onCommand([](HaEntityLawnMower::Action action) {});
    _ha_entity_notify.onNotify([](const std::string &message, const std::string &title) {});
    _ha_entity_number.onCommand([](float number) {});
    _ha_entity_scene.onActivate([]() {});
    _ha_entity_select.onCommand([](std::string selected) {});
    _ha_entity_siren.onCommand([](bool on) {});
    _ha_entity_text.onCommand([](std::string text) {});
    _ha_entity_time.onCommand([](const std::string &time) {});
    _ha_entity_switch.onCommand([](bool on) {});
    _ha_entity_update.onCommand([]() {});
    _ha_entity_vacuum.onCommand([](HaEntityVacuum::Command cmd) {});
    _ha_entity_valve.onCommand([](HaEntityValve::Action action) {});
    _ha_entity_valve.onPosition([](uint8_t position) {});
    _ha_entity_water_heater.onMode([](const std::string &mode) {});
    _ha_entity_water_heater.onTargetTemperature([](double temp) {});

    // Re-publish configurations if Home Assistant restarts while we stay connected to MQTT.
    ha_bridge.onHomeAssistantBirth([]() { publishAllConfigurations(); });

    // Start MQTT (also publish on initial/re-established MQTT connection since HA's birth message is not retained by
    // default).
    _mqtt_remote.start([](bool connected) {
      if (connected) {
        publishAllConfigurations();
      }
    });

    // Start task for periodically publishing state.
    xTaskCreate(haStateTask, "haStateTask", 4096, NULL, 15, NULL);

  } else {
    ESP_LOGE(TAG, "Failed to connect");
  }

  // Run forever.
  while (1) {
    vTaskDelay(500 / portTICK_PERIOD_MS);
    fflush(stdout);
  }
}
