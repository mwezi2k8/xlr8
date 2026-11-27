<h1 align="center">
  <img alt="XLR8 bot" width="650" src="images/WhatsApp_Image_2026-11-28_at_1.05.34_AM.jpeg"><br>
  XLR8 Bot
</h1>

<h3 align="center">a 4 wheel bot you drive by tilting a handmade remote, with an ultrasonic mode and a line follower mode</h3>

<p align="center">raspberry pi pico w · L298N · ESP-01 + MPU6050 remote · HC-SR04 on a servo · 3 IR sensors · laser cut acrylic</p>

---

## why was it made?

it started as a fun idea. I had a Raspberry Pi Pico W lying in my room, borrowed some motors from friends and got the chassis cut in my college lab. after the RC part worked I added an ultrasonic sensor on a servo so it can look around and drive on its own, and 3 IR sensors so it can follow black tape. the full build log is in [JOURNAL.md](JOURNAL.md)

## see it move

| remote test | line follower |
| --- | --- |
| <a href="media/remote-test.mp4"><img width="260" alt="remote test" src="media/remote-test.gif"></a> | <a href="media/line-follower.mp4"><img width="260" alt="line follower" src="media/line-follower.gif"></a> |

click a gif for the full video. the first run is in [media/first-run.mp4](media/first-run.mp4)

## how it works

```
remote (in your hand)                       bot
MPU6050 --I2C--> ESP-01  ==WiFi / UDP==>  Pico W --> L298N --> 4 motors
                           "x, y, z"        |-- mode switch (GP21)
                    <== "A" (ack) ==        |-- HC-SR04 on an SG90 (ultrasonic mode)
                                            |-- 3 IR sensors (line follower mode)
```

- the Pico W makes its own WiFi network (`babydoll`, password `12345679`), so no router is needed
- the remote sends its tilt over UDP port 80 and the bot replies "A"
- tilt forward/back = throttle, tilt left/right = steering, mixed for 4 wheel differential drive
- a deadzone stops a shaky hand from moving the bot, a ramp makes it accelerate smoothly
- if the remote goes quiet for 500ms the motors stop
- the switch on GP21 changes between remote mode and the auto mode

## the bot

| front | top |
| --- | --- |
| <img width="380" alt="bot on track" src="images/photo6.jpeg"> | <img width="300" alt="bot top" src="images/WhatsApp_Image_2026-11-27_at_11.42.58_PM.jpeg"> |

- **chassis:** 5mm clear acrylic, laser cut, 14 x 19.5 cm, two plates
- **motors:** 4x 200rpm DC motors on metal brackets, both left motors and both right motors wired together onto the two L298N channels
- **wheels:** with rubber bands wrapped around them for grip
- **power:** 12V lithium battery kept near the middle for a centered center of mass, with a switch
- **brain:** Pico W on a breadboard, a second L298N gives the servo a stable supply

| Pico W pin | goes to |
| --- | --- |
| GP10 / GP11 / GP8 | L298N IN1 / IN2 / ENA (left) |
| GP12 / GP14 / GP9 | L298N IN3 / IN4 / ENB (right) |
| GP21 | mode switch |
| GP17 / GP18 | HC-SR04 TRIG / ECHO (`uvandremote.ino`) |
| GP19 | SG90 signal (`uvandremote.ino`) |
| GP17 / GP18 / GP19 | IR left / center / right (`anew.ino`, ultrasonic removed) |

take the ENA and ENB jumpers off the L298N or the speed control won't work

## the remote

| perfboard | finished remote |
| --- | --- |
| <img width="300" alt="remote front" src="images/mpu_front.jpg"> | <img width="300" alt="finished remote" src="images/WhatsApp_Image_2025-08-22_at_02.38.31_76c8ed9d.jpg"> |

3.7V lithium cell → switch → voltage regulator (3.3V) → ESP-01 (VCC + CH_PD) and MPU6050. the MPU6050 is on GPIO0 (SDA) and GPIO2 (SCL) of the ESP-01. every part sits in female berg pins so it can be swapped without desoldering

## schematics and chassis

| remote circuit | bot circuit |
| --- | --- |
| <img width="380" alt="remote schematic" src="images/WhatsApp_Image_2026-11-26_at_2.07.59_AM.jpeg"> | <img width="380" alt="bot schematic" src="images/WhatsApp_Image_2026-11-26_at_1.14.48_AM.jpeg"> |

| first chassis design | final chassis design |
| --- | --- |
| <img width="380" alt="chassis v1" src="images/image.png"> | <img width="380" alt="chassis final" src="images/image-2.png"> |

## firmware

| file | runs on | what it does |
| --- | --- | --- |
| `firmware/ESP01_PicoW_Controller` | ESP-01 | reads the MPU6050 and sends the tilt to the bot |
| `firmware/rasp` | Pico W | remote control only |
| `firmware/autoUV` | Pico W | ultrasonic obstacle avoidance on its own, no remote |
| `firmware/uvandremote` | Pico W | remote + ultrasonic mode on the GP21 switch |
| `firmware/anew` | Pico W | remote + 3 IR line follower on the GP21 switch |

### setup

1. Arduino IDE → Preferences → Additional Board Manager URLs, add
   `https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json` and
   `http://arduino.esp8266.com/stable/package_esp8266com_index.json`
2. install "Raspberry Pi Pico/RP2040" and "esp8266" from the Boards Manager
3. Pico W: hold BOOTSEL while plugging in the first time, then upload one of the bot sketches
4. ESP-01: flash with a USB adapter (GPIO0 to GND while powering up), upload `ESP01_PicoW_Controller.ino`
5. the WiFi name and password must be the same in both sketches

## files

| folder | what's inside |
| --- | --- |
| `firmware` | the remote code and the 4 bot sketches |
| `kicad` | remote and bot schematics |
| `cad` | chassis DXF files (`final_cut.dxf` is the one I used) |
| `images` | build photos and screenshots |
| `media` | test videos + gifs |
| `JOURNAL.md` | build journal |
| `BOM.csv` | parts list |

## bom

| part | qty | unit price (₹) | total (₹) | used for |
| --- | --- | --- | --- | --- |
| Raspberry Pi Pico W | 1 | 650 | 650 | bot brain + WiFi hotspot |
| L298N motor driver | 2 | 150 | 300 | motors + a stable supply for the servo |
| 200rpm DC gear motor | 4 | 250 | 1000 | drive |
| metal motor brackets | 4 | 40 | 160 | motor mounts |
| wheels (7 x 4 cm) + rubber bands | 4 | 80 | 320 | wheels with extra grip |
| 12V lithium battery pack | 1 | 950 | 950 | bot power |
| rocker switch | 3 | 15 | 45 | bot power, controller power, mode switch |
| 5mm acrylic sheet (laser cut) | 1 | 250 | 250 | chassis |
| breadboard | 1 | 40 | 40 | mounting the Pico W |
| HC-SR04 ultrasonic sensor | 1 | 70 | 70 | obstacle detection |
| SG90 servo | 1 | 110 | 110 | turning the ultrasonic sensor |
| IR sensor module | 3 | 40 | 120 | line follower |
| ESP-01 | 1 | 140 | 140 | controller WiFi |
| MPU6050 | 1 | 130 | 130 | controller tilt sensing |
| 3.3V regulator module | 1 | 40 | 40 | controller power |
| 3.7V lithium cell + holder | 1 | 230 | 230 | controller battery |
| perfboard | 1 | 40 | 40 | controller board |
| female berg strips | 2 | 20 | 40 | ESP-01 / MPU6050 / regulator sockets |
| jumper wires | 1 | 100 | 100 | wiring |
| screws, nuts, double sided tape | 1 | 60 | 60 | assembly |
| **total** | | | **₹4,795** | |

same list in [BOM.csv](BOM.csv)
