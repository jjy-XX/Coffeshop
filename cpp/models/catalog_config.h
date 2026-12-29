#pragma once

#include <map>
#include <QString>

#include "json_parser.h"

namespace coffee {

struct SyncState {
    QString stamp;                      // 同步时间
    QString signature;                  // 完整状态签名（检测同一秒内的定价/库存变化）
    QString notice;                     // 状态栏提示文本
    bool hasConfig = false;             // 是否携带定价配置
    JsonValue config;                   // config 对象
    std::map<QString, int> inventory;   // 原料余量
};

// 读取展示页「一键同步到 bat」写入的 data/bat_sync_info.json。
SyncState readSyncState(const QString& dataDir);

// 把页面同步的定价规则与库存应用到 C++ 饮品目录与 inventory.txt。
void applySyncedConfig(const JsonValue& config,
                       const std::map<QString, int>& inventory,
                       const QString& dataDir);

// 将原料余量写入 data/inventory.txt（首行版本号，其后每行 原料|余量）。
void writeInventoryFile(const QString& dataDir, const std::map<QString, int>& inventory);

} // namespace coffee
