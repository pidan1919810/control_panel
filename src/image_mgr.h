#pragma once

#include <Arduino.h>
#include <LittleFS.h>
#include <WebServer.h>

// 图片路径常量
#define IMG_DIR "/screensaver"
#define IMG_CURRENT "/screensaver/current.bmp"

/**
 * ImageManager — 屏保图片管理 + Web 上传
 * 
 * 启动 WebServer 供用户浏览器上传 BMP 图片到 LittleFS。
 * 上传的图片可在屏保页显示。
 */
class ImageManager {
public:
    // 初始化 LittleFS
    bool begin();

    // 启动 Web 上传服务（阻塞/非阻塞）
    // 返回上传服务绑定的端口号
    void startWebUpload();
    void stopWebUpload();
    bool isUploadActive() const { return uploadActive; }

    // 处理 Web 请求（需在 loop 中调用 when uploadActive）
    void handleClient();

    // 检查是否有有效屏保图片
    bool hasImage() const;

    // 获取当前屏保图片的 LittleFS 路径
    const char* getCurrentImagePath() const { return IMG_CURRENT; }

    // 删除所有图片
    void clearImages();

    // 获取 IP 地址字符串（供屏幕显示）
    const char* getIPString() const { return ipStr; }

private:
    WebServer* server = nullptr;
    bool fsReady = false;
    bool uploadActive = false;
    char ipStr[16] = "0.0.0.0";

    // WebServer 路由处理器
    void handleUploadPage();
    void handleUploadFile();
    void handleListFiles();
    void handleSetCurrent();
    void handleDeleteFile();
    void handleNotFound();

    // 确保图片目录存在
    bool ensureDir();

    // HTML 上传页面（内嵌在 PROGMEM）
    static const char* getUploadHTML();
};

extern ImageManager imgMgr;
