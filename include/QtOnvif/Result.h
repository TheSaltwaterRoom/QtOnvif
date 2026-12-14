#pragma once
#include <QString>

namespace QtOnvif {

struct Status
{
    bool success = true;
    int errorCode = 0;
    QString errorMessage;

    static Status failure(QString message, int code = -1)
    {
        return {false, code, message};
    }
};

template<class T = void>
struct Result : Status
{
    T data{};
    Result() = default;
    Result(const Status &status) : Status(status) {}
    Result(const T &value) : data(value) {}
};

template<>
struct Result<void> : Status
{
    Result() = default;
    Result(const Status &status) : Status(status) {}
};

} // namespace QtOnvif
