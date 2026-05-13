#include "WebInterface.h"

#include <ArduinoJson.h>
#include <AsyncJson.h>
#include <LittleFS.h>

#include "Animator.h"
#include "DisplayMatrix.h"
#include "MatrixStore.h"

namespace {
    constexpr uint32_t kBroadcastIntervalMs = 100;

    template <typename T>
    bool readNum(JsonVariantConst v, T& out) {
        if (v.isNull()) return false;
        if (!v.is<float>() && !v.is<int>() && !v.is<long>() &&
            !v.is<unsigned int>() && !v.is<unsigned long>()) return false;
        out = v.as<T>();
        return true;
    }
}

WebInterface::WebInterface(DisplayMatrix& m, MatrixStore& s, Animator& a)
    : matrix_(m), store_(s), animator_(a),
      server_(Config::httpPort), ws_(Config::wsPath) {}

void WebInterface::begin() {
    ws_.onEvent([this](AsyncWebSocket* server, AsyncWebSocketClient* client,
                       AwsEventType type, void* arg, uint8_t* data, size_t len) {
        onWsEvent(server, client, type, arg, data, len);
    });
    server_.addHandler(&ws_);

    setupRoutes();

    // SPA assets from LittleFS. Default to index.html on /.
    server_.serveStatic("/", LittleFS, "/").setDefaultFile("index.html");

    // SPA fallback — non-API routes fall through to index.html so client
    // routing works (e.g. /diagnostics deep-link).
    server_.onNotFound([](AsyncWebServerRequest* req) {
        if (req->url().startsWith("/api/")) {
            req->send(404, "application/json", "{\"error\":\"notfound\"}");
            return;
        }
        if (LittleFS.exists("/index.html")) {
            req->send(LittleFS, "/index.html", "text/html");
        } else {
            req->send(404, "text/plain",
                      "UI not flashed yet. Run `pio run -t uploadfs` after building ui/.");
        }
    });

    server_.begin();
    Serial.printf("[web] HTTP on :%u, WS on %s\n", Config::httpPort, Config::wsPath);
}

void WebInterface::tick() {
    uint32_t now = millis();
    if (now - lastBroadcast_ >= kBroadcastIntervalMs) {
        lastBroadcast_ = now;
        if (ws_.count() > 0) {
            String s;
            { auto lock = std::unique_lock<std::recursive_mutex>(g_stateMutex); s = buildStateJson(); }
            ws_.textAll(s);
        }
    }
    ws_.cleanupClients();
}

void WebInterface::onWsEvent(AsyncWebSocket*, AsyncWebSocketClient* client,
                              AwsEventType type, void*, uint8_t*, size_t) {
    if (type == WS_EVT_CONNECT) {
        String s;
        { auto lock = std::unique_lock<std::recursive_mutex>(g_stateMutex); s = buildStateJson(); }
        client->text(s);
    }
}

String WebInterface::buildStateJson() {
    JsonDocument doc;

    char cellsBuf[Config::cellCount + 1];
    const CellState* snap = matrix_.snapshot();
    for (uint8_t i = 0; i < Config::cellCount; ++i) {
        cellsBuf[i] = (snap[i] == CellState::Right) ? '1' : '0';
    }
    cellsBuf[Config::cellCount] = '\0';
    doc["cells"] = cellsBuf;

    doc["mode"] = (animator_.mode() == Animator::Mode::Auto) ? "auto" : "manual";

    auto st = animator_.status();
    JsonObject anim = doc["animator"].to<JsonObject>();
    anim["transitioning"]   = st.transitioning;
    anim["transitionName"]  = st.transitionName;
    anim["nextEventInMs"]   = st.nextEventInMs;

    JsonObject s = doc["settings"].to<JsonObject>();
    s["minIntervalMs"]        = g_settings.minIntervalMs;
    s["maxIntervalMs"]        = g_settings.maxIntervalMs;
    s["flipProbability"]      = g_settings.flipProbability;
    s["minFlips"]             = g_settings.minFlips;
    s["maxFlips"]             = g_settings.maxFlips;
    s["transitionDurationMs"] = g_settings.transitionDurationMs;
    s["leftTicks"]            = g_settings.leftTicks;
    s["rightTicks"]           = g_settings.rightTicks;
    s["moveSpeed"]            = g_settings.moveSpeed;

    JsonArray arr = doc["matrices"].to<JsonArray>();
    for (uint8_t i = 0; i < store_.count(); ++i) {
        const auto& e = store_.at(i);
        JsonObject obj = arr.add<JsonObject>();
        obj["name"]  = e.name;
        obj["cells"] = MatrixStore::encode(e.cells);
    }

    JsonObject g = doc["grid"].to<JsonObject>();
    g["cols"] = Config::gridCols;
    g["rows"] = Config::gridRows;

    String out;
    serializeJson(doc, out);
    return out;
}

void WebInterface::setupRoutes() {
    // ---- GET /api/state ----
    server_.on("/api/state", HTTP_GET, [this](AsyncWebServerRequest* req) {
        String s;
        { auto lock = std::unique_lock<std::recursive_mutex>(g_stateMutex); s = buildStateJson(); }
        req->send(200, "application/json", s);
    });

    // ---- POST /api/cell  {index, state: left|right|toggle} ----
    auto cellHandler = new AsyncCallbackJsonWebHandler("/api/cell",
        [this](AsyncWebServerRequest* req, JsonVariant& json) {
            JsonObject obj = json.as<JsonObject>();
            int index = obj["index"] | -1;
            String state = obj["state"] | "";
            if (index < 0 || index >= Config::cellCount) {
                req->send(400, "application/json", "{\"error\":\"index\"}");
                return;
            }
            CellState target;
            {
                auto lock = std::unique_lock<std::recursive_mutex>(g_stateMutex);
                if (state == "toggle") {
                    target = (matrix_.get(index) == CellState::Left) ? CellState::Right : CellState::Left;
                } else if (state == "left") {
                    target = CellState::Left;
                } else if (state == "right") {
                    target = CellState::Right;
                } else {
                    req->send(400, "application/json", "{\"error\":\"state\"}");
                    return;
                }
                matrix_.set((uint8_t)index, target);
                matrix_.flush();
            }
            req->send(200, "application/json", "{\"ok\":true}");
        });
    cellHandler->setMethod(HTTP_POST);
    server_.addHandler(cellHandler);

    // ---- POST /api/all  {state: left|right} ----
    auto allHandler = new AsyncCallbackJsonWebHandler("/api/all",
        [this](AsyncWebServerRequest* req, JsonVariant& json) {
            String state = json["state"] | "";
            CellState target;
            if (state == "left") target = CellState::Left;
            else if (state == "right") target = CellState::Right;
            else {
                req->send(400, "application/json", "{\"error\":\"state\"}");
                return;
            }
            {
                auto lock = std::unique_lock<std::recursive_mutex>(g_stateMutex);
                matrix_.setAll(target);
                matrix_.flush();
            }
            req->send(200, "application/json", "{\"ok\":true}");
        });
    allHandler->setMethod(HTTP_POST);
    server_.addHandler(allHandler);

    // ---- POST /api/mode  {mode: auto|manual} ----
    auto modeHandler = new AsyncCallbackJsonWebHandler("/api/mode",
        [this](AsyncWebServerRequest* req, JsonVariant& json) {
            String m = json["mode"] | "";
            Animator::Mode mode;
            if (m == "auto") mode = Animator::Mode::Auto;
            else if (m == "manual") mode = Animator::Mode::Manual;
            else {
                req->send(400, "application/json", "{\"error\":\"mode\"}");
                return;
            }
            { auto lock = std::unique_lock<std::recursive_mutex>(g_stateMutex); animator_.setMode(mode); }
            req->send(200, "application/json", "{\"ok\":true}");
        });
    modeHandler->setMethod(HTTP_POST);
    server_.addHandler(modeHandler);

    // ---- POST /api/settings  (patch) ----
    auto setHandler = new AsyncCallbackJsonWebHandler("/api/settings",
        [this](AsyncWebServerRequest* req, JsonVariant& json) {
            JsonObject obj = json.as<JsonObject>();
            auto lock = std::unique_lock<std::recursive_mutex>(g_stateMutex);
            uint32_t u32;
            float    f;
            int      i;
            if (readNum(obj["minIntervalMs"], u32))         g_settings.minIntervalMs = u32;
            if (readNum(obj["maxIntervalMs"], u32))         g_settings.maxIntervalMs = u32;
            if (readNum(obj["flipProbability"], f))         g_settings.flipProbability = constrain(f, 0.0f, 1.0f);
            if (readNum(obj["minFlips"], i))                g_settings.minFlips = (uint8_t)constrain(i, 0, 96);
            if (readNum(obj["maxFlips"], i))                g_settings.maxFlips = (uint8_t)constrain(i, 0, 96);
            if (readNum(obj["transitionDurationMs"], u32))  g_settings.transitionDurationMs = u32;
            if (readNum(obj["leftTicks"], i))               g_settings.leftTicks = (uint16_t)constrain(i, 0, 1023);
            if (readNum(obj["rightTicks"], i))              g_settings.rightTicks = (uint16_t)constrain(i, 0, 1023);
            if (readNum(obj["moveSpeed"], i))               g_settings.moveSpeed = (uint16_t)constrain(i, 0, 1023);
            req->send(200, "application/json", "{\"ok\":true}");
        });
    setHandler->setMethod(HTTP_POST);
    server_.addHandler(setHandler);

    // ---- POST /api/matrices/save  {name} — saves current matrix ----
    auto saveHandler = new AsyncCallbackJsonWebHandler("/api/matrices/save",
        [this](AsyncWebServerRequest* req, JsonVariant& json) {
            String name = json["name"] | "";
            name.trim();
            if (name.isEmpty()) {
                req->send(400, "application/json", "{\"error\":\"name\"}");
                return;
            }
            bool ok;
            { auto lock = std::unique_lock<std::recursive_mutex>(g_stateMutex); ok = store_.save(name, matrix_.snapshot()); }
            req->send(ok ? 200 : 507, "application/json",
                      ok ? "{\"ok\":true}" : "{\"error\":\"full\"}");
        });
    saveHandler->setMethod(HTTP_POST);
    server_.addHandler(saveHandler);

    // ---- POST /api/matrices/delete  {name} ----
    auto delHandler = new AsyncCallbackJsonWebHandler("/api/matrices/delete",
        [this](AsyncWebServerRequest* req, JsonVariant& json) {
            String name = json["name"] | "";
            bool ok;
            { auto lock = std::unique_lock<std::recursive_mutex>(g_stateMutex); ok = store_.remove(name); }
            req->send(ok ? 200 : 404, "application/json",
                      ok ? "{\"ok\":true}" : "{\"error\":\"notfound\"}");
        });
    delHandler->setMethod(HTTP_POST);
    server_.addHandler(delHandler);

    // ---- POST /api/matrices/load  {name} — snap to a saved matrix ----
    auto loadHandler = new AsyncCallbackJsonWebHandler("/api/matrices/load",
        [this](AsyncWebServerRequest* req, JsonVariant& json) {
            String name = json["name"] | "";
            {
                auto lock = std::unique_lock<std::recursive_mutex>(g_stateMutex);
                const MatrixStore::Entry* e = store_.find(name);
                if (!e) {
                    req->send(404, "application/json", "{\"error\":\"notfound\"}");
                    return;
                }
                matrix_.setFromArray(e->cells);
                matrix_.flush();
            }
            req->send(200, "application/json", "{\"ok\":true}");
        });
    loadHandler->setMethod(HTTP_POST);
    server_.addHandler(loadHandler);

    // ---- POST /api/diagnostics — runs ping on all 96 servos (~1.5s blocking) ----
    server_.on("/api/diagnostics", HTTP_POST, [this](AsyncWebServerRequest* req) {
        DisplayMatrix::DiagResult r;
        { auto lock = std::unique_lock<std::recursive_mutex>(g_stateMutex); matrix_.runDiagnostics(r); }
        JsonDocument doc;
        doc["totalCells"]      = Config::cellCount;
        doc["responsiveCount"] = r.responsiveCount;
        JsonArray arr = doc["responsive"].to<JsonArray>();
        for (uint8_t i = 0; i < Config::cellCount; ++i) arr.add(r.responsive[i]);
        String out;
        serializeJson(doc, out);
        req->send(200, "application/json", out);
    });
}
