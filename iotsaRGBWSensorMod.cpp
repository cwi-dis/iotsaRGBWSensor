#include "iotsa.h"
#include "iotsaRGBWSensorMod.h"
#include "iotsaConfigFile.h"
#include "Wire.h"
#include "veml6040.h"

VEML6040 sensor;

// VEML6040 I2C pins. App-only, single consumer -- no need for build_opt.h /
// build_flags; override at build time if a board wires it differently.
#ifndef IOTSA_VEML_SDA
#define IOTSA_VEML_SDA 19
#endif
#ifndef IOTSA_VEML_SCL
#define IOTSA_VEML_SCL 23
#endif

void IotsaRGBWSensorMod::configLoad() {
  IotsaConfigFileLoad cf("/config/rgbwsensor.cfg");
  cf.get("integrationInterval", integrationInterval, 320);
  _setInterval();
}

void IotsaRGBWSensorMod::configSave() {
  IotsaConfigFileSave cf("/config/rgbwsensor.cfg");
  cf.put("integrationInterval", integrationInterval);
}

// The integration interval, the same on the page and in the API. It is
// rounded to what the sensor can do (40, 80, ... 1280 ms). Open to everyone
// on the network: it is how you take a good reading, not how the device is
// set up. Returns true if the value asked for was rounded.
template<class Ctx> bool IotsaRGBWSensorMod::_args(Ctx& ctx) {
  iotsaController.extendCurrentMode();
  if (!ctx.arg("integrationInterval", integrationInterval, IotsaContext::Saved)) return false;
  uint32_t asked = integrationInterval;
  _setInterval();
  return integrationInterval != asked;
}

#ifdef IOTSA_WITH_WEB
void IotsaRGBWSensorMod::formHandler_args(IotsaWebContext& ctx) {
  if (_args(ctx)) ctx.feedback("Integration interval rounded to " + String(integrationInterval) + " ms.");
}

void IotsaRGBWSensorMod::formHandler_fields(IotsaWebContext& ctx) {
  if (ctx.includesSettings()) {
    IotsaWebContext::Form form(ctx, "Configure");
    ctx.showField("Integration interval (ms)", "integrationInterval", (int)integrationInterval, IotsaWebContext::Saved, "40, 80, 160, 320, 640 or 1280");
    return;
  }
  iotsaController.extendCurrentMode();
  _measure();
  if (error) {
    ctx.showStatus("Error", "error", "VEML6040 sensor not detected");
    return;
  }
  String message = "<p><a href='/rgbw'>Refresh</a></p>";
  if (r > 0.99 || g > 0.99 || b > 0.99) {
    message += "<p><em>Note:</em> Color channel over-exposed, decrease interval for better color results.</p>";
  } else
  if (r < 0.33 && g < 0.33 && b < 0.33) {
    message += "<p><em>Note:</em> Increasing interval may give better color results.</p>";
  } else
  if (w > 0.99) {
    message += "<p><em>Note:</em> W channel over-exposed. May mean lots of IR light.</p>";
  }

  message += "<p>RGBW counts: R=" + String(raw_r) + ", G=" + String(raw_g) + ", B=" + String(raw_b) + ", W=" + String(raw_w) + "<br>";
  message += "RGB intensities: R=" + String(r) + ", G=" + String(g) + ", B=" + String(b) + "<br>";
  uint32_t hexColor = ((int)(r*255) << 16) | ((int)(g*255) << 8) | ((int)(b*255));

  message += "Color 0x" + String(hexColor, 16)+ ": <svg width='40' height='40'><rect width='40' height='40' style='fill:#" + String(hexColor, HEX) + ";stroke-width:2;stroke:rgb(0,0,0)' /></svg>";
  float maxRGB = max(r, max(g, b));
  if (maxRGB == 0) maxRGB = 1;
  hexColor = ((int)(r/maxRGB*255) << 16) | ((int)(g/maxRGB*255) << 8) | ((int)(b/maxRGB*255));
  message += "Hue 0x" + String(hexColor, 16) + ": <svg width='40' height='40'><rect width='40' height='40' style='fill:#" + String(hexColor, HEX) + ";stroke-width:2;stroke:rgb(0,0,0)' /></svg><br>";

  message += "White intensity: W=" + String(w) + "<br>";
  message += "Color temperature: CCT=" + String(cct) + "<br>";
  message += "Ambient light level: " + String(lux) + "lux<br>";
  message += "(Integration interval: "+ String(integrationInterval) + "ms)</p>";
  ctx << message;
}
#endif // IOTSA_WITH_WEB

String IotsaRGBWSensorMod::info() {
  iotsaController.extendCurrentMode();
  String message = "<p>Built with RGBW sensor module. See <a href=\"/rgbw\">/rgbw</a>, or <a href=\"/api/rgbw\">/api/rgbw</a> for REST API.</p>";
  return message;
}

void IotsaRGBWSensorMod::setup() {
  Wire.begin(IOTSA_VEML_SDA, IOTSA_VEML_SCL);
  if(sensor.begin()) {
    configLoad();
    error = false;
    IFDEBUG IotsaSerial.println("VEML6040 sensor attached");
  } else {
    error = true;
    IFDEBUG IotsaSerial.println("VEML6040 sensor not found");
  }
}

void IotsaRGBWSensorMod::_setInterval() {
  uint8_t conf;
  if (integrationInterval <= 40) {
    integrationInterval = 40;
    conf = VEML6040_IT_40MS + VEML6040_AF_AUTO + VEML6040_SD_ENABLE;
  } else
  if (integrationInterval <= 80) {
    integrationInterval = 80;
    conf = VEML6040_IT_80MS + VEML6040_AF_AUTO + VEML6040_SD_ENABLE;
  } else
  if (integrationInterval <= 160) {
    integrationInterval = 160;
    conf = VEML6040_IT_160MS + VEML6040_AF_AUTO + VEML6040_SD_ENABLE;
  } else
  if (integrationInterval <= 320) {
    integrationInterval = 320;
    conf = VEML6040_IT_320MS + VEML6040_AF_AUTO + VEML6040_SD_ENABLE;
  } else
  if (integrationInterval <= 640) {
    integrationInterval = 640;
    conf = VEML6040_IT_640MS + VEML6040_AF_AUTO + VEML6040_SD_ENABLE;
  } else {
    integrationInterval = 1280;
    conf = VEML6040_IT_1280MS + VEML6040_AF_AUTO + VEML6040_SD_ENABLE;
  }
  sensor.setConfiguration(conf);
  nextReadingAvailable = millis() + oldIntegrationInterval + integrationInterval + 1;
  oldIntegrationInterval = integrationInterval;
}

void IotsaRGBWSensorMod::getHandler(IotsaApiContext& ctx) {
  iotsaController.extendCurrentMode();
  _measure();
  if (error) {
    ctx.error(503, "no sensor");
    return;
  }
  ctx.show("raw_r", raw_r);
  ctx.show("raw_g", raw_g);
  ctx.show("raw_b", raw_b);
  ctx.show("raw_w", raw_w);
  ctx.show("r", r);
  ctx.show("g", g);
  ctx.show("b", b);
  ctx.show("w", w);
  ctx.show("cct", cct);
  ctx.show("lux", lux);
  ctx.show("integrationInterval", integrationInterval);
}

void IotsaRGBWSensorMod::putHandler(IotsaApiContext& ctx) {
  _args(ctx);
}

void IotsaRGBWSensorMod::lateSetup() {
  name = "rgbw";
  api.setup("rgbw", true, true);
}

void IotsaRGBWSensorMod::_measure() {
  if (error) return;
  uint32_t now = millis();
  if (now < nextReadingAvailable) delay(nextReadingAvailable-now);
  raw_r = sensor.getRed();
  raw_g = sensor.getGreen();
  raw_b = sensor.getBlue();
  raw_w = sensor.getWhite();
  // In the dark W can be 0: no colour then, rather than NaN.
  r = raw_w ? (float)raw_r/raw_w : 0;
  g = raw_w ? (float)raw_g/raw_w : 0;
  b = raw_w ? (float)raw_b/raw_w : 0;
  w = (float)raw_w/65536.0;
  cct = (float)sensor.getCCT();
  lux = sensor.getAmbientLight();
  nextReadingAvailable = millis() + integrationInterval;
  IFDEBUG IotsaSerial.printf("raw_r=%d raw_g=%d raw_b=%d raw_w=%d r=%f g=%f b=%f w=%f cct=%f lux=%f\n", raw_r, raw_g, raw_b, raw_w, r, g, b, w, cct, lux);
}

void IotsaRGBWSensorMod::loop() {
}
