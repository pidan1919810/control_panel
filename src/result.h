#pragma once

#include <Arduino.h>

// ============================================================
// 简单的 Result 类型 — 替代裸 bool 返回值
// 用法:
//   Result r = doSomething();
//   if (!r) { Serial.println(r.error()); }
// ============================================================

struct Result {
    bool success;
    char msg[48];

    Result(bool ok = true, const char* errMsg = nullptr)
        : success(ok) {
        msg[0] = '\0';
        if (errMsg) {
            strncpy(msg, errMsg, sizeof(msg) - 1);
            msg[sizeof(msg) - 1] = '\0';
        }
    }

    // 隐式 bool 转换
    operator bool() const { return success; }

    // 便捷工厂
    static Result ok() { return Result(true); }
    static Result ok(const char* m) { return Result(true, m); }
    static Result fail(const char* m) { return Result(false, m); }

    const char* error() const { return success ? "" : msg; }
};
