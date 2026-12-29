#pragma once

#include <map>
#include <QString>
#include <stdexcept>
#include <vector>

namespace coffee {

namespace detail { class JsonParser; }

// 轻量 JSON 解析器：仅用于读取展示页同步写入的 data/bat_sync_info.json，
// 不依赖第三方库。支持对象、数组、字符串（含 \uXXXX 及代理对）、数字与布尔。
class JsonValue {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    Type type() const noexcept { return type_; }
    bool isNull() const noexcept { return type_ == Type::Null; }
    bool isObject() const noexcept { return type_ == Type::Object; }
    bool isArray() const noexcept { return type_ == Type::Array; }

    bool toBool(bool def = false) const noexcept {
        return type_ == Type::Bool ? boolValue_ : def;
    }
    double toDouble(double def = 0.0) const noexcept {
        return type_ == Type::Number ? numberValue_ : def;
    }
    QString toString(const QString& def = QString()) const {
        return type_ == Type::String ? stringValue_ : def;
    }
    const std::vector<JsonValue>& array() const noexcept { return arrayValue_; }
    const std::map<QString, JsonValue>& object() const noexcept { return objectValue_; }
    const JsonValue* find(const QString& key) const {
        if (type_ != Type::Object) return nullptr;
        auto it = objectValue_.find(key);
        return it == objectValue_.end() ? nullptr : &it->second;
    }

    static JsonValue parse(const QString& text);
    static QString quote(const QString& text);
    QString dump() const;

private:
    Type type_ = Type::Null;
    bool boolValue_ = false;
    double numberValue_ = 0.0;
    QString stringValue_;
    std::vector<JsonValue> arrayValue_;
    std::map<QString, JsonValue> objectValue_;

    friend class detail::JsonParser;
};

} // namespace coffee
