#include "image_mgr.h"
#include "config.h"
#include <WiFi.h>

ImageManager imgMgr;

// ============================================================
// 初始化
// ============================================================
bool ImageManager::begin() {
    fsReady = LittleFS.begin();
    if (!fsReady) {
        Serial.println("[IMG] LittleFS mount FAILED, formatting...");
        LittleFS.format();
        fsReady = LittleFS.begin();
    }
    Serial.printf("[IMG] LittleFS %s\n", fsReady ? "OK" : "FAIL");
    ensureDir();
    return fsReady;
}

bool ImageManager::ensureDir() {
    if (!fsReady) return false;
    if (!LittleFS.exists(IMG_DIR)) {
        LittleFS.mkdir(IMG_DIR);
        Serial.println("[IMG] Created /screensaver");
    }
    return true;
}

bool ImageManager::hasImage() const {
    if (!fsReady) return false;
    return LittleFS.exists(IMG_CURRENT);
}

void ImageManager::clearImages() {
    if (!fsReady) return;
    File dir = LittleFS.open(IMG_DIR);
    if (!dir) return;
    File f;
    while ((f = dir.openNextFile())) {
        LittleFS.remove(f.path());
        f.close();
    }
    dir.close();
    Serial.println("[IMG] All images cleared");
}

// ============================================================
// Web 上传服务
// ============================================================
void ImageManager::startWebUpload() {
    if (uploadActive) return;
    if (!fsReady) return;

    // 获取 IP
    snprintf(ipStr, sizeof(ipStr), "%s", WiFi.localIP().toString().c_str());

    server = new WebServer(80);

    server->on("/", HTTP_GET, [this]() { handleUploadPage(); });
    server->on("/upload", HTTP_POST, [this]() { handleUploadFile(); }, [this]() {
        // upload handler
        HTTPUpload& upload = server->upload();
        static File uploadFile;
        if (upload.status == UPLOAD_FILE_START) {
            String filename = "/screensaver/" + upload.filename;
            if (!filename.endsWith(".bmp") && !filename.endsWith(".BMP")) {
                filename += ".bmp";
            }
            uploadFile = LittleFS.open(filename, "w");
            Serial.printf("[IMG] Upload start: %s\n", filename.c_str());
        } else if (upload.status == UPLOAD_FILE_WRITE) {
            if (uploadFile) uploadFile.write(upload.buf, upload.currentSize);
        } else if (upload.status == UPLOAD_FILE_END) {
            if (uploadFile) {
                uploadFile.close();
                Serial.printf("[IMG] Upload done: %s (%d bytes)\n",
                    upload.filename.c_str(), upload.totalSize);
            }
        } else if (upload.status == UPLOAD_FILE_ABORTED) {
            if (uploadFile) uploadFile.close();
            Serial.println("[IMG] Upload aborted");
        }
    });
    server->on("/list", HTTP_GET, [this]() { handleListFiles(); });
    server->on("/set", HTTP_POST, [this]() { handleSetCurrent(); });
    server->on("/delete", HTTP_POST, [this]() { handleDeleteFile(); });
    server->onNotFound([this]() { handleNotFound(); });

    server->begin();
    uploadActive = true;
    Serial.printf("[IMG] Upload server at http://%s/\n", ipStr);
}

void ImageManager::stopWebUpload() {
    if (server) {
        server->stop();
        delete server;
        server = nullptr;
    }
    uploadActive = false;
    Serial.println("[IMG] Upload server stopped");
}

void ImageManager::handleClient() {
    if (server && uploadActive) {
        server->handleClient();
    }
}

// ============================================================
// HTML 上传页面
// ============================================================
const char* ImageManager::getUploadHTML() {
    return R"rawliteral(
<!DOCTYPE html>
<html><head><meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Control Panel - Upload</title>
<style>
body{font-family:sans-serif;background:#1a1a2e;color:#e0e0e0;max-width:500px;margin:0 auto;padding:20px}
h1{color:#fd20;text-align:center}
.card{background:#16213e;border-radius:8px;padding:16px;margin:12px 0}
input,button{width:100%;padding:10px;margin:8px 0;box-sizing:border-box;border-radius:4px}
input{background:#0f3460;color:#fff;border:1px solid #3186}
button{background:#fd20;color:#000;border:none;font-weight:bold;cursor:pointer}
button:hover{opacity:.8}
.file-item{display:flex;justify-content:space-between;align-items:center;padding:8px;margin:4px 0;background:#0f3460;border-radius:4px}
.file-item button{width:auto;padding:4px 12px;margin:0 0 0 8px}
</style></head><body>
<h1>Control Panel</h1>
<div class="card">
<h3>Upload BMP Image</h3>
<form method="POST" action="/upload" enctype="multipart/form-data">
<input type="file" name="data" accept=".bmp" multiple>
<button type="submit">Upload</button>
</form>
<p style="font-size:12px;color:#8410">128×160 BMP, 24-bit color, ≤100KB</p>
</div>
<div class="card">
<h3>Uploaded Images</h3>
<div id="fileList">Loading...</div>
</div>
<script>
function loadList(){
fetch('/list').then(r=>r.json()).then(data=>{
let html='';data.files.forEach(function(f){
html+='<div class="file-item"><span>'+f+'</span>';
html+='<button onclick="setCurrent(\''+f+'\')">Set</button>';
html+='<button onclick="deleteFile(\''+f+'\')" style="background:#e74c3c">Del</button></div>';
});
document.getElementById('fileList').innerHTML=html||'<em>No images uploaded</em>';
});
}
function setCurrent(f){fetch('/set',{method:'POST',body:'file='+f}).then(()=>loadList());}
function deleteFile(f){fetch('/delete',{method:'POST',body:'file='+f}).then(()=>loadList());}
loadList();
</script></body></html>
)rawliteral";
}

void ImageManager::handleUploadPage() {
    if (!server) return;
    server->send(200, "text/html", getUploadHTML());
}

void ImageManager::handleUploadFile() {
    if (!server) return;
    server->send(200, "text/plain", "Upload complete");
}

void ImageManager::handleListFiles() {
    if (!server || !fsReady) { server->send(500, "text/plain", "FS not ready"); return; }
    String json = "{\"files\":[";
    File dir = LittleFS.open(IMG_DIR);
    if (dir) {
        File f;
        bool first = true;
        while ((f = dir.openNextFile())) {
            if (String(f.name()).endsWith(".bmp") || String(f.name()).endsWith(".BMP")) {
                if (!first) json += ",";
                json += "\"" + String(f.name()) + "\"";
                first = false;
            }
            f.close();
        }
        dir.close();
    }
    json += "]}";
    server->send(200, "application/json", json);
}

void ImageManager::handleSetCurrent() {
    if (!server || !server->hasArg("file")) { server->send(400); return; }
    String filename = "/screensaver/" + server->arg("file");
    // 验证文件存在
    if (!LittleFS.exists(filename)) { server->send(404); return; }
    // 复制为 current.bmp
    File src = LittleFS.open(filename, "r");
    File dst = LittleFS.open(IMG_CURRENT, "w");
    if (!src || !dst) { server->send(500); return; }
    uint8_t buf[512];
    int n;
    while ((n = src.read(buf, sizeof(buf))) > 0) dst.write(buf, n);
    src.close(); dst.close();
    server->send(200, "text/plain", "Set as current");
    Serial.printf("[IMG] Set current: %s\n", filename.c_str());
}

void ImageManager::handleDeleteFile() {
    if (!server || !server->hasArg("file")) { server->send(400); return; }
    String path = "/screensaver/" + server->arg("file");
    LittleFS.remove(path);
    Serial.printf("[IMG] Deleted: %s\n", path.c_str());
    server->send(200, "text/plain", "Deleted");
}

void ImageManager::handleNotFound() {
    if (!server) return;
    server->send(404, "text/plain", "Not found");
}
