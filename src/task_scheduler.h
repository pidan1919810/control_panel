#pragma once

#include <Arduino.h>
#include <functional>

// 最大注册任务数
constexpr size_t MAX_TASKS = 16;

// 单个定时任务描述
struct TaskSlot {
    const char* name;           // 任务名（调试用）
    std::function<void()> cb;   // 回调
    unsigned long intervalMs;   // 执行间隔
    unsigned long lastRun;      // 上次执行时间戳
    bool enabled;               // 是否启用
    bool once;                  // 是否仅执行一次
};

// ============================================================
// TaskScheduler — 统一定时任务调度器
// 替代 loop() 中散落的 last* + if(now-last>=interval) 模式
// ============================================================
class TaskScheduler {
public:
    TaskScheduler();

    /// 注册一个周期性任务
    /// @param name  调试用名称
    /// @param cb    回调函数
    /// @param intervalMs  执行间隔（毫秒）
    /// @return      任务 ID（>=0 成功，<0 失败）
    int add(const char* name, std::function<void()> cb, unsigned long intervalMs);

    /// 注册一个一次性任务
    int addOnce(const char* name, std::function<void()> cb, unsigned long delayMs);

    /// 每帧调用：遍历所有任务，到期者执行
    void run(unsigned long now);

    /// 启用/禁用某个任务
    void enable(int taskId, bool enabled);

    /// 移除任务
    void remove(int taskId);

    /// 立即触发某个任务（不改变其调度周期）
    void triggerNow(int taskId);

    /// 获取任务数
    int count() const { return taskCount; }

    /// 重置所有任务（清除注册）
    void clear();

private:
    TaskSlot tasks[MAX_TASKS];
    int taskCount = 0;
};
