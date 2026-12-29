#include "json_parser.h"

#include <QStringList>
#include <cstdlib>

namespace coffee {

namespace detail {

class JsonParser {
public:
    explicit JsonParser(const QString& text) : text_(text) {}

    JsonValue parse() {
        skipSpace();
        JsonValue v = parseValue();
        skipSpace();
        if (pos_ != text_.size()) fail("JSON 尾部存在多余内容");
        return v;
    }

private:
    const QString& text_;
    int pos_ = 0;

    [[noreturn]] void fail(const char* reason) const {
        throw std::runtime_error(QStringLiteral("JSON 解析失败(位置 %1): %2")
                                     .arg(pos_).arg(QString::fromLatin1(reason)).toStdString());
    }

    void skipSpace() {
        while (pos_ < text_.size() && text_[pos_].isSpace()) ++pos_;
    }

    char peek() const {
        if (pos_ >= text_.size()) fail("意外结束");
        const ushort code = text_[pos_].unicode();
        return code < 128 ? static_cast<char>(code) : '\0';
    }

    bool consume(char c) {
        if (pos_ < text_.size() && text_[pos_].unicode() == static_cast<ushort>(c)) {
            ++pos_;
            return true;
        }
        return false;
    }

    void expect(char c) {
        if (!consume(c)) fail("期望特定字符");
    }

    JsonValue parseValue() {
        skipSpace();
        const char c = peek();
        if (c == '{') return parseObject();
        if (c == '[') return parseArray();
        if (c == '"') return parseStringValue();
        if (c == 't' || c == 'f') return parseBool();
        if (c == 'n') return parseNull();
        if (c == '-' || (c >= '0' && c <= '9')) return parseNumber();
        fail("无法识别的值");
    }

    JsonValue parseObject() {
        expect('{');
        JsonValue v;
        v.type_ = JsonValue::Type::Object;
        skipSpace();
        if (consume('}')) return v;
        while (true) {
            skipSpace();
            if (peek() != '"') fail("对象键必须是字符串");
            const QString key = parseString();
            skipSpace();
            expect(':');
            v.objectValue_[key] = parseValue();
            skipSpace();
            if (consume('}')) break;
            expect(',');
        }
        return v;
    }

    JsonValue parseArray() {
        expect('[');
        JsonValue v;
        v.type_ = JsonValue::Type::Array;
        skipSpace();
        if (consume(']')) return v;
        while (true) {
            v.arrayValue_.push_back(parseValue());
            skipSpace();
            if (consume(']')) break;
            expect(',');
        }
        return v;
    }

    JsonValue parseStringValue() {
        JsonValue v;
        v.type_ = JsonValue::Type::String;
        v.stringValue_ = parseString();
        return v;
    }

    ushort parseHex4() {
        if (pos_ + 4 > text_.size()) fail("\\u 转义不完整");
        ushort value = 0;
        for (int i = 0; i < 4; ++i) {
            const ushort ch = text_[pos_++].unicode();
            value <<= 4;
            if (ch >= '0' && ch <= '9') value |= ch - '0';
            else if (ch >= 'a' && ch <= 'f') value |= ch - 'a' + 10;
            else if (ch >= 'A' && ch <= 'F') value |= ch - 'A' + 10;
            else fail("\\u 转义含非法字符");
        }
        return value;
    }

    QString parseString() {
        expect('"');
        QString out;
        while (pos_ < text_.size()) {
            const ushort ch = text_[pos_++].unicode();
            if (ch == '"') return out;
            if (ch != '\\') {
                out.append(QChar(ch));
                continue;
            }
            if (pos_ >= text_.size()) fail("字符串转义未结束");
            const ushort esc = text_[pos_++].unicode();
            switch (esc) {
            case '"': out.append(QChar(L'"')); break;
            case '\\': out.append(QChar(L'\\')); break;
            case '/': out.append(QChar(L'/')); break;
            case 'b': out.append(QChar(L'\b')); break;
            case 'f': out.append(QChar(L'\f')); break;
            case 'n': out.append(QChar(L'\n')); break;
            case 'r': out.append(QChar(L'\r')); break;
            case 't': out.append(QChar(L'\t')); break;
            case 'u': {
                ushort cp = parseHex4();
                if (cp >= 0xD800 && cp <= 0xDBFF && pos_ + 2 <= text_.size() &&
                    text_[pos_] == QChar(L'\\') && text_[pos_ + 1] == QChar(L'u')) {
                    pos_ += 2;
                    const ushort low = parseHex4();
                    if (low >= 0xDC00 && low <= 0xDFFF) {
                        const uint codePoint = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                        out.append(QString::fromUcs4(&codePoint, 1));
                        break;
                    }
                }
                out.append(QChar(cp));
                break;
            }
            default: fail("非法字符串转义");
            }
        }
        fail("字符串未闭合");
    }

    JsonValue parseBool() {
        JsonValue v;
        v.type_ = JsonValue::Type::Bool;
        if (text_.mid(pos_, 4) == QStringLiteral("true")) {
            v.boolValue_ = true;
            pos_ += 4;
        } else if (text_.mid(pos_, 5) == QStringLiteral("false")) {
            v.boolValue_ = false;
            pos_ += 5;
        } else {
            fail("非法布尔值");
        }
        return v;
    }

    JsonValue parseNull() {
        if (text_.mid(pos_, 4) != QStringLiteral("null")) fail("非法 null");
        pos_ += 4;
        return JsonValue();
    }

    JsonValue parseNumber() {
        const int start = pos_;
        if (peek() == '-') ++pos_;
        while (pos_ < text_.size() && (text_[pos_].isDigit() ||
               text_[pos_] == QChar(L'.') || text_[pos_] == QChar(L'e') ||
               text_[pos_] == QChar(L'E') || text_[pos_] == QChar(L'+') ||
               text_[pos_] == QChar(L'-'))) {
            ++pos_;
        }
        const std::string num = text_.mid(start, pos_ - start).toStdString();
        char* end = nullptr;
        const double value = std::strtod(num.c_str(), &end);
        if (end == num.c_str()) fail("非法数字");
        JsonValue v;
        v.type_ = JsonValue::Type::Number;
        v.numberValue_ = value;
        return v;
    }
};

} // namespace detail

JsonValue JsonValue::parse(const QString& text) {
    return detail::JsonParser(text).parse();
}

namespace {

QString quoteJsonString(const QString& s) {
    QString out = QStringLiteral("\"");
    for (QChar ch : s) {
        switch (ch.unicode()) {
        case '"': out += QStringLiteral("\\\""); break;
        case '\\': out += QStringLiteral("\\\\"); break;
        case '\b': out += QStringLiteral("\\b"); break;
        case '\f': out += QStringLiteral("\\f"); break;
        case '\n': out += QStringLiteral("\\n"); break;
        case '\r': out += QStringLiteral("\\r"); break;
        case '\t': out += QStringLiteral("\\t"); break;
        default:
            if (ch.unicode() < 0x20) {
                out += QStringLiteral("\\u%1").arg(ch.unicode(), 4, 16, QChar(L'0'));
            } else {
                out += ch;
            }
        }
    }
    out += QChar(L'"');
    return out;
}

} // namespace

QString JsonValue::quote(const QString& text) {
    return quoteJsonString(text);
}

QString JsonValue::dump() const {
    switch (type_) {
    case Type::Null:   return QStringLiteral("null");
    case Type::Bool:   return boolValue_ ? QStringLiteral("true") : QStringLiteral("false");
    case Type::Number: return QString::number(numberValue_, 'g', 17);
    case Type::String: return quoteJsonString(stringValue_);
    case Type::Array: {
        QStringList items;
        for (const auto& v : arrayValue_) items << v.dump();
        return QStringLiteral("[") + items.join(QChar(L',')) + QStringLiteral("]");
    }
    case Type::Object: {
        QStringList items;
        for (const auto& kv : objectValue_) {
            items << quoteJsonString(kv.first) + QChar(L':') + kv.second.dump();
        }
        return QStringLiteral("{") + items.join(QChar(L',')) + QStringLiteral("}");
    }
    }
    return QStringLiteral("null");
}

} // namespace coffee
