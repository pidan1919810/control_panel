#include "task_scheduler.h"

TaskScheduler::TaskScheduler() {
    for (int i = 0; i < MAX_TASKS; i++) {
        tasks[i].name = nullptr;
        tasks[i].enabled = false;
    }
}

int TaskScheduler::add(const char* name, std::function<void()> cb, unsigned long intervalMs) {
    if (taskCount >= MAX_TASKS) return -1;
    int id = taskCount++;
    tasks[id].name = name;
    tasks[id].cb = std::move(cb);
    tasks[id].intervalMs = intervalMs;
    tasks[id].lastRun = 0;
    tasks[id].enabled = true;
    tasks[id].once = false;
    return id;
}

int TaskScheduler::addOnce(const char* name, std::function<void()> cb, unsigned long delayMs) {
    if (taskCount >= MAX_TASKS) return -1;
    int id = add(name, std::move(cb), delayMs);
    if (id >= 0) {
        tasks[id].once = true;
    }
    return id;
}

void TaskScheduler::run(unsigned long now) {
    for (int i = 0; i < taskCount; i++) {
        if (!tasks[i].enabled || !tasks[i].cb) continue;
        if (now - tasks[i].lastRun >= tasks[i].intervalMs) {
            tasks[i].lastRun = now;
            tasks[i].cb();
            if (tasks[i].once) {
                tasks[i].enabled = false;
            }
        }
    }
}

void TaskScheduler::enable(int taskId, bool enabled) {
    if (taskId >= 0 && taskId < taskCount) {
        tasks[taskId].enabled = enabled;
    }
}

void TaskScheduler::remove(int taskId) {
    if (taskId >= 0 && taskId < taskCount) {
        // 将最后一个任务移到当前位置
        if (taskCount > 1 && taskId != taskCount - 1) {
            tasks[taskId] = tasks[taskCount - 1];
        }
        taskCount--;
    }
}

void TaskScheduler::triggerNow(int taskId) {
    if (taskId >= 0 && taskId < taskCount && tasks[taskId].cb) {
        tasks[taskId].cb();
        tasks[taskId].lastRun = millis();
    }
}

void TaskScheduler::clear() {
    taskCount = 0;
}
