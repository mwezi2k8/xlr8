# XLR8 bot

Total time spent : 68.6 hrs (scaled estimate)

---

### JOURNAL #1 Why we made the bot?

We wanted to build the bot because it was a fun idea and we had some great resources that we can work with. I had a Raspberry Pi Pico W lying in my room and I thought of making this bot. I gathered some more parts, like some motor that I borrowed from my friends and chassis that I got cut in my college lab.

It was just a fun idea that I wanted to build because it's always cool to build an RC car and it's fun to play with. Also I added the ultrasonic and IR sensors after making the bot because it was a great upgrade. The ultrasonic gives it eyes to look around and it feels like the bot now has eyes. The IR makes it so that it follows the line, which makes it great to play with and have fun by making shapes with tape (black tape), and then the bot follows it.

---

### JOURNAL #2 Ideating and researching the components and design

Time spent : 2.5 hrs

I started with the Raspberry Pi Pico W that I had. Then I started looking for other components that I would need. After researching and doing some budget calculations that I could allow, I landed on the following parts that I used for the RC bot.

Also there were some parts that I borrowed so they would most likely not be the best parts to use in the scenario. But that's what I had and I had to work with it. These are the following parts :

| Parts | Uses |
| --- | --- |
| MPU6050 | Used to track the gyro movements of the remote. |
| ESP01 | Used to send the signals from the remote to the bot |
| Raspberry Pi Pico W | The main brain of the bot |
| Motor(200rpm) | The motors used in the bot |
| L298N | Motor controller on the board used to control the motors |

---

### JOURNAL #3 Designing the circuit of remote

Time spent : 2.5 hrs

The main part of designing the circuit was to find out how to connect the MPU6050 to the ESP01 and to send the signals to the remote. While designing the circuit I also added a buck converter to give a steady 3.3 V supply to the MPU6050 and ESP01 because I was going to use a 3.7 V lithium battery, which would not be a stable source. I designed the circuit on KiCad first.

Here is the KiCad screenshot of the circuit that I made.

<img width="500" alt="WhatsApp Image 2026-11-26 at 2.07.59 AM.jpeg" src="images/WhatsApp_Image_2026-11-26_at_2.07.59_AM.jpeg" />

Here is the file of the KiCad that I made.

[ESP01_MPU6050.kicad_sch](kicad/ESP01_MPU6050.kicad_sch)

---

### JOURNAL #4 Testing the circuit on the breadboard

Time spent : 2.5 hrs

After designing the circuit in KiCad, I used a breadboard first to test the circuit so as to find out if all my components are working. Also this helped me to test the circuit in real life for the first time. This was helpful before soldering because this helped in altering the connections and making some changes, which would not be possible after soldering.

---

### JOURNAL #5 Placing the components on the perfboard

Time spent : 4.3 hrs

After testing the circuit on the breadboard, I soldered the circuit on the perfboard. For soldering the components on the perfboard, i first marked the position of the MPU6050 and soldered 8 female berg pins in a straight line on the board so that i can remove the the components if needed later.

<img width="500" alt="mpu_front.jpg" src="images/mpu_front.jpg" />

<img width="500" alt="mpu_back.jpg" src="images/mpu_back.jpg" />

After that I soldered the berg pins for the ESP01 in a pattern of 4 by 2, keeping the distance for connections of all the ports of both MPU6050 and ESP01. Also during the soldering I had to redo a lot of soldering and de solder a lot of pins that got short circuited in the process

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.02_c5526a55.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.02_c5526a55.jpg" />

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.02_23a1e66c.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.02_23a1e66c.jpg" />

after adding the pins for esp01 i also added 2 berg pins for the pins of VOUT(+) and VOUT(-) for the voltage regulator on the left side.

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.04_e7752e5f.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.04_e7752e5f.jpg" />

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.04_78461c97.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.04_78461c97.jpg" />

I also add the 2 berg pins on the right leaving a space of 2 by 8 in between the pins of the regulator.

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.05_6a809f2e.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.05_6a809f2e.jpg" />

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.05_a63fce44.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.05_a63fce44.jpg" />

After this all the berg pins for all the components were this allowed me to change the components afterwards without needing to desolder the components from the board.

---

### JOURNAL #6 Making the connection on the perfboard

Time spent : 6.2 hrs

Then I started connecting the ports of all the components to complete the circuit. First I connected the GND terminal of MPU to that of esp. During this I had to be very careful to not add more solder than needed. I had to remove the solder many times while making the connections because it might short circuit the other connections. 

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.07_b180f4c0.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.07_b180f4c0.jpg" />

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.20_6894ed32.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.20_6894ed32.jpg" />

After making the connection I verfied the connection with DMM connector mode. I connected the SCL terminal of the MPU to the GPIO2 pin of the ESP01. During this I had to be very careful that I do not short circuit this with the GND connection I made earlier.

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.22_e7c20ce1.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.22_e7c20ce1.jpg" />

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.22_39349919.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.22_39349919.jpg" />

After this I double checked the connection making sure that I had not short circuited it using the DMM. After this I connected the SDA terminal of MPU to the GPI00 pin of esp making sure not to short circuit with other connections.

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.23_7e81823e.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.23_7e81823e.jpg" />

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.23_f2bf834b.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.23_f2bf834b.jpg" />

While double checking the connection, my DMM broke. The terminal where I connected to check the connections came out of the wire and got disconnected. So I had to borrow my friend’s DMM to check the connection then I proceeded further using him DMM. 

After this I made the connection of VCC of MPU to the VOUT(+) of the voltage regulator. This was easier than the above connections as there were less chances of this getting short circuited than previous connections.

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.24_3710b972.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.24_3710b972.jpg" />

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.24_c920e505.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.24_c920e505.jpg" />

I also double checked the above connection with the DMM then I soldered the GND terminal of MPU to the VOUT(-) of the regulator making sure not to short circuit this to the VCC connection.

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.24_cbf4a1ab.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.24_cbf4a1ab.jpg" />

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.25_c8a5721c.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.25_c8a5721c.jpg" />

I checked with the DMM and made the connection of VOUT(+) to the ESP01, VCC and CH_PD pins short circuiting both the pins of ESP and then connecting it to the voltage regulator.

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.25_081996d7.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.25_081996d7.jpg" />

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.26_0a5c0330.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.26_0a5c0330.jpg" />

After this connection of all the components were done and only the connection for the  battery and switch to the VIN pins of the voltage regulator was remaining. I added the battery holder to the board using double sided tape then The red terminal of the holder goes to the VIN(+) and black to the VIN(-).

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.27_d936d6d7.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.27_d936d6d7.jpg" />

Before connecting the holder, I added a switch on the black wire. i soldered the connection so that the connection is strong and does not break.

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.28_a8dab598.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.28_a8dab598.jpg" />

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.28_5a129f13.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.28_5a129f13.jpg" />

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.28_0b6fb98f.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.28_0b6fb98f.jpg" />

I also added the switch to the perfboard using double sided tape making sure the connections are soldered and strong.

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.30_4eef6c94.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.30_4eef6c94.jpg" />

I then connected the battery terminals to the voltage regulator.

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.31_0180c2ad.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.31_0180c2ad.jpg" />

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.31_f5e3aa87.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.31_f5e3aa87.jpg" />

This is the final photograph of the remote after with I added male berg pins to the MPU6050 and voltage regulator and installed it on the remote along with ESP01 and battery.

<img width="500" alt="WhatsApp Image 2025-08-22 at 02.38.31_76c8ed9d.jpg" src="images/WhatsApp_Image_2025-08-22_at_02.38.31_76c8ed9d.jpg" />

---

### JOURNAL #7 Designing the chassis

Time spent : 4.3 hrs

I designed the chassis of the bot where I would fix all the components of the bot like the motors, breadboard with all the connections, battery and all other components.

I first started the design of a chassis with rounded corners. I left holes for screws for the brackets that would go where the motor would be fixed and added a pill-shaped hole in the middle of the board for the wires to go down to the motors from the motor driver (which would be placed on the top). 

<img width="500" alt="image.png" src="images/image.png" />

The design I created was 14 by 19.5, which was okay for the bot, as the motor and the wheels would also be added so the width would increase afterwards. It will be around squarish or a bit wider with the wheels on because the wheels were 7 x 4 so they would add 4 cm on both sides (which would increase the length from 14 to around 22 or 23).

After this I added a second design on the right side so that I can create a file with two designs of the same type to be cut from a single acrylic sheet because I thought that I would use this to build a double-decker board where my components will be sandwiched between the two layers.

<img width="500" alt="image.png" src="images/image-1.png" />

I have also attached these files here. The cut 1is the single one and the cut 2 is the double file.

[Cut 1.dxf](cad/Cut_1.dxf)

[Cut 2 .dxf](cad/Cut_2_.dxf)

After making this design I thought that the hole in the center was too big for the wires. I can make it smaller so that the center of mass would not shift. The center of mass could shift because the mass at the center was not that much so I just added the hole to be a circle rather than the pill shape, which was, I guess, better.

Also I added four more holes on the four corners so that the two plates can be screwed together using those holes. The other holes are for the brackets that would be where the motors are placed.

<img width="500" alt="image.png" src="images/image-2.png" />

This is the final file I used for my bot.

[final_cut.dxf](cad/final_cut.dxf)

---

### JOURNAL #8 Lasercutting the chasssis

Time spent : 1.2 hrs

I then cut the chassis from the acrylic sheet which was 5mm in thickness. I decided to use the acrylic rather than metal or other things because it is lighter than the metal and also it looks aesthetic and  cool for the chassis to be transparent.

---

### JOURNAL #9 Making the circuit of the bot

Time spent : 4.3 hrs

After cutting the chassis I started designing the circuit of the main board. I made the connections of the motor driver to the Raspberry Pi Pico W, along with the motors to the motor driver, and how the battery connects to the Raspberry Pi Pico W and the motor driver.

I designed the whole circuit on KiCad. This is a screenshot of KiCad and also the file of the KiCad schematic.

<img width="500" alt="WhatsApp Image 2026-11-26 at 1.14.48 AM.jpeg" src="images/WhatsApp_Image_2026-11-26_at_1.14.48_AM.jpeg" />

[Bot_Circuit (1).kicad_sch](Bot_Circuit_(1).kicad_sch)

---

### JOURNAL #10 Testing the circuit on the breadboard

Time spent : 4.3 hrs

After making the schematics I started making the circuit that I made on KiCad on an actual breadboard with actual components. I connected the ports of the motor driver with the Raspberry Pi Pico W and also checked it. I also connected the power source, the 12 V lithium battery that I am going to use with the bot.

to make the connections very carefully because if the connections were not right, it might fry the Raspberry Pi Pico, which I only had one of. I made the connections very carefully, following the schematic that I had drawn. After connecting the power supply everything was good. My Raspberry Pi Pico was glowing so it was all good.

---

### JOURNAL #11 The Assembling of bot

Time spent : 7.4 hrs

After making the schematic and after making the circuit on the breadboard, I started assembling the board, which started with taking the chassis and adding the four metal brackets on the four sides of the chassis. Then I added motors and then the wheels.

I was then deciding how to add the circuit on the chassis. After some brainstorming I just added the breadboard itself on the chassis with the Raspberry Pi Pico on it and the motor driver as a separate component on the chassis, which I added using double-sided tape. Also I added the battery using double-sided tape because I have not made any brackets for the battery before on the chassis. I made the connections with it. I also added a switch using double-sided tape on the chassis.

It took me some time because I misplaced the brackets. The brackets were in the opposite direction so I had to unscrew all of them again and then rescrew all of them. It took me double the time to add the wheels, after which I added rubber bands on the wheels for extra grip.

I also soldered the motor wires together and connected them to the motor driver, which I had not soldered earlier during my connections with the breadboard. I soldered the wires and then taped them so that they might not short circuit with each other. Both the right-side motors were soldered together and then connected to the motor driver and both the left-side motors were soldered together and then connected to the motor driver.

I added a battery on the back side of the bot and kept it as centered as I could so that the center of mass didn't exceed it on a single side of the board. Also I placed the breadboard a little to the right and the battery a little to the left so that the center of mass would remain somewhat centered in the bot. This also helped in maintaining the center of gravity of the bot.

<img width="500" alt="photo.jpeg" src="images/photo.jpeg" />

<img width="500" alt="photo2.jpeg" src="images/photo2.jpeg" />

<img width="500" alt="photo4.jpeg" src="images/photo4.jpeg" />

<img width="500" alt="photo 5.jpeg" src="images/photo_5.jpeg" />

This was the final look of my bot after assembling the bot.

<img width="500" alt="WhatsApp Image 2026-11-27 at 11.42.58 PM.jpeg" src="images/WhatsApp_Image_2026-11-27_at_11.42.58_PM.jpeg" />

---

### JOURNAL #12 Writing the code for the bot and the remote (communication part)

Time spent : 3.7 hrs

After the successfully making the circuit on bread board and completing the assembly of chassis it was time to move toward the most crucial part of the project to make it all sync together and function which was to be controlled by the microcontroller, hence to programme our microcontroller Raspberry Pi Pico W, for which I used the Arduino IDE software available, then I proceeded towards the installation of all the required libraries for coding, like Wifi, UDP and mathematical libraries, after the installation, I started to write the code, in which I defined Wifi credential and communication port. Wrote the logic and function and then after writing the logics and function I gone for configuring the GPIO pins for L298N motor driver, configured PWM frequency and resolution for speed control. Then the next Part was establishment of proper Connection for communication between the bot and the controller, for which I Configured Pico W as a wifi access point to establish wireless connection with ESP-01 Implented UDP packet reception and acknowledegement.

After this I wrote the code of ESP, which gives the reading of the MPU6050 to the Raspberry Pi Pico through Wifi in the desired format that I wanted. I used it in the Raspberry Pi Pico for controlling the motor driver, which I used to control the motor driver and the motors, and in the code head.

Also we added a very funny name to the Wi-Fi that was "Babydoll" and made it password "12345679". It was funny.

[ESP01_PicoW_Controller.ino](firmware/ESP01_PicoW_Controller/ESP01_PicoW_Controller.ino)

<img width="500" alt="IMG_6656.jpg" src="images/IMG_6656.jpg" />

---

### JOURNAL #13 Writing the code for the bot (Controlling Part)

Time spent : 4.9hrs

The code is now capable of communication but now need to use the received data for appropriate output, for which I developed the Throttle and Steering calculation using the pitch and roll, then too implemented the separate controls for both side of motors, after that while watching the functioning of the mpu and the response I got to add the Deadzone filtering and speed limitation and then finally implantation of forward, reverse and turning operation was done and I too used PWM signals to regulate motor speed, added smooth acceleration using the ramp control. Now the this all combined made a basic code that would run the bot, so now it was the time to test it. I used the principle of four wheel differential drive on the bot.

The final code of the Raspberry Pi Pico that I uploaded and used at the start was this.

[rasp.ino](firmware/rasp/rasp.ino)

[WhatsApp Video 2026-11-28 at 12.13.03 AM.mp4](media/first-run.mp4)

---

### JOURNAL #14 Testing the code and callibrating it with the remote

Time spent : 2.5 hrs

After Powering on the bot and the controller after sometime the connection was established then, slowly movement of controller made the bot moved, after that time of use found out an issue fixed that one by implementation of 500 ms communication timeout and also added automatic motor shutdown during the connection loss, also got error and the controller tilted left it goes right, which issue was then resolved by interchanging the connection as it was easy rather than changing the code, also fixed some of the communication issues and then the basic working of bot was ready with properly synced controlling with use of deadzone to avoid the error caused by the movements of the hands. This task was very frustrating as every time I had to change some variables, then re-upload the code, then re-test it. Then again some other problem would arrive, for which I had to again change the code and then re-upload it to the board. It was very tiring on my side. I changed some variables, some values of the variables, and added some new variables, after which the bot was working fine and my final code was ready. 

[vid3.mp4](media/remote-test.mp4)

---

### JOURNAL #15 Adding ultrasonic sensor and servo to the bot

Time spent : 9.3 hrs

After my basic bot was ready and was working fine with the remote, I had some extra time so I thought of adding the ultrasonic sensor and servo to the bot. It would make my bot autonomous and my bot could run on its own without my help.

I started with the connections of the ultrasonic sensor and servo to the bot. After testing the circuit I found out that the servo was not rotating to the full extent of the angle that I ordered in the code. I added another motor driver on the board so that the servo would be powered by the motor driver and it would get a stable current, as a servo pulls higher current than the Raspberry Pi Pico was able to provide earlier.

After that I added the ultrasonic and servo code. First I added autonomous code for the servo, which would not include a remote. After that I changed the code and added code that allowed me to use both ultrasonic and remote with a switch on the board. Powering on the switch would turn the board into autonomous ultrasonic mode and powering it off would bring it back to the remote mode, where I will control the bot.

This was the thing that I did in the ultrasonic part. It was working fine and it was really nice to see it move on its own.

 The bot was really looking cool. The ultrasonic sensor was like the voice of the bot and how the ultrasonic moved was like it was looking left and right on its own and finding its way around the room. It was really nice to see the bot moving on its own like that. It was also very cool. 

This is both the codes:

1. The autonomous UV code

[autoUV.ino](firmware/autoUV/autoUV.ino)

1. The code of the UV with the remote added into it, with the GPIO pin that I used as a switch to turn it off and on

[uvandremote.ino](firmware/uvandremote/uvandremote.ino)

<img width="500" alt="WhatsApp Image 2026-11-28 at 1.05.41 AM.jpeg" src="images/WhatsApp_Image_2026-11-28_at_1.05.41_AM.jpeg" />

<img width="500" alt="photo6.jpeg" src="images/photo6.jpeg" />

<img width="500" alt="WhatsApp Image 2026-11-28 at 1.05.34 AM.jpeg" src="images/WhatsApp_Image_2026-11-28_at_1.05.34_AM.jpeg" />

---

### JOURNAL #16 Adding IR sensors

Time spent : 8.7 hrs

After adding the ultrasonic sensor and the bot was moving on its own, I thought of adding an IR sensor so that my bot would be a line-following bot.

I have seen those videos on Instagram where cool line-following bots were racing around. I always wanted to make one and now I was making a bot. I also had borrowed some IR sensors from my friend so I added three IR sensors on the bot: one in the middle, one on the left, and one on the right, with all signals, what all the connections, the ground pin, the VCC pin, and the signal pin of the ultrasonic.

I also calibrated each of the sensors on its own so that it would detect the black line and emit the signal at that time and not emit the signal when it does not see black. I also made the connections of the IR sensor. I wrote the code of the IR plus remote, removing the servo so that the servo was not involved.

I also followed the same logic I followed in the UV plus remote code: I added a GPIO pin as a switch, which allowed me to turn off and on the IR mode light. It was pretty tiring to calibrate the IR sensor. It was really moving because it was pretty cool seeing the bot follow the line and follow some random shapes that we have drawn on the track, giving a track of some random shapes that we have drawn. It was really cool to see that working on its own.

This is the IR code, IR plus remote code that I used.

[anew.ino](firmware/anew/anew.ino)

[vid2.mp4](media/line-follower.mp4)
