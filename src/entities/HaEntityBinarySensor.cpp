// Copyright (c) Johan Böhlin
// SPDX-License-Identifier: MIT

#include "HaEntityBinarySensor.h"
#include <HaUtilities.h>
#include <IJson.h>

using namespace homeassistantentities;

namespace {
const char COMPONENT[] = "binary_sensor";
} // namespace

HaEntityBinarySensor::HaEntityBinarySensor(HaBridge &ha_bridge, std::string name,
                                           std::optional<std::string> child_object_id,
                                           const Configuration &configuration)
    : _name(trim(name)), _ha_bridge(ha_bridge), _object_id(configuration.device_class.objectId()),
      _child_object_id(trim(child_object_id.value_or(""))), _device_class(configuration.device_class.deviceClass()),
      _icon(configuration.icon), _expire_after(configuration.expire_after), _off_delay(configuration.off_delay),
      _enabled_by_default(configuration.enabled_by_default), _with_attributes(configuration.with_attributes),
      _force_update(configuration.force_update) {
  if (configuration.entity_category) {
    auto entity_category = trim(*configuration.entity_category);
    if (!entity_category.empty()) {
      _entity_category = entity_category;
    }
  }
}

bool HaEntityBinarySensor::buildComponentConfiguration(ComponentConfig &out) {
  out.component = COMPONENT;
  out.object_id = _object_id;
  out.child_object_id = _child_object_id;
  out.bridge = &_ha_bridge;

  auto &doc = out.doc;
  if (!_name.empty()) {
    doc["name"] = _name;
  } else {
    doc["name"] = nullptr;
  }

  if (_device_class) {
    doc["device_class"] = *_device_class;
  }
  if (_icon) {
    doc["icon"] = *_icon;
  }
  if (_entity_category) {
    doc["entity_category"] = *_entity_category;
  }
  if (_expire_after) {
    doc["expire_after"] = *_expire_after;
  }
  if (_off_delay) {
    doc["off_delay"] = *_off_delay;
  }
  if (_enabled_by_default) {
    doc["enabled_by_default"] = *_enabled_by_default;
  }
  doc["force_update"] = _force_update;

  doc["state_topic"] = _ha_bridge.getTopic(HaBridge::TopicType::State, COMPONENT, _object_id, _child_object_id);

  if (_with_attributes) {
    doc["json_attributes_topic"] =
        _ha_bridge.getTopic(HaBridge::TopicType::Attributes, COMPONENT, _object_id, _child_object_id);
  }

  return true;
}

void HaEntityBinarySensor::publishConfiguration() {
  ComponentConfig cfg;
  if (buildComponentConfiguration(cfg)) {
    _ha_bridge.publishConfiguration(cfg.component, cfg.object_id, cfg.child_object_id, cfg.doc);
  }
}

void HaEntityBinarySensor::unpublishConfiguration() {
  _ha_bridge.unpublishConfiguration(COMPONENT, _object_id, _child_object_id);
}

void HaEntityBinarySensor::republishState() {
  if (_on) {
    publish(*_on);
  }
  if (_attributes) {
    publishAttributes(*_attributes);
  }
}

void HaEntityBinarySensor::publish(bool on, const Attributes::Map &attributes) {
  _ha_bridge.publishMessage(_ha_bridge.getTopic(HaBridge::TopicType::State, COMPONENT, _object_id, _child_object_id),
                            on ? "ON" : "OFF");
  _on = on;

  if (!attributes.empty()) {
    publishAttributes(attributes);
  }
}

void HaEntityBinarySensor::publishAttributes(const Attributes::Map &attributes) {
  if (!_with_attributes) {
    return;
  }

  IJsonDocument doc;
  if (Attributes::toJson(doc, attributes)) {
    _attributes = attributes;
    auto message = toJsonString(doc);
    _ha_bridge.publishMessage(
        _ha_bridge.getTopic(HaBridge::TopicType::Attributes, COMPONENT, _object_id, _child_object_id), message);
  }
}

void HaEntityBinarySensor::update(bool on, const Attributes::Map &attributes) {
  if (!_on || *_on != on) {
    publish(on);
  }

  if (!attributes.empty()) {
    updateAttributes(attributes);
  }
}

void HaEntityBinarySensor::updateAttributes(const Attributes::Map &attributes) {
  if (!_attributes || *_attributes != attributes) {
    publishAttributes(attributes);
  }
}
