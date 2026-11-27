#include <ESP8266WiFi.h>
#include <WiFiUdp.h>
#include <Wire.h>

const char* const WIFI_SSID = "babydoll";
const char* const WIFI_PASSWORD = "12345679";
const uint16_t PICO_PORT = 80;
const uint16_t LOCAL_PORT = 4210;
const uint32_t SEND_INTERVAL_MS = 50;

// Leave this at zero to use the access point's DHCP gateway.
// If needed, enter the "IP address" printed by the Pico W.
const IPAddress PICO_IP_OVERRIDE(0, 0, 0, 0);

// Enable to send neutral packets and test the link without the MPU6050.
const bool WIFI_TEST_ONLY = false;
const uint8_t MPU_ADDRESS = 0x68;  // AD0 low. Use 0x69 if AD0 is high.

WiFiUDP udp;
IPAddress picoIP;
bool udpReady = false;
uint32_t lastSendMs = 0;
uint32_t lastStatusMs = 0;
bool ackReceived = false;
bool packetSent = false;
bool sensorReadFailed = false;

bool writeMpuRegister(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(MPU_ADDRESS);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

bool readAcceleration(float& x, float& y, float& z) {
  Wire.beginTransmission(MPU_ADDRESS);
  Wire.write(0x3B);  // ACCEL_XOUT_H
  if (Wire.endTransmission(false) != 0) {
    return false;
  }
  if (Wire.requestFrom(MPU_ADDRESS, static_cast<uint8_t>(6)) != 6) {
    return false;
  }

  // MPU6050 acceleration is signed, high byte first. Scale to m/s^2.
  const float scale = 9.80665f / 16384.0f;  // ±2 g range
  float axes[3];
  for (float& axis : axes) {
    const uint16_t highByte = static_cast<uint16_t>(Wire.read());
    const uint16_t lowByte = static_cast<uint16_t>(Wire.read());
    axis = static_cast<int16_t>((highByte << 8) | lowByte) * scale;
  }
  x = axes[0];  // Pico uses x for steering.
  y = axes[1];  // Pico uses y for throttle.
  z = axes[2];  // Pico prints z but does not use it to drive.
  return true;
}

bool connectUdp() {
  const IPAddress noAddress(0, 0, 0, 0);
  picoIP = PICO_IP_OVERRIDE == noAddress ? WiFi.gatewayIP() : PICO_IP_OVERRIDE;
  if (picoIP == noAddress) {
    Serial.println(F("No gateway. Set PICO_IP_OVERRIDE to the Pico W's printed IP."));
    return false;
  }
  if (!udp.begin(LOCAL_PORT)) {
    Serial.println(F("Could not open the ESP-01 UDP port."));
    return false;
  }
  Serial.print(F("Connected. Sending UDP to "));
  Serial.print(picoIP);
  Serial.println(F(":80"));
  lastStatusMs = millis();
  return true;
}

void setup() {
  Serial.begin(115200);
  Serial.println();

  if (!WIFI_TEST_ONLY) {
    Wire.begin(0, 2);  // GPIO0 = SDA, GPIO2 = SCL
    Wire.setClock(100000);
    while (!writeMpuRegister(0x6B, 0x00) ||  // Wake the MPU6050.
           !writeMpuRegister(0x1C, 0x00)) {  // Set acceleration range to ±2 g.
      Serial.println(F("MPU6050 not responding. Check wiring and I2C address."));
      delay(1000);
    }
  }

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print(F("Joining "));
  Serial.println(WIFI_SSID);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    if (udpReady) {
      udp.stop();
      udpReady = false;
      Serial.println(F("Wi-Fi disconnected. Waiting to reconnect."));
    }
    delay(10);
    return;
  }

  if (!udpReady) {
    udpReady = connectUdp();
    if (!udpReady) {
      delay(1000);
      return;
    }
    ackReceived = false;
    packetSent = false;
  }

  while (udp.parsePacket() > 0) {
    if (udp.remoteIP() == picoIP && udp.remotePort() == PICO_PORT &&
        udp.available() == 1 && udp.read() == 'A') {
      ackReceived = true;
    }
    while (udp.available() > 0) {
      udp.read();
    }
  }

  const uint32_t now = millis();
  if (now - lastSendMs >= SEND_INTERVAL_MS) {
    lastSendMs = now;
    float x = 0.0f, y = 0.0f, z = 9.80665f;

    if (WIFI_TEST_ONLY || readAcceleration(x, y, z)) {
      if (sensorReadFailed) {
        Serial.println(F("MPU6050 readings resumed."));
        sensorReadFailed = false;
      }
      char packet[48];
      const int length = snprintf(packet, sizeof(packet), "%.3f, %.3f, %.3f\n",
                                  static_cast<double>(x), static_cast<double>(y),
                                  static_cast<double>(z));
      if (length > 0 && length < static_cast<int>(sizeof(packet)) &&
          udp.beginPacket(picoIP, PICO_PORT)) {
        udp.write(reinterpret_cast<const uint8_t*>(packet), length);
        packetSent = udp.endPacket() == 1 || packetSent;
      }
    } else if (!sensorReadFailed) {
      // Stop sending so the Pico's existing 500 ms timeout stops the motors.
      Serial.println(F("MPU6050 read failed. Paused sending."));
      sensorReadFailed = true;
    }
  }

  if (now - lastStatusMs >= 1000) {
    if (ackReceived) {
      Serial.println(F("Pico W replied: A"));
    } else if (packetSent) {
      Serial.println(F("Sent UDP, but no reply from the Pico W."));
    }
    lastStatusMs = now;
    ackReceived = false;
    packetSent = false;
  }
  delay(1);
}
