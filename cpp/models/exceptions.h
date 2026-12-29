#pragma once

#include <QString>
#include <stdexcept>
#include <string>

namespace coffee {

// 异常类族：1 基类 + 7 子类，统一继承 std::runtime_error。
// 业务层只负责 throw，界面层统一 catch 并转为中文提示，程序不会崩溃退出。
class OrderException : public std::runtime_error {
public:
    explicit OrderException(const QString& message)
        : std::runtime_error(message.toStdString()), message_(message) {}
    const QString& message() const noexcept { return message_; }

private:
    QString message_;
};

class InvalidInputException : public OrderException {
public:
    using OrderException::OrderException;
};

class IllegalToppingException : public InvalidInputException {
public:
    using InvalidInputException::InvalidInputException;
};

class InvalidQuantityException : public InvalidInputException {
public:
    using InvalidInputException::InvalidInputException;
};

class OutOfStockException : public OrderException {
public:
    using OrderException::OrderException;
};

class FileIOException : public OrderException {
public:
    using OrderException::OrderException;
};

class OrderNotFoundException : public OrderException {
public:
    using OrderException::OrderException;
};

class InvalidStateException : public OrderException {
public:
    using OrderException::OrderException;
};

} // namespace coffee
