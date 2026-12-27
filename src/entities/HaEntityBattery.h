// Copyright (c) Johan Böhlin
// SPDX-License-Identifier: MIT

#ifndef __HA_ENTITY_BATTERY_H__
#define __HA_ENTITY_BATTERY_H__

#include "AttributeVariants.h"
#include "HaDeviceClasses.h"
#include "HaEntitySensor.h"
#include <HaBridge.h>
#include <HaEntity.h>
#include <cstdint>
#include <optional>
#include <string>

/**
 * @brief Represents a Battery level percentage MQTT Sensor (`sensor.mqtt` with `device_class: "battery"`, unit `"%"`).
 *
 * Enable `Configuration::with_attributes` to also publish attributes, such as the battery type.
 * For the battery voltage, see `HaEntityVoltage`.
 * See https://www.home-assistant.io/integrations/sensor.mqtt/
 *
 * @par Example
 * @code
 * HaEntityBattery battery(ha_bridge, "Battery", std::nullopt, {
 *     .with_attributes = true,
 *     .entity_category = "diagnostic",
 *     .suggested_display_precision = 0,
 * });
 *
 * // Once MQTT is connected:
 * battery.publishConfiguration();
 * battery.publishAttributes({{"battery_type", "CR2032"}}); // Optional
 * battery.update(87.0);                                     // 87 %
 * @endcode
 */
class HaEntityBattery : public HaEntity {
public:
  struct Configuration {
    /**
     * @brief If `true`, set up a JSON attributes topic (`json_attributes_topic`) so attributes (e.g. the battery type)
     * can be published along with the battery level or separately.
     */
    bool with_attributes = false;

    /**
     * @brief In Home Assistant, trigger state events even if the sensor's state has not changed. Useful for graphing
     * repeated identical measurements or triggering automations on every incoming state message.
     */
    bool force_update = false;

    /**
     * @brief Optional custom icon (e.g. `"mdi:battery"`). When omitted, Home Assistant selects an icon based on the
     * battery level.
     */
    std::optional<std::string> icon = std::nullopt;

    /**
     * @brief Optional entity category (`"config"` or `"diagnostic"`).
     */
    std::optional<std::string> entity_category = std::nullopt;

    /**
     * @brief Optional number of seconds after which the sensor's state expires if not updated.
     */
    std::optional<uint32_t> expire_after = std::nullopt;

    /**
     * @brief Number of decimals to use in the Home Assistant frontend when displaying the value.
     */
    std::optional<uint8_t> suggested_display_precision = std::nullopt;

    /**
     * @brief Defines whether the entity should be enabled when first added to Home Assistant. Defaults to `true` in
     * Home Assistant when omitted.
     */
    std::optional<bool> enabled_by_default = std::nullopt;
  };

  inline static Configuration _default = {.with_attributes = false,
                                          .force_update = false,
                                          .icon = std::nullopt,
                                          .entity_category = std::nullopt,
                                          .expire_after = std::nullopt,
                                          .suggested_display_precision = std::nullopt,
                                          .enabled_by_default = std::nullopt};

  /**
   * @brief Construct a new HaEntityBattery object.
   *
   * @param ha_bridge Bridge for MQTT and Home Assistant.
   * @param name Human-readable name used for the entity in Home Assistant. If a device is set on `ha_bridge`, the
   * friendly name displayed in the UI is the device name plus this name (e.g. device `"Remote"` + name `"Battery"` ->
   * `"Remote Battery"`). Can be empty if a device is set and this is the main (or only) entity of the device. See
   * https://developers.home-assistant.io/docs/core/entity/#entity-naming for details.
   * @param child_object_id Optional machine-readable child identifier (`[a-zA-Z0-9_-]`) in case there are several
   * battery sensors on the same node ID. Pass `std::nullopt` or `""` when not needed.
   * @param configuration Configuration for this sensor.
   */
  HaEntityBattery(HaBridge &ha_bridge, std::string name, std::optional<std::string> child_object_id = std::nullopt,
                  Configuration configuration = _default)
      : _ha_entity_sensor(ha_bridge, name, child_object_id,
                          HaEntitySensor::Configuration{
                              .device_class = homeassistantentities::Sensor::Battery{},
                              .unit_of_measurement = homeassistantentities::Sensor::Battery::Unit::Percent,
                              .with_attributes = configuration.with_attributes,
                              .icon = configuration.icon,
                              .force_update = configuration.force_update,
                              .entity_category = configuration.entity_category,
                              .expire_after = configuration.expire_after,
                              .suggested_display_precision = configuration.suggested_display_precision,
                              .enabled_by_default = configuration.enabled_by_default,
                          }) {}

public:
  void publishConfiguration() override { _ha_entity_sensor.publishConfiguration(); }
  void unpublishConfiguration() override { _ha_entity_sensor.unpublishConfiguration(); }
  void republishState() override { _ha_entity_sensor.republishState(); }

  /**
   * @brief Publish the battery level regardless of whether the value has changed. Also see `update()`.
   *
   * @param battery Battery level in `%`.
   * @param attributes Optional JSON attributes to send with the battery level (`Configuration::with_attributes` must be
   * `true`).
   */
  void publish(double battery, const Attributes::Map &attributes = {}) {
    _ha_entity_sensor.publish(battery, attributes);
  }

  /**
   * @brief Publish the battery level only if the value (or `attributes`) has changed. Also see `publish()`.
   *
   * @param battery Battery level in `%`.
   * @param attributes Optional JSON attributes to send with the battery level (`Configuration::with_attributes` must be
   * `true`).
   */
  void update(double battery, const Attributes::Map &attributes = {}) { _ha_entity_sensor.update(battery, attributes); }

  /**
   * @brief Publish JSON attributes only (`Configuration::with_attributes` must be `true`), regardless of whether they
   * have changed. Also see `updateAttributes()`.
   *
   * @param attributes Attributes map to publish.
   */
  void publishAttributes(const Attributes::Map &attributes) { _ha_entity_sensor.publishAttributes(attributes); }

  /**
   * @brief Publish JSON attributes only if they have changed (`Configuration::with_attributes` must be `true`). Also
   * see `publishAttributes()`.
   *
   * @param attributes Attributes map to publish.
   */
  void updateAttributes(const Attributes::Map &attributes) { _ha_entity_sensor.updateAttributes(attributes); }

protected:
  bool buildComponentConfiguration(ComponentConfig &out) override {
    return buildChildComponentConfiguration(_ha_entity_sensor, out);
  }

private:
  HaEntitySensor _ha_entity_sensor;
};

#endif // __HA_ENTITY_BATTERY_H__
