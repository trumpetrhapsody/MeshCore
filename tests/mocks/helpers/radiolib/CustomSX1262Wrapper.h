#pragma once
#include <stdint.h>
#include <vector>
#define RADIOLIB_ERR_NONE 0
#define MESH_DEBUG_PRINTLN(...) do {} while(0)
#define SHUTDOWN_REASON_LOW_VOLTAGE 0x4C
#define SHUTDOWN_REASON_BOOT_PROTECT 0x42
extern uint32_t fakeMillis;
inline uint32_t millis(){return fakeMillis;}
namespace mesh { struct MainBoard { uint16_t mv=4000; uint8_t reason=0; unsigned reads=0; uint8_t getShutdownReason(){return reason;} uint16_t getBattMilliVolts(){++reads;return mv;} }; }
struct CustomSX1262 { int16_t error=0; int8_t power=22; std::vector<int> calls; int16_t setOutputPower(int8_t p){calls.push_back(100+p);if(!error)power=p;return error;} };
class CustomSX1262Wrapper { protected: CustomSX1262* _radio;mesh::MainBoard* _board;void idle(){_radio->calls.push_back(1);} public: CustomSX1262Wrapper(CustomSX1262& r,mesh::MainBoard& b):_radio(&r),_board(&b){} virtual void loop(){_radio->calls.push_back(2);} virtual bool startSendRaw(const uint8_t*,int){_radio->calls.push_back(3);return true;} };
