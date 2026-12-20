# GateTimer Rev C setup

[Build log](../README.md) · [RP2040-Zero sketch](../code/GateTimerZero/GateTimerZero.ino) · [Run log](../data/trials.csv)

This guide follows the prototype firmware. Physical testing is pending. The planned kit excludes IR sensors. Check receiver output type, signal voltage, supply and pinout before connecting anything. I haven’t verified a sensor model across the full 40–50 cm track yet.

| Mode | Bring your own | Power up | Start the clock |
| --- | --- | --- | --- |
| Manual | One finish pair | Leave START released | Press START or send `S` over USB |
| Two gates | One pair per gate | Hold START while powering up, then release | Break the start beam |

## First power-up

Open the Rev C sketch in Arduino IDE with the Arduino-Pico core, Waveshare RP2040-Zero board and LiquidCrystal library. Change `STAGE` near the top and upload after each change. The sketch ships at stage 3.

1. **Display, stage 1.** Adjust contrast until you can read `0123456789ABCDEF` across the second row.
2. **Inputs, stage 2.** Check that Key and Reset each change from 0 to 1 when pressed and return to 0 when released. Cover each connected receiver separately. Its value should change from 0 to 1. If it runs backwards, change the corresponding `START_BLOCKED` or `FINISH_BLOCKED` setting and retest.
3. **Timing, stage 3.** Select the mode at power-up. Clear the beams and release both buttons. Check that the display says `READY  MANUAL` or `READY  TWO GATES`. Start a test by hand, then block the finish beam. The second row should hold the time after the timer rearms.

## At the track

Aim both beams at the same rigid part of the craft. Carry it back outside the beams to avoid another start. Record the time before starting again. The display rounds to milliseconds. Measurement accuracy still needs to be checked against video.

| Symptom | Check |
| --- | --- |
| Release reset stays on | Return to stage 2. If Reset stays at 1 with the button released, disconnect power and check the switch and solder joints for a short to ground. |
| Clear finish stays on | Check alignment, then compare the uncovered and covered finish readings in stage 2. |
| Wrong mode | Cycle power and use the START position in the table above. |
| Timeout | The timer reached 60 seconds. Check the finish receiver before retrying. |

Press RESET or send `R` to cancel a run or clear the result. For USB logging, open Serial Monitor at 115200 baud. A line like `TIME,7.123` means 7.123 seconds.
