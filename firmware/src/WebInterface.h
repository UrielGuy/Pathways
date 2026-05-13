#pragma once

#include <Arduino.h>
#include <ESPAsyncWebServer.h>
#include "Config.h"

class DisplayMatrix;
class MatrixStore;
class Animator;

class WebInterface {
public:
    WebInterface(DisplayMatrix& matrix, MatrixStore& store, Animator& animator);

    void begin();
    void tick();  // periodic state broadcast + ws housekeeping

private:
    DisplayMatrix& matrix_;
    MatrixStore&   store_;
    Animator&      animator_;

    AsyncWebServer  server_;
    AsyncWebSocket  ws_;
    uint32_t        lastBroadcast_ = 0;

    void   setupRoutes();
    void   onWsEvent(AsyncWebSocket* server, AsyncWebSocketClient* client,
                     AwsEventType type, void* arg, uint8_t* data, size_t len);
    String buildStateJson();
};
