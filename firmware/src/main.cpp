#include <Arduino.h>
#include <DNSServer.h>
#include <LittleFS.h>
#include <WiFi.h>

#include "Animator.h"
#include "Config.h"
#include "DisplayMatrix.h"
#include "MatrixStore.h"
#include "ServoBus.h"
#include "WebInterface.h"

Settings              g_settings;
std::recursive_mutex  g_stateMutex;

static ServoBus      servoBus;
static DisplayMatrix matrix(servoBus);
static MatrixStore   store;
static Animator      animator(matrix, store);
static WebInterface  web(matrix, store, animator);
static DNSServer     dnsServer;

void setup() {
    Serial.begin(115200);
    delay(200);
    Serial.println();
    Serial.println("[boot] Pathways 2 starting");

    if (!LittleFS.begin(true)) {
        Serial.println("[boot] LittleFS mount failed");
    } else {
        Serial.printf("[boot] LittleFS mounted: %u / %u bytes used\n",
                      (unsigned)LittleFS.usedBytes(), (unsigned)LittleFS.totalBytes());
    }

    servoBus.begin();
    matrix.begin();
    store.begin();
    animator.begin();

    WiFi.mode(WIFI_AP);
    WiFi.softAP(Config::apSsid, Config::apPassword);
    // Redirect all DNS queries to ourselves so the OS shows the captive portal prompt.
    dnsServer.start(53, "*", WiFi.softAPIP());
    Serial.printf("[wifi] AP started — join '%s', open http://%s/\n",
                  Config::apSsid, WiFi.softAPIP().toString().c_str());

    web.begin();
    Serial.println("[boot] ready");
}

void loop() {
    dnsServer.processNextRequest();
    animator.tick();
    web.tick();
    delay(1);
}
