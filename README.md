# GateTimer | Portable IR timer for hovercraft practice

**Rev C is in development.** The first five bare boards have been approved for fabrication. I’ll assemble one timer and check it against video before offering kits for sale. Pricing and availability are still open.

[Rev C setup](docs/rev-c.md) · [Firmware](code/) · [Prototype photos](gallery/) · [Print the mount](#print-the-final-mount) · [Test plan](#checking-the-measurement)

## Why I built it

My first timer used a single photogate at the finish. I pressed a button to start the clock as I launched the hovercraft. I couldn’t get that press consistent from run to run. If I pressed it a tenth of a second late, the timer would show a run a tenth of a second faster, even if the hovercraft did exactly the same thing.

That made it hard to tell whether a small adjustment to my hovercraft’s propulsion timer actually helped. My plan is to give the start line its own photogate.

[Rev C prototype update](#rev-c-track-timer) · [Arduino Uno wiring](#code-and-wiring)

## How simple is a photogate timer?

Each gate is just an infrared emitter aimed at a receiver across the track. When the hovercraft gets between them, it blocks the beam. With two gates and one clock, the whole timing calculation is a subtraction.

1. Record the time when the hovercraft breaks the start beam.
2. Record the time when it breaks the finish beam.
3. Subtract the start time from the finish time to get the run time.

I can check that sequence by walking down the track and blocking each beam with my hand before I even turn on the hovercraft. The important part is getting both beams to pick up the same rigid part of the craft. If one gate catches the skirt and the other catches the chassis, I’m measuring between two different points on the hovercraft.

## The onboard timing PCB I developed with Tektite

In July 2026, I approached Tektite about developing a hovercraft kit. My first design used voltage regulation to adjust motor speed. At practice, though, the question I kept coming back to was how far to turn the knob if I finished a little too early on a new surface.

Tektite and I came up with a resistor-capacitor (RC) timer together. I adapted my hovercraft layout around the circuit and mounted the printed circuit board (PCB) above the lift motor. My personal 3.1 build and Tektite’s kit have separate CAD designs.

The propulsion motor starts out pulsing. Turning the potentiometer changes the resistance in the timing circuit, which changes how long it takes the capacitor voltage to reach the switching threshold. At that point, the motor switches to full power. **The knob sets how long the pulsing lasts. The photogates measure how long the whole run takes.**

In testing, I saw the hovercraft cover much of the track before it reached full power. That’s why an extra tenth of a second of pulsing doesn’t automatically add a tenth to the finish time. I wanted a way to measure that relationship on different surfaces without my reaction time getting mixed into the results.

[See the mounted PCB](https://github.com/AnshulM214/hovercraft-2027#mounting-the-timing-pcb) · [See my calibration results](https://github.com/AnshulM214/hovercraft-2027#how-predictable-was-the-adjustment)

## Rev C track timer

*December 2026 · Board files approved · Assembly and track testing pending*

GateTimer is the first PCB I designed entirely on my own. I wanted to be able to unplug the gates, pack up the track and put everything back together without tracing jumper wires across a breadboard. I designed a 90 × 84 mm board around a Waveshare RP2040-Zero. Each gate has its own spring terminal for bare wires. The 16×2 LCD keeps the last time visible, so I can read it at the track without opening my laptop.

**The planned kit leaves the IR sensors up to the builder.** A button start needs one compatible emitter and receiver pair at the finish. Automatic timing needs a second pair at the start. I want to test both pairs across the full 40–50 cm width of my track before recommending a setup.

### From layout to bare boards

![Rev C component side with white labels and the solder side viewed from the back](assets/pcb/rev-c-board.jpg)

*I rendered both sides from the Gerber and drill files. The view on the right shows the board flipped over, so the USB-C footprint moves to the right.*

The big white rectangle in the middle marks where the LCD will sit. That left two strips of board space I could reach with the display installed. I put the sensor connections and contrast adjustment along the top, with the USB-C port and both buttons along the bottom. That way I can disconnect the track wiring without lifting the screen.

### What I’ll test first

![Rev C assembly with the header and level shifter exposed on the left and the 16×2 LCD fitted on the right](assets/pcb/rev-c-assembly.jpg)

*Assembly mockup with simplified components and a simulated LCD readout. I still need to check the fit on the first board.*

I’m going to populate one board first. I’ll start with the resistors, then solder the level shifter and capacitors while I can still reach them. The part I’m most interested in checking is C3, the round capacitor under the right half of the screen. I’ll dry-fit the socket, spacers and LCD together to make sure the display sits level without pressing on C3.

Then I’ll use the [Rev C sketch](code/GateTimerZero/GateTimerZero.ino) to test the board in three stages.

1. **Display** — Set `STAGE = 1` and adjust contrast until the full test row is readable.
2. **Inputs** — Set `STAGE = 2` and check each button and beam separately. A released button should read `0`. I’ll check this before chasing another “Release reset” message in the timing code.
3. **Timing** — Set `STAGE = 3`. Power up normally for manual start or hold START during power-up for two gates. Release START, clear both beams and wait for `READY`. I’ll block each beam in order by hand before making a run.

## Designing the sensor mount

I wanted to be able to pack the timer up with the track. My first bracket had a short U-shaped channel and a mounting hole on each side. For the final version, I modeled the rail in Onshape and split the mount into two pieces. The blue base stays on the rail and the gray upright comes off with the sensor. That lets me pack the electronics separately without having a tall post sticking out of the rail during transport.

| Earlier bracket | Current mount on the track rail |
|:---:|:---:|
| ![Short bracket with an open channel and two mounting holes](assets/cad/early-bracket.jpg) | ![Tall upright seated on a blue base at the end of the green track rail](assets/cad/rail-mount.jpg) |

The part I still want to test is how well the mount holds its alignment between setups. I’ll align the beam, remove the upright, put it back and check whether the receiver picks up the beam before I touch the alignment. That’s the difference between a mount I can take apart and one that actually saves me time at practice.

## Print the final mount

I exported the two parts separately so you can print the mount without the track rail. Open both STL files in millimeters at 100% scale.

| Part | What it does |
|---|---|
| [Rail base](print/photogate-base.stl) | Stays attached to the track when I pack up. |
| [Removable upright](print/photogate-upright.stl) | Holds the sensor and comes off for transport. |

**The rail base STL includes a hex nut pocket.** It measures about 5.9 mm across the flats and 2.6 mm deep in the model. Check your nut against those dimensions and preview the layers in your slicer. If you print the base with the pocket facing up and the printer will bridge over it, pause just before the first layer that covers the pocket. Seat the nut flat, check that it sits below the nozzle path, then resume. The hex walls keep the nut from turning when you tighten the screw.

Before printing a full set, I’d print one pair and check the fit with your sensor and rail. Make sure the upright seats fully and comes back out without pulling on the wires.

## Code and wiring

The wiring below is for the Arduino Uno breadboard builds. The [Rev C board](#rev-c-track-timer) uses a different pin assignment and sketch.

### One gate, a button and a 1602A screen

[Open ButtonTimer.ino](code/ButtonTimer/ButtonTimer.ino) · [Download the sketch](https://raw.githubusercontent.com/AnshulM214/hovercraft-ir-timer/main/code/ButtonTimer/ButtonTimer.ino)

This was my first breadboard version. The button starts the clock and the IR receiver at the finish stops it. The screen keeps the result visible until the next start or reset. The computer can power the Uno over USB and log runs.

<p align="center"><img src="gallery/timer-running.webp" width="380" alt="Arduino Uno breadboard prototype with a yellow start button and a blue LCD counting elapsed seconds"></p>

[See the breadboard timer before and during a run](gallery/README.md)

#### Wire the screen first

With USB unplugged, face the screen with the header at the top. Pin 1 is on the left. This 16-pin parallel display uses Arduino’s **LiquidCrystal** library in 4-bit mode. Install it from Library Manager if needed.

| LCD pin | Connect to |
|---|---|
| 1 VSS | GND |
| 2 VDD | 5V |
| 3 V0 | Center leg of a 10 kΩ contrast potentiometer, outer legs to 5V and GND |
| 4 RS | Uno D12 |
| 5 RW | GND |
| 6 E | Uno D11 |
| 7–10 D0–D3 | Leave disconnected |
| 11–14 D4–D7 | Uno D7, D6, D5, D4 in that order |
| 15 A | 5V through a 220 Ω resistor |
| 16 K | GND |

#### Test one part at a time

Change `STAGE` near the top and upload after each change. The download defaults to stage 3.

1. **STAGE = 1** — Connect just the LCD. Adjust contrast until you see `LCD test: 1602A` and `0123456789ABCDEF`.
2. **STAGE = 2** — Unplug USB before adding two normally open momentary buttons. Connect start between **D3 and GND** and reset between **D8 and GND**. Both use internal pull-ups, so neither needs an external resistor. Connect the finish receiver signal to **D2**. Use the receiver’s rated supply and a common ground with the Uno. The signal must be Uno-compatible. Press each button separately. Start should show DOWN and reset should show DN. Cover the receiver and check that Clear changes to Blocked. If the gate reads backwards, change `BLOCKED` from `LOW` to `HIGH`.
3. **STAGE = 3** — Wait for READY, press the button, then break the finish beam. Clear the beam and release the button to rearm. For a computer start, send `S` in Serial Monitor at 115200 baud. Press **D8 reset** or send `R` to cancel a run or clear the displayed result. Release both buttons and clear the beam to return to READY. Send `T` to check the beam. A run times out after 60 seconds.

All three stages compile for the Uno. I still need to check the screen and sensor together on the track.

### Two gates with automatic start

For this version, replace the D3 button with the second receiver. The two-gate sketch reports results over USB and does not drive the LCD.

[Open the Arduino Uno sketch](code/HovercraftTimer/HovercraftTimer.ino) · [Download the sketch](https://raw.githubusercontent.com/AnshulM214/hovercraft-ir-timer/main/code/HovercraftTimer/HovercraftTimer.ino)

I kept the finish receiver on D2 and used D3 for the new start receiver. Both receivers share ground with the Uno. The sketch uses the Uno’s internal pull-ups and assumes each signal goes LOW when the beam breaks. Check that your receiver outputs are compatible with the Uno and power the sensors according to their specifications.

1. Open `HovercraftTimer.ino` in the Arduino IDE, select **Arduino Uno** and upload. No extra libraries are needed.
2. Open Serial Monitor at **115200 baud**. Send `T` with both beams clear, then again with each beam covered separately. Only the covered gate should read `BLOCKED`. If a reading is backwards, change that gate’s `START_BROKEN` or `FINISH_BROKEN` to `HIGH` and upload again.
3. Clear both beams for half a second and wait for `READY`. Break the start beam with your hand. The built-in LED lights up and the monitor prints `START`. Break the finish beam and look for a line like `TIME,7.123`. That means 7.123 seconds. Copy the number into `gate_time_s` in the [test log](data/trials.csv).

The Uno timestamps both crossings, so the computer just displays the result. There’s no space bar to press. Send `R` to cancel a run. A missed finish times out after 60 seconds. The timer arms itself again once both beams are clear, so carry the hovercraft around the gates on the way back.

The sketch has been compiled for the Uno and tested with simulated crossings. I’ll add the wiring photos and track results after testing the assembled gates.

## Checking the measurement

I’ll compare the gate times with video of the same runs. Dividing the number of frames between crossings by the frame rate gives me a second estimate of the run time. I’ll record missed and extra triggers too, especially after packing up and setting the track back up.

[Track test log](data/trials.csv) · [My 2027 hovercraft](https://github.com/AnshulM214/hovercraft-2027)

## Firmware and hardware

I’ve released the firmware in [code/](code/) under the [MIT License](code/LICENSE). You can modify and redistribute it, including commercially, with the license and copyright notice. The license covers only the firmware. The PCB, enclosure, printable mounts, photos and writing are outside its scope.

For help with a prototype, include the board revision, sketch, test stage, receiver model and what the screen showed when you blocked each gate. Please leave order numbers and personal information out of reports.
