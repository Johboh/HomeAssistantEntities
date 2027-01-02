// Copyright (c) Johan Böhlin
// SPDX-License-Identifier: MIT

#ifndef __HA_ENTITY_MOISTURE_DETECTED_H__
#define __HA_ENTITY_MOISTURE_DETECTED_H__

#include "HaDeviceClasses.h"
#include "HaEntityBinarySensor.h"
#include <HaBridge.h>
#include <HaEntity.h>
#include <cstdint>
#include <optional>
#include <string>

/**
 * @brief Represents a Moisture detection MQTT Binary Sensor (`binary_sensor.mqtt` with `device_class: "moisture"`).
 *
 * This is the binary sensor version, reporting whether moisture is detected (wet, `true` -> `"ON"`) or not (dry,
 * `false` -> `"OFF"`), such as a water leak sensor. For the sensor version, reporting the moisture level in `%`, see
 * `HaEntityMoisture`.
 * See https://www.home-assistant.io/integrations/binary_sensor.mqtt/
 *
 * @par Example
 * @code
 * HaEntityMoistureDetected leak(ha_bridge, "Water Leak");
 *
 * // Once MQTT is connected:
 * leak.publishConfiguration();
 * leak.update(false); // Dry
 * @endcode
 */
class HaEntityMoistureDetected : public HaEntity {
public:
  struct Configuration {
    /**
     * @brief In Home Assistant, trigger state events even if the sensor's state has not changed.
     */
    bool force_update = false;

    /**
     * @brief Optional custom icon (e.g. `"mdi:water-alert"`).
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
     * @brief Number of seconds after turning on before Home Assistant automatically resets the binary sensor back to
     * off (useful for moisture detectors that only emit `"ON"` events).
     */
    std::optional<uint32_t> off_delay = std::nullopt;

    /**
     * @brief Defines whether the entity should be enabled when first added to Home Assistant. Defaults to `true` in
     * Home Assistant when omitted.
     */
    std::optional<bool> enabled_by_default = std::nullopt;
  };

  inline static Configuration _default = {.force_update = false,
                                          .icon = std::nullopt,
                                          .entity_category = std::nullopt,
                                          .expire_after = std::nullopt,
                                          .off_delay = std::nullopt,
                                          .enabled_by_default = std::nullopt};

  /**
   * @brief Construct a new HaEntityMoistureDetected object.
   *
   * @param ha_bridge Bridge for MQTT and Home Assistant.
   * @param name Human-readable name used for the entity in Home Assistant. If a device is set on `ha_bridge`, the
   * friendly name displayed in the UI is the device name plus this name (e.g. device `"Kitchen"` + name `"Moisture"` ->
   * `"Kitchen Moisture"`). Can be empty if a device is set and this is the main (or only) entity of the device. See
   * https://developers.home-assistant.io/docs/core/entity/#entity-naming for details.
   * @param child_object_id Optional machine-readable child identifier (`[a-zA-Z0-9_-]`) in case there are several
   * moisture detection sensors on the same node ID. Pass `std::nullopt` or `""` when not needed.
   * @param configuration Configuration for this moisture detection sensor.
   */
  HaEntityMoistureDetected(HaBridge &ha_bridge, std::string name,
                           std::optional<std::string> child_object_id = std::nullopt,
                           Configuration configuration = _default)
      : _ha_entity_binary_sensor(ha_bridge, name, child_object_id,
                                 HaEntityBinarySensor::Configuration{
                                     .device_class = homeassistantentities::BinarySensor::Moisture{},
                                     .icon = configuration.icon,
                                     .force_update = configuration.force_update,
                                     .entity_category = configuration.entity_category,
                                     .expire_after = configuration.expire_after,
                                     .off_delay = configuration.off_delay,
                                     .enabled_by_default = configuration.enabled_by_default,
                                 }) {}

public:
  void publishConfiguration() override { _ha_entity_binary_sensor.publishConfiguration(); }
  void unpublishConfiguration() override { _ha_entity_binary_sensor.unpublishConfiguration(); }
  void republishState() override { _ha_entity_binary_sensor.republishState(); }

  /**
   * @brief Publish the moisture detection state regardless of whether the value has changed. Also see `update()`.
   *
   * @param detected `true` if moisture is detected (wet, `"ON"`), `false` if not (dry, `"OFF"`).
   */
  void publish(bool detected) { _ha_entity_binary_sensor.publish(detected); }

  /**
   * @brief Publish the moisture detection state only if the value has changed. Also see `publish()`.
   *
   * @param detected `true` if moisture is detected (wet, `"ON"`), `false` if not (dry, `"OFF"`).
   */
  void update(bool detected) { _ha_entity_binary_sensor.update(detected); }

protected:
  bool buildComponentConfiguration(ComponentConfig &out) override {
    return buildChildComponentConfiguration(_ha_entity_binary_sensor, out);
  }

private:
  HaEntityBinarySensor _ha_entity_binary_sensor;
};

#endif // __HA_ENTITY_MOISTURE_DETECTED_H__
