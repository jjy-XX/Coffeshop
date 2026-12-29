#include "catalog_config.h"

#include <filesystem>
#include <fstream>
#include <QDir>
#include "drink.h"
#include "enums.h"

namespace coffee {

namespace {

const char* INVENTORY_VERSION = "INVENTORY_FILE_V1";

QString readUtf8File(const QString& path) {
    std::ifstream in(path.toStdWString(), std::ios::binary);
    if (!in.is_open()) return QString();
    const std::string content((std::istreambuf_iterator<char>(in)),
                              std::istreambuf_iterator<char>());
    return QString::fromUtf8(content.data(), static_cast<int>(content.size()));
}

QString orderNotice(const QString& mode, const QString& table, const QString& pay,
                    const QString& note, const QString& strategy, const QString& saving,
                    const QString& total, const QString& stamp) {
    QStringList parts;
    if (!mode.isEmpty() || !table.isEmpty() || !pay.isEmpty() || !note.isEmpty() ||
        !strategy.isEmpty() || !saving.isEmpty() || !total.isEmpty()) {
        parts << QStringLiteral("订单信息已同步");
        if (!mode.isEmpty())     parts << QStringLiteral("就餐方式：%1").arg(mode);
        if (!table.isEmpty())    parts << QStringLiteral("桌号：%1").arg(table);
        if (!pay.isEmpty())      parts << QStringLiteral("支付：%1").arg(pay);
        if (!note.isEmpty())     parts << QStringLiteral("备注：%1").arg(note);
        if (!strategy.isEmpty()) parts << QStringLiteral("优惠策略：%1").arg(strategy);
        if (!saving.isEmpty())   parts << QStringLiteral("已减：¥%1").arg(saving);
        if (!total.isEmpty())    parts << QStringLiteral("合计：¥%1").arg(total);
    }
    if (!stamp.isEmpty()) parts << QStringLiteral("同步时间：%1").arg(stamp);
    return parts.join(QStringLiteral(" · "));
}

QString field(const JsonValue& root, const char* key) {
    const JsonValue* v = root.find(QString::fromLatin1(key));
    return v ? v->toString().trimmed() : QString();
}

} // namespace

SyncState readSyncState(const QString& dataDir) {
    SyncState state;
    const QString path = QDir(dataDir).filePath(QStringLiteral("bat_sync_info.json"));
    const QString text = readUtf8File(path);
    if (text.isEmpty()) return state;
    try {
        const JsonValue root = JsonValue::parse(text);
        if (!root.isObject()) return state;
        state.signature = root.dump();  // 任何字段变化（含同秒内的定价/库存修改）都能被检测到
        state.stamp = field(root, "time");
        state.notice = orderNotice(field(root, "mode"), field(root, "table"),
                                   field(root, "pay"), field(root, "note"),
                                   field(root, "strategy"), field(root, "saving"),
                                   field(root, "total"), state.stamp);
        const JsonValue* cfg = root.find(QStringLiteral("config"));
        if (cfg && cfg->isObject()) {
            state.hasConfig = true;
            state.config = *cfg;
        }
        const JsonValue* inv = root.find(QStringLiteral("inventory"));
        if (inv && inv->isObject()) {
            for (const auto& kv : inv->object()) {
                state.inventory[kv.first] = static_cast<int>(kv.second.toDouble(0));
            }
        }
    } catch (const std::exception&) {
        // 同步文件损坏时忽略，不影响主程序启动
    }
    return state;
}

void applySyncedConfig(const JsonValue& config,
                       const std::map<QString, int>& inventory,
                       const QString& dataDir) {
    if (!config.isObject()) return;
    const JsonValue* cats = config.find(QStringLiteral("categories"));
    const JsonValue* drinks = config.find(QStringLiteral("drinks"));
    if (!cats || !cats->isArray() || cats->array().empty()) return;

    std::map<CupSize, double> coefficients = {{CupSize::Medium, 1.0}, {CupSize::Large, 1.25}};
    if (const JsonValue* sizes = config.find(QStringLiteral("sizes"))) {
        if (sizes->isArray()) {
            for (const auto& s : sizes->array()) {
                const QString name = s.find(QStringLiteral("name"))
                                         ? s.find(QStringLiteral("name"))->toString() : QString();
                const double coef = s.find(QStringLiteral("coefficient"))
                                        ? s.find(QStringLiteral("coefficient"))->toDouble(1.0) : 1.0;
                if (name == QStringLiteral("中杯")) coefficients[CupSize::Medium] = coef;
                if (name == QStringLiteral("大杯")) coefficients[CupSize::Large] = coef;
            }
        }
    }

    Catalog& target = catalog();
    target.clear();
    for (const auto& cat : cats->array()) {
        const JsonValue* nameV = cat.find(QStringLiteral("name"));
        const JsonValue* idV = cat.find(QStringLiteral("id"));
        if (!nameV || nameV->toString().trimmed().isEmpty()) continue;
        const QString catName = nameV->toString().trimmed();
        const QString catId = idV ? idV->toString() : QString();
        const double basePrice = cat.find(QStringLiteral("basePrice"))
                                     ? cat.find(QStringLiteral("basePrice"))->toDouble(0) : 0.0;

        std::map<QString, double> allowed;
        if (const JsonValue* tops = cat.find(QStringLiteral("toppings"))) {
            if (tops->isArray()) {
                for (const auto& t : tops->array()) {
                    const JsonValue* tn = t.find(QStringLiteral("name"));
                    const JsonValue* tp = t.find(QStringLiteral("price"));
                    if (tn && !tn->toString().trimmed().isEmpty()) {
                        allowed[tn->toString().trimmed()] = tp ? tp->toDouble(0) : 0.0;
                    }
                }
            }
        }

        DrinkFactory factory = [basePrice, allowed, coefficients](
                                   const QString& drinkName, CupSize size) {
            return std::make_unique<SyncedDrink>(drinkName, basePrice, allowed, coefficients, size);
        };
        auto& drinkMap = target[catName];   // 即使该品类暂无饮品也保留品类
        if (drinks && drinks->isArray()) {
            for (const auto& d : drinks->array()) {
                const JsonValue* dn = d.find(QStringLiteral("name"));
                const JsonValue* dc = d.find(QStringLiteral("categoryId"));
                if (dn && dc && dc->toString() == catId && !dn->toString().trimmed().isEmpty()) {
                    drinkMap[dn->toString().trimmed()] = factory;
                }
            }
        }
    }

    if (!inventory.empty()) {
        writeInventoryFile(dataDir, inventory);
    }
}

void writeInventoryFile(const QString& dataDir, const std::map<QString, int>& inventory) {
    std::error_code ec;
    std::filesystem::create_directories(dataDir.toStdWString(), ec);
    const QString path = QDir(dataDir).filePath(QStringLiteral("inventory.txt"));
    std::ofstream out(path.toStdWString(), std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return;
    const QByteArray header = QString::fromLatin1(INVENTORY_VERSION).toUtf8();
    out.write(header.constData(), header.size());
    out << "\n";
    for (const auto& kv : inventory) {
        const QByteArray line = QStringLiteral("%1|%2").arg(kv.first, QString::number(kv.second)).toUtf8();
        out.write(line.constData(), line.size());
        out << "\n";
    }
}

} // namespace coffee
