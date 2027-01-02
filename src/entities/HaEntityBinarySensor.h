// Copyright (c) Johan Böhlin
// SPDX-License-Identifier: MIT

#ifndef __HA_ENTITY_BINARY_SENSOR_H__
#define __HA_ENTITY_BINARY_SENSOR_H__

#include "AttributeVariants.h"
#include "HaDeviceClasses.h"
#include <HaBridge.h>
#include <HaEntity.h>
#include <cstdint>
#include <optional>
#include <string>

/**
 * @brief Generic composable MQTT binary sensor (`binary_sensor.mqtt`).
 *
 * Prefer using one of the dedicated typed wrappers (such as `HaEntityDoor`, `HaEntityMotion`, `HaEntitySound`, etc.)
 * when available, or instantiate `HaEntityBinarySensor` directly with any `BinarySensor::*` device class from
 * `HaDeviceClasses.h`. For numeric or text values, see `HaEntitySensor`.
 * See https://www.home-assistant.io/integrations/binary_sensor.mqtt/
 *
 * @par Example
 * @code
 * HaEntityBinarySensor window(ha_bridge, "Window", std::nullopt, {
 *     .device_class = homeassistantentities::BinarySensor::Window{},
 * });
 *
 * // Once MQTT is connected:
 * window.publishConfiguration();
 * window.update(true); // Open. Publishes only when the state changes; use publish() to force
 * @endcode
 */
class HaEntityBinarySensor : public HaEntity {
public:
  struct Configuration {
    /**
     * @brief The device class to use (one of the `BinarySensor::*` classes in `HaDeviceClasses.h`).
     */
    const homeassistantentities::BinarySensorDeviceClass &device_class;

    /**
     * @brief If `true`, set up a JSON attributes topic (`json_attributes_topic`) so attributes can be published along
     * with the state or via `publishAttributes()` / `updateAttributes()`.
     */
    bool with_attributes = false;

    /**
     * @brief Optional custom icon (e.g. `"mdi:window-open"`). When omitted, Home Assistant selects a default icon based
     * on `device_class`.
     */
    std::optional<std::string> icon = std::nullopt;

    /**
     * @brief In Home Assistant, trigger state events even if the sensor's state has not changed. Useful for triggering
     * automations on every incoming state message.
     */
    bool force_update = false;

    /**
     * @brief Optional entity category (`"config"` or `"diagnostic"`).
     */
    std::optional<std::string> entity_category = std::nullopt;

    /**
     * @brief Optional number of seconds after which the sensor's state expires if not updated (becomes `"unavailable"`
     * in Home Assistant).
     */
    std::optional<uint32_t> expire_after = std::nullopt;

    /**
     * @brief Number of seconds after turning on before Home Assistant automatically resets the binary sensor state back
     * to off (useful for PIR motion sensors that only send `"ON"` events).
     */
    std::optional<uint32_t> off_delay = std::nullopt;

    /**
     * @brief Defines whether the entity should be enabled when first added to Home Assistant. Defaults to `true` in
     * Home Assistant when omitted.
     */
    std::optional<bool> enabled_by_default = std::nullopt;
  };

  /**
   * @brief Construct a new HaEntityBinarySensor object.
   *
   * @param ha_bridge Bridge for MQTT and Home Assistant.
   * @param name Human-readable name used for the entity in Home Assistant. If a device is set on `ha_bridge`, the
   * friendly name displayed in the UI is the device name plus this name (e.g. device `"Bathroom"` + name `"Window"` ->
   * `"Bathroom Window"`). Can be empty if a device is set and this is the main (or only) entity of the device. See
   * https://developers.home-assistant.io/docs/core/entity/#entity-naming for details.
   * @param child_object_id Optional machine-readable child identifier (`[a-zA-Z0-9_-]`) to distinguish multiple binary
   * sensors of the same type on the same node. For example, for node `"door"` and `BinarySensor::Door` (`"door"`), the
   * default discovery topic is `"homeassistant/binary_sensor/door/door/config"`; setting `child_object_id` to `"upper"`
   * yields `"homeassistant/binary_sensor/door/door_upper/config"` and state topic
   * `"door/binary_sensor/door/upper/state"`. Pass `std::nullopt` or `""` when not needed.
   * @param configuration Configuration for this binary sensor.
   */
  HaEntityBinarySensor(HaBridge &ha_bridge, std::string name, std::optional<std::string> child_object_id,
                       const Configuration &configuration);

public:
  void publishConfiguration() override;
  void unpublishConfiguration() override;
  void republishState() override;

  /**
   * @brief Publish the state regardless of whether it has changed. Also see `update()`.
   *
   * @param on State to publish (`true` -> `"ON"`, `false` -> `"OFF"`). See the `BinarySensor::*` device class for what
   * on and off mean.
   * @param attributes Optional JSON attributes to publish with the state (`Configuration::with_attributes` must be
   * `true`).
   */
  void publish(bool on, const Attributes::Map &attributes = {});

  /**
   * @brief Publish the state only if it (or attributes) has changed. Also see `publish()`.
   *
   * @param on State to publish (`true` -> `"ON"`, `false` -> `"OFF"`). See the `BinarySensor::*` device class for what
   * on and off mean.
   * @param attributes Optional JSON attributes to publish with the state (`Configuration::with_attributes` must be
   * `true`).
   */
  void update(bool on, const Attributes::Map &attributes = {});

  // Pointers convert to `true`, so publish("OFF") would otherwise publish "ON".
  template <typename T> void publish(T *, const Attributes::Map & = {}) = delete;
  template <typename T> void update(T *, const Attributes::Map & = {}) = delete;

  /**
   * @brief Publish JSON attributes only (`Configuration::with_attributes` must be `true`), regardless of whether they
   * have changed. Also see `updateAttributes()`.
   *
   * @param attributes Attributes map to publish.
   */
  void publishAttributes(const Attributes::Map &attributes);

  /**
   * @brief Publish JSON attributes only if they have changed (`Configuration::with_attributes` must be `true`). Also
   * see `publishAttributes()`.
   *
   * @param attributes Attributes map to publish.
   */
  void updateAttributes(const Attributes::Map &attributes);

protected:
  bool buildComponentConfiguration(ComponentConfig &out) override;

private:
  std::string _name;
  HaBridge &_ha_bridge;
  std::string _object_id;
  std::string _child_object_id;
  std::optional<std::string> _device_class;
  std::optional<std::string> _icon;
  std::optional<std::string> _entity_category;
  std::optional<uint32_t> _expire_after;
  std::optional<uint32_t> _off_delay;
  std::optional<bool> _enabled_by_default;
  bool _with_attributes;
  bool _force_update;

private:
  std::optional<bool> _on;
  std::optional<Attributes::Map> _attributes;
};

#endif // __HA_ENTITY_BINARY_SENSOR_H__
