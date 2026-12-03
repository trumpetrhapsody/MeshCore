#include <cassert>
#include <cstdio>
#include <cstdint>
#include "Rak3401TxPowerWrapper.h"
uint32_t fakeMillis=0;
using Policy = RakTxPowerPolicy<RAK3401_TX_DERATE_MV, RAK3401_TX_RESTORE_MV,
                                RAK3401_TX_ECONOMY_DBM, RAK3401_TX_RESTORE_MS>;
static unsigned checks=0;
#define CHECK(x) do { ++checks; assert(x); } while(0)
int main() {
  Policy p;
  CHECK(p.effectivePower(22)==13);
  p.update(0,4000); CHECK(!p.economy()); CHECK(p.effectivePower(22)==22);
  p.update(500,3701); CHECK(!p.economy());
  p.update(1000,3700); CHECK(p.economy()); CHECK(p.effectivePower(22)==13);
  p.update(1500,3849); CHECK(p.economy());
  for (uint32_t t=2000;t<302000;t+=500) {p.update(t,3850); CHECK(p.economy());}
  p.update(302000,3850); CHECK(!p.economy());
  p.update(302500,3700); CHECK(p.economy());
  p.update(303000,3850); p.update(603000,3900); CHECK(p.economy());
  for(uint32_t t=603500;t<=903000;t+=500)p.update(t,3900);
  CHECK(!p.economy());
  p.update(903500,0); CHECK(p.economy());
  p.update(904000,65535); CHECK(p.economy());
  p.setEnabled(false); CHECK(p.effectivePower(22)==22);
  p.update(904500,3700); p.setEnabled(true); CHECK(p.effectivePower(22)==13);
  // Exhaust the entire int8_t domain, even values the real CLI will reject.
  for(int i=-128;i<=127;i++) {const int8_t v=static_cast<int8_t>(i);CHECK(p.effectivePower(v)==(i>13?13:i));CHECK(p.effectivePower(v)<=v);}
  p.setEnabled(false);for(int i=-128;i<=127;i++){int bounded=i>22?22:i;CHECK(p.effectivePower(static_cast<int8_t>(i))==bounded);}
  for(unsigned mv=0;mv<=4500;mv++){Policy fresh;fresh.update(1,mv);CHECK(fresh.economy()==(mv<3850||mv>4300));Policy recovery;recovery.update(1,mv,true);CHECK(recovery.economy());}
  Policy rollover;uint32_t t=UINT32_MAX-10000;rollover.update(t,3700);t+=500;rollover.update(t,3850);for(unsigned i=1;i<=600;i++)rollover.update(t+i*500,3850);CHECK(!rollover.economy());
  Policy noisy;noisy.update(0,3700);for(uint32_t t2=500;t2<=900000;t2+=500){noisy.update(t2,t2%10000==0?3849:3900);CHECK(noisy.economy());}
  RakTxPowerPolicy<3750,3850,13> custom;custom.update(0,4000);custom.update(1,3751);CHECK(!custom.economy());custom.update(2,3750);CHECK(custom.economy());
  std::printf("PASS: %u policy checks\n",checks); checks=0;
  mesh::MainBoard board;CustomSX1262 radio;Rak3401TxPowerWrapper wrapper(radio,board);uint8_t packet=0;
  CustomSX1262Wrapper* base=&wrapper;
  CHECK(base->startSendRaw(&packet,1));CHECK((radio.calls==std::vector<int>{3}));
  radio.calls.clear();board.mv=3700;fakeMillis=500;base->loop();CHECK((radio.calls==std::vector<int>{2}));CHECK(radio.power==22);CHECK(wrapper.effectivePower()==13);
  radio.calls.clear();CHECK(base->startSendRaw(&packet,1));CHECK((radio.calls==std::vector<int>{1,113,3}));CHECK(radio.power==13);
  radio.calls.clear();CHECK(base->startSendRaw(&packet,1));CHECK((radio.calls==std::vector<int>{3}));
  wrapper.setTxPower(10);CHECK(radio.power==13);CHECK(wrapper.effectivePower()==10);
  radio.calls.clear();CHECK(base->startSendRaw(&packet,1));CHECK((radio.calls==std::vector<int>{1,110,3}));CHECK(radio.power==10);
  wrapper.setTxPower(8);radio.error=-1;radio.calls.clear();CHECK(!base->startSendRaw(&packet,1));CHECK((radio.calls==std::vector<int>{1,108}));CHECK(wrapper.lastPowerError()==-1);CHECK(wrapper.appliedPower()==10);
  radio.error=0;radio.calls.clear();CHECK(base->startSendRaw(&packet,1));CHECK((radio.calls==std::vector<int>{1,108,3}));CHECK(wrapper.appliedPower()==8);
  wrapper.setTxPower(22);wrapper.setDerating(false);CHECK(wrapper.effectivePower()==22);CHECK(base->startSendRaw(&packet,1));CHECK(radio.power==22);
  wrapper.setDerating(true);CHECK(base->startSendRaw(&packet,1));CHECK(radio.power==13);
  board.mv=3850;fakeMillis=1000;base->loop();for(unsigned i=1;i<=600;i++){fakeMillis=1000+i*500;base->loop();}CHECK(wrapper.effectivePower()==22);CHECK(radio.power==13);CHECK(base->startSendRaw(&packet,1));CHECK(radio.power==22);
  // A voltage change after the periodic sample must still cap the next packet.
  board.mv=3700;CHECK(base->startSendRaw(&packet,1));CHECK(radio.power==13);
  for(int i=-9;i<=13;i++){wrapper.setTxPower(static_cast<int8_t>(i));CHECK(base->startSendRaw(&packet,1));CHECK(radio.power==i);CHECK(wrapper.requestedPower()==i);}
  mesh::MainBoard recovered;recovered.reason=SHUTDOWN_REASON_LOW_VOLTAGE;recovered.mv=3900;CustomSX1262 r2;Rak3401TxPowerWrapper w2(r2,recovered);CHECK(w2.startSendRaw(&packet,1));CHECK(r2.power==13);
  mesh::MainBoard invalid;invalid.mv=0;CustomSX1262 r3;Rak3401TxPowerWrapper w3(r3,invalid);CHECK(w3.startSendRaw(&packet,1));CHECK(r3.power==13);
  std::printf("PASS: %u mocked radio-wrapper checks\n",checks);
}
