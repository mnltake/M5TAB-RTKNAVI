#pragma once
#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEClient.h>
#include <BLERemoteCharacteristic.h>
#include <BLERemoteDescriptor.h>
#include <BLERemoteService.h>
#include <BLESecurity.h>
#include <Preferences.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <atomic>
#include "BleKeyInput.h"
#include "RuntimeConfig.h"

namespace blekey {
static QueueHandle_t events=nullptr;
static std::atomic<State> state{State::Off};
static std::atomic<int32_t> passkey{-1};
static std::atomic<bool> secured{false},accept{false};
static std::atomic<uint32_t> generation{0};
static std::atomic<uint16_t> keyboardHandle{0};
static Snapshot snapshot(){return {state.load(),passkey.load()};}
static void setState(State s,const char* msg){state.store(s);Serial.printf("[BLE] %s\n",msg);}
static void disarm(){
    accept.store(false); secured.store(false); generation.fetch_add(1);
    passkey.store(-1); keyboardHandle.store(0);
}
class Security:public BLESecurityCallbacks {
public:
    void onPassKeyNotify(uint32_t p) override {
        passkey.store(int32_t(p));
        Serial.printf("[PAIR] Enter %06lu on keypad, then Enter\n",(unsigned long)p);
    }
    uint32_t onPassKeyRequest() override {Serial.println("[PAIR] Unexpected passkey request");return 0;}
    bool onConfirmPIN(uint32_t) override {return false;}
    bool onSecurityRequest() override {return true;}
#if defined(CONFIG_NIMBLE_ENABLED)
    void onAuthenticationComplete(ble_gap_conn_desc* d) override {
        passkey.store(-1);
        secured.store(d&&d->sec_state.encrypted&&d->sec_state.bonded);
        if(d)Serial.printf("[PAIR] encrypted=%d authenticated=%d bonded=%d\n",d->sec_state.encrypted,d->sec_state.authenticated,d->sec_state.bonded);
    }
#elif defined(CONFIG_BLUEDROID_ENABLED)
    void onAuthenticationComplete(esp_ble_auth_cmpl_t d) override {
        passkey.store(-1);secured.store(d.success);
        Serial.printf("[PAIR] success=%d\n",d.success);
    }
#endif
};
static Security securityCallbacks;
class ClientEvents:public BLEClientCallbacks {
public:
    void onConnect(BLEClient*) override {}
    void onDisconnect(BLEClient*) override {
        disarm();state.store(State::Scan);
    }
};
static ClientEvents clientCallbacks;
static const BLEUUID HID((uint16_t)0x1812), REPORT((uint16_t)0x2A4D), REF((uint16_t)0x2908), MAP((uint16_t)0x2A4B);
template<class T> auto chars(T* s,int)->decltype(s->getCharacteristicsByHandle()){return s->getCharacteristicsByHandle();}
template<class T> auto chars(T* s,long)->decltype(s->getCharacteristics()){return s->getCharacteristics();}
// BLE callback only interprets HID and enqueues a small event. No UI, SD or network I/O.
static void notify(BLERemoteCharacteristic* c,uint8_t* p,size_t n,bool){
    if(!accept.load()||!secured.load()||c->getHandle()!=keyboardHandle.load())return;
    static Decoder decoder;
    static uint32_t previousGeneration=0;
    uint32_t g=generation.load();
    if(g!=previousGeneration){decoder=Decoder{};previousGeneration=g;}
    Key k=decoder.feed(p,n);
    if(k==Key::None)return;
    if(!accept.load()||g!=generation.load())return;
    Event e{k,millis(),g};
    if(xQueueSend(events,&e,0)!=pdTRUE)Serial.println("[BLE] Key queue full; ignored");
}
static bool poll(Event& e){
    while(events&&xQueueReceive(events,&e,0)==pdTRUE){
        if(accept.load()&&secured.load()&&state.load()==State::Ready&&fresh(e,millis(),generation.load()))return true;
    }
    return false;
}
static bool sameName(const String& s){return s.equalsIgnoreCase(rtkcfg::data.BLEKEY_NAME)||s.indexOf("TK-TBM023")>=0;}
static void task(void*){
    setState(State::Init,"Initialising P4/C6 BLE host");
    BLEDevice::init("Tab5-Keypad");
    auto* security=new BLESecurity();
    security->setCapability(ESP_IO_CAP_OUT);
    security->setAuthenticationMode(true,true,true);
    security->setPassKey(false);
    // 3.3.7 has no setForceAuthentication(). Secure GATT access triggers pairing.
    BLEDevice::setSecurityCallbacks(&securityCallbacks);
    auto* scan=BLEDevice::getScan();auto* client=BLEDevice::createClient();
    if(!scan||!client){setState(State::Failed,"Host creation failed");vTaskDelete(nullptr);return;}
    client->setClientCallbacks(&clientCallbacks);
    scan->setActiveScan(true);scan->setInterval(100);scan->setWindow(80);
    // Reuse the standalone test's saved address without touching AB/work-profile NVS.
    Preferences pref;bool prefOK=pref.begin("keypadtest",false);
    String remembered=prefOK?pref.getString("peer",""):"";
    while(true){
        disarm();xQueueReset(events);
        setState(State::Scan,"Scanning - hold NumLock 3-4s");
        BLEScanResults* results=scan->start(5,false);
        BLEAdvertisedDevice* target=nullptr;
        if(results)for(int i=0;i<results->getCount();i++){
            BLEAdvertisedDevice d=results->getDevice(i);
            String name=d.haveName()?d.getName().c_str():"";
            String addr=d.getAddress().toString().c_str();
            bool match=strlen(rtkcfg::data.BLEKEY_ADDRESS)?addr.equalsIgnoreCase(rtkcfg::data.BLEKEY_ADDRESS):
                sameName(name)||(remembered.length()&&addr.equalsIgnoreCase(remembered));
            if(match&&!target)target=new BLEAdvertisedDevice(d);
            Serial.printf("[SCAN] %s RSSI=%d name=%s\n",addr.c_str(),d.getRSSI(),name.c_str());
        }
        if(!target){scan->clearResults();vTaskDelay(pdMS_TO_TICKS(1000));continue;}
        String addr=target->getAddress().toString().c_str();
        setState(State::Connecting,"Connecting / pairing");
        bool ok=client->connect(target);
        delete target;scan->clearResults();
        if(ok&&client->isConnected()){
            Serial.println("[BLE] Discovering HID service");
            auto* hid=client->getService(HID);
            if(hid){
                // As in the verified test, read the report map to trigger any required security.
                auto* mapChar=hid->getCharacteristic(MAP);
                if(mapChar&&mapChar->canRead()){
                    auto value=mapChar->readValue();
                    Serial.printf("[HID] report map length=%u\n",(unsigned)value.length());
                }
                auto* list=chars(hid,0);
                if(list)for(auto& kv:*list){
                    auto* c=kv.second;
                    if(!c||!c->getUUID().equals(REPORT)||!c->canNotify())continue;
                    auto* desc=c->getDescriptor(REF);if(!desc)continue;
                    auto v=desc->readValue();
                    if(v.length()<2||(uint8_t)v[0]!=1||(uint8_t)v[1]!=1)continue;
                    keyboardHandle.store(c->getHandle());
                    c->registerForNotify(notify);
                    Serial.printf("[HID] Keyboard report id=1 handle=%04X; notification requested\n",c->getHandle());
                    break;
                }
            }
            // Fail closed: controls only after bond/encryption reported and correct input report selected.
            uint32_t waitAt=millis();
            while(client->isConnected()&&keyboardHandle.load()&&!secured.load()&&millis()-waitAt<30000)
                vTaskDelay(pdMS_TO_TICKS(100));
            if(client->isConnected()&&keyboardHandle.load()&&secured.load()){
                if(prefOK&&addr!=remembered){pref.putString("peer",addr);remembered=addr;}
                xQueueReset(events);setState(State::Ready,"Connected - keypad ready");accept.store(true);
                while(client->isConnected()&&secured.load())vTaskDelay(pdMS_TO_TICKS(100));
            }else Serial.println("[BLE] Missing keyboard report or encrypted bond");
        }
        disarm();xQueueReset(events);
        if(client->isConnected())client->disconnect();
        setState(State::Scan,"Disconnected - reconnecting");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
static bool begin(){
    if(events)return true;
    events=xQueueCreate(12,sizeof(Event));
    if(!events){state.store(State::Failed);return false;}
    if(xTaskCreate(task,"ble_keypad",12288,nullptr,2,nullptr)!=pdPASS){
        vQueueDelete(events);events=nullptr;state.store(State::Failed);return false;
    }
    return true;
}
}
