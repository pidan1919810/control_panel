#pragma once
#include <Arduino.h>

// HA REST API 客户端
// 通过 HTTP 调用 Home Assistant 的 REST API 控制设备

// 初始化（需在 setup 中调用）
void haInit(const char* host, uint16_t port, const char* token);

// 通过 friendly_name 查找 entity_id
// 在 HA 的 /api/states 中搜索匹配的设备名
// name: 要搜索的设备友好名（如 "Living Room Light"）
// entityIdOut: 输出缓冲区，接收 entity_id（如 "light.living_room"）
// entityIdSize: entityIdOut 大小
// domainOut: 输出缓冲区，接收 domain（如 "light"）
// domainSize: domainOut 大小
// 返回 true 表示找到
bool haFindEntity(const char* name, char* entityIdOut, size_t entityIdSize,
                  char* domainOut, size_t domainSize);

// 获取单个实体状态
// entityId: 实体的 entity_id（如 "light.living_room"）
// state: 输出 ON=true / OFF=false
// brightness: 输出亮度 0-255（仅 light 类型）
// colorTemp: 输出色温 mireds（仅 light 类型）
// rgb: 输出 RGB 颜色数组（仅 light 类型）
// 返回 true 表示成功
bool haGetState(const char* entityId, bool* state,
                uint8_t* brightness, uint16_t* colorTemp, uint8_t* rgb);

// 调用 HA 服务（通用接口）
// domain: 服务域（如 "light", "switch", "fan"）
// service: 服务名（如 "turn_on", "turn_off"）
// jsonPayload: JSON 请求体，如 '{"entity_id":"light.living_room"}'
bool haCallService(const char* domain, const char* service,
                   const char* jsonPayload);

// 便捷函数：开关设备
bool haTurnOn(const char* domain, const char* entityId);
bool haTurnOff(const char* domain, const char* entityId);

// 便捷函数：灯光调节（含亮度/色温/RGB）
bool haLightSet(const char* entityId, bool on,
                uint8_t brightness, uint16_t colorTemp, const uint8_t* rgb);

// 自动发现 HA 中可控制的实体
// 调用 /api/states，提取 light/switch/fan/input_boolean 类型
// names: 输出 friendly_name 数组，每个最大 23 字符
// entityIds: 输出 entity_id 数组，每个最大 63 字符
// domains: 输出 domain 数组，每个最大 15 字符
// maxCount: names/entityIds/domains 数组最大容量
// 返回值: 发现的实体数量
int haDiscoverEntities(char names[][24], char entityIds[][64],
                       char domains[][16], int maxCount);
