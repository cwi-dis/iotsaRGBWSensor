#ifndef _IOTSARGBWSENSORMOD_H_
#define _IOTSARGBWSENSORMOD_H_
#include "iotsa.h"
#include "iotsaApi.h"

class IotsaRGBWSensorMod : public IotsaModule {
public:
  using IotsaModule::IotsaModule;
  void setup() override;
  void lateSetup() override;
  void loop() override;
  String info() override;
  void configLoad() override;
  void configSave() override;
protected:
  void getHandler(IotsaApiContext& ctx) override;
  void putHandler(IotsaApiContext& ctx) override;
#ifdef IOTSA_WITH_WEB
  String webTitle() override { return "RGBW sensor"; }
  void formHandler_args(IotsaWebContext& ctx) override;
  void formHandler_fields(IotsaWebContext& ctx) override;
#endif
  template<class Ctx> bool _args(Ctx& ctx);
  void _measure();
  void _setInterval();
  bool error;
  int raw_r;
  int raw_g;
  int raw_b;
  int raw_w;
  float r;
  float g;
  float b;
  float w;
  float cct;
  float lux;
  uint32_t integrationInterval = 320;
  uint32_t oldIntegrationInterval = 320;
  uint32_t nextReadingAvailable = 0;
};

#endif
