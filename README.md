# 🪪 Intelligent RFID-Based Employee Attendance, Work-Hour Calculation and Reporting System

**Attendify-RFID: tap a card, get an IN/OUT record with a time stamp.** An LPC2148 reads the RFID card, adds the RTC date and time, and sends it to a Linux PC that keeps the attendance in a CSV file and calculates the working hours.

![Embedded C](https://img.shields.io/badge/Language-Embedded%20C-blue)
![LPC2148](https://img.shields.io/badge/MCU-LPC2148%20(ARM7)-green)
![Keil](https://img.shields.io/badge/IDE-Keil%20uVision-orange)
![Linux](https://img.shields.io/badge/PC-Linux%20C%20%2B%20CSV-lightgrey)

### 🎬 Demo Video

<!-- Drag your demo video into this README while editing on GitHub; it uploads and gives you a link. Paste the link here. -->

---

## 📖 Chapter 1 — The Idea

Paper registers are slow, easy to falsify and hard to total up at the end of the month.

With Attendify-RFID, an employee just taps a card. The controller reads the card, reads its own **RTC**, and sends both to the PC. The PC looks the person up, flips **IN to OUT** (or OUT to IN), saves the time, adds up the **working hours**, and sends a reply that shows on the LCD.

Only an **ADMIN card** can manage users. The admin card numbers are kept in an **I2C EEPROM**, so they survive a power cut. An **edit button (EINT0)** opens a keypad menu to change the admin cards and the RTC date and time on the device itself.

### Abstract

Manual attendance registers are slow, easy to falsify and costly to maintain, and managers need accurate in and out times to calculate working hours and punctuality. This project presents Attendify-RFID, a smart employee attendance tracking and reporting system that identifies each employee with an RFID card at the entry and exit point, time stamps every scan with the on-chip RTC and sends it to a Linux PC that keeps the attendance database and calculates working hours automatically.

The system is built around the LPC2148 (ARM7TDMI-S) microcontroller and an RFID reader that sends a 10-byte frame (start byte 0x02, an 8-byte card number and end byte 0x03) over UART. The LPC2148 receives the frame on UART1 using interrupts, shows the card number on a 16x2 LCD, and identifies the card as an ADMIN card or a USER card. The ADMIN card number is stored in an I2C EEPROM (AT24C256) so that it survives power loss.

When a USER card is scanned, the controller sends the card number together with the RTC date and time to the PC through UART0 and a MAX232 in a fixed format. A C program on the Linux PC looks up the user in a CSV database, toggles the IN/OUT status, records the date and time, calculates the working hours on every OUT, and sends a positive or negative reply that the controller shows on the LCD. When the ADMIN card is scanned, the PC program opens a management menu to add, delete or edit users in the database.

The system is smart in the way it automates the routine work: the IN/OUT status is toggled automatically, only the admin can change user records, working hours are calculated without manual effort, and every scan is confirmed by an acknowledgement. An external interrupt switch (EINT0) opens an edit menu on the device, where the admin card can be replaced and the RTC date and time can be edited from the 4x4 keypad.

The result is a contactless, low-cost attendance system that gives managers real-time logs and daily and monthly reports of presence, working hours and punctuality.

---

## 🧩 Chapter 2 — The Hardware

![Block diagram](images/diagram_block.png)

| Part | Job |
|---|---|
| LPC2148 (ARM7) | The brain: RTC, timers, UARTs, I2C, interrupts |
| RFID reader and cards | Sends a 10-byte frame (`0x02` + 8 digits + `0x03`) on UART1 |
| 16x2 LCD | Shows the clock, card numbers, menus and PC replies |
| 4x4 keypad | Menu choice and RTC entry |
| Edit button (EINT0) | Opens the on-device edit menu |
| AT24C256 EEPROM | Keeps the admin cards after power-off (3.3 V) |
| MAX232 | Converts UART0 levels to RS232 for the PC |
| Linux PC | Runs the C program and holds the CSV database |

**Wiring (LPC2148 pins):**

| Function | Pins |
|---|---|
| UART0 (PC through MAX232) | P0.0 TXD0, P0.1 RXD0 |
| UART1 (RFID reader) | P0.8 TXD1, P0.9 RXD1 |
| I2C0 (EEPROM, address `0x50`) | P0.2 SCL0, P0.3 SDA0 |
| EINT0 edit button | P0.16 |
| LCD control | P0.17 RS, P0.18 EN, P0.19 RW |
| LCD data (4-bit mode) | P0.20 to P0.23 |
| Keypad rows | P1.16 to P1.19 |
| Keypad columns | P1.20 to P1.23 |

Clock: 12 MHz crystal, **CCLK = 60 MHz**, **PCLK = 15 MHz**. Both UARTs run at **9600 baud**.

---

## 🔄 Chapter 3 — The Flow

![Program flow](images/diagram_flow.png)

In one line: **Startup → load admin cards → wait for a card → send to PC → show the reply → back to the clock.**

---

## 🖥️ Chapter 4 — The Screens

Here is what you see on the LCD, in order.

<table>
<tr>
<td align="center"><img src="images/01_boot_screen.png" width="430"><br><b>1. Boot</b><br>Shows how the RTC started</td>
<td align="center"><img src="images/02_clock_view.png" width="430"><br><b>2. Clock</b><br>Time, day and date</td>
</tr>
<tr>
<td align="center"><img src="images/03_card_scanned.png" width="430"><br><b>3. Card scanned</b><br>Shows the 8-digit card number</td>
<td align="center"><img src="images/04_pc_reply.png" width="430"><br><b>4. PC reply</b><br>IN / OUT / NOT FOUND</td>
</tr>
<tr>
<td align="center"><img src="images/05_edit_menu.png" width="430"><br><b>5. Edit menu</b><br>1.ADMIN 2.RTC 3.EXIT</td>
<td align="center"><img src="images/06_rtc_menu.png" width="430"><br><b>6. RTC menu</b><br>1.TIME 2.DATE 3.BACK</td>
</tr>
<tr>
<td align="center"><img src="images/07_set_time.png" width="430"><br><b>7. Set time</b><br>Hour or minute</td>
<td align="center"><img src="images/08_set_date.png" width="430"><br><b>8. Set date</b><br>DD / MM / YYYY / DoW</td>
</tr>
<tr>
<td align="center"><img src="images/09_admin_menu.png" width="430"><br><b>9. Admin slots</b><br>Slot 1, 2, 3 or VIEW</td>
<td align="center"><img src="images/10_admin_saved.png" width="430"><br><b>10. Admin saved</b><br>Card read back from EEPROM</td>
</tr>
</table>

---

## 🎮 Chapter 5 — How to Use It

**Marking attendance**

1. Power on. The clock appears.
2. Tap a **USER card**. The card number shows on the LCD, and the PC replies with **IN**, **OUT** or **NOT FOUND**.
3. Tap again later to mark the other direction.

**Managing users (ADMIN card)**

1. Tap the **ADMIN card**. The LCD shows **ADMIN MODE** and the PC shows its menu.
2. On the PC: **a** add user, **d** delete user, **e** edit user, **x** exit.
3. When adding a user, the LCD says **TAP NEW CARD...**. Tap the new card, then type the employee ID and name on the PC.

**Edit menu on the device**

1. Press the **EINT0** button.
2. Choose **1.ADMIN** to view, add or replace an admin card, or **2.RTC** to edit the time and date.
3. Choose **3.EXIT** to go back to the clock.

**Keypad guide**

| Key | What it does |
|---|---|
| 1 to 9 | Number keys |
| Any key in the right-hand column | Number **0** |
| Row 4, column 1 | **Backspace** |

**Good to know**
- Hour, minute, day and month take **2 digits**, so type `09` for 9. The year takes 4 digits.
- Up to **3 admin cards** can be stored. If one is already saved, you must tap an existing admin card before changing a slot.
- The PC program must be running, otherwise the LCD shows **PC TIMEOUT** after 2 seconds.

---

## 💾 Chapter 6 — Saving the Admin Cards in EEPROM

Anything kept in RAM disappears when the power goes off. To keep the **admin cards**, the controller writes them to the **AT24C256** over I2C and reads them back at every power-on.

![EEPROM layout](images/diagram_eeprom.png)

**How a save works** (when an admin card is added or replaced)

| Step | What happens |
|---|---|
| 1 | The slot's 8-character card number is copied into the RAM table |
| 2 | One block is built: magic byte `0xA5`, the count, and the 3 card slots |
| 3 | The block is written to EEPROM address `0x0000` over I2C (100 kHz) |
| 4 | The controller waits 10 ms for the EEPROM write to finish |
| 5 | The table is **read back** and compared with the card that was tapped |

If the read-back does not match, the LCD shows **EEPROM ERROR!**. Otherwise it shows **ADMIN SAVED!** and the card number.

**How a load works**
At every power-on, `admin_eeprom_load()` reads the block. If the first byte is not `0xA5` (a blank or new EEPROM), the admin table is cleared and no admin is set. Otherwise the saved cards are loaded.

**Good to know**
- With **no admin saved**, the first card can be stored without tapping anything. After that, an existing admin card must be tapped to change a slot.
- The PC refuses to add the admin card that opened the menu as an employee.
- In the code: `admin_eeprom_save()`, `admin_eeprom_load()`, `is_admin_card()` and `admin_set_slot()` in `i2c.c`.

---

## 📡 Chapter 7 — Talking to the PC

![Serial protocol](images/diagram_protocol.png)

**Controller to PC**

| Frame | Meaning |
|---|---|
| `A<card>$` | An ADMIN card was tapped |
| `U<card> DD/MM/YYYY HH:MM:SS$` | A USER card was tapped, with the RTC date and time |
| `S<card>$` | The card the PC asked for while adding a user |

**PC to controller (one character)**

| Reply | LCD shows |
|---|---|
| `I` | IN |
| `O` | OUT |
| `N` | NOT FOUND |
| `A` | ADMIN MODE |
| `S` | TAP NEW CARD... |
| `E` | ADMIN EXIT |
| anything else | ERROR |

**What the PC does with a USER card**

| Status in CSV | Scan | Result |
|---|---|---|
| `0` (OUT) | Card tapped | Becomes `1` (IN), IN time saved. If the date changed, the daily total restarts from 0 |
| `1` (IN) | Card tapped | Becomes `0` (OUT), OUT time saved, minutes since IN added to the total |

Overnight shifts are handled: if the OUT time is earlier than the IN time, 24 hours are added.

---

## 🛠️ Chapter 8 — Build and Run

**Microcontroller (Keil µVision)**

1. Clone the repo: `git clone https://github.com/Yugesh17repo/Intelligent-RFID-Employee-Attendance-System-LPC2148.git`
2. In Keil, create a new project for **LPC2148** and add all the `.c` files from `mc_files/src/` with the LPC2148 startup file.
3. Add `mc_files/inc` to the include path.
4. Set the clock so **CCLK = 60 MHz** and **PCLK = 15 MHz** (the delays, UARTs and RTC prescaler assume this). Build to create the `.hex` file.
5. Open **Flash Magic**, choose LPC2148 and your COM port, load the `.hex`, put the board's ISP switch in **LOAD** mode, press **RST** and click **Start**.
6. Switch back to **RUN** and press **RST**.

**PC program (Linux)**

```bash
cd pc_files
gcc -Wall -Iinc src/*.c -o attendify
./attendify
```

- The program opens `/dev/ttyUSB0` at 9600 baud. If it says permission denied, run `sudo usermod -aG dialout $USER` and log in again.
- Run it **from inside `pc_files`**, because it reads and writes `attendsw.csv` in the current folder.
- The CSV is saved through a temporary file and then renamed, so a power cut during a save cannot corrupt it.

---

## ✅ Chapter 9 — Input Validation

The system checks what you type and what it receives, so a wrong entry cannot break the clock or the database.

| What | Rule | If it's wrong |
|---|---|---|
| RFID frame | Must start with `0x02`, hold exactly 8 characters, and end with `0x03` | Frame ignored |
| Hour | 00 to 23 | **Invalid Hour!** |
| Minute | 00 to 59 (seconds reset to 0) | **Invalid Min!** |
| Day | 1 to the last day of the month. Knows 28, 29, 30, 31 and **leap years** | **Invalid Day!** |
| Month | 01 to 12. If the new month is shorter, the day is trimmed | **Invalid Month!** |
| Year | 2026 to 2099. The day is trimmed if needed (29 Feb in a non-leap year) | **Invalid Year!** |
| Day of week | One key, 0 to 6 | **Invalid DoW!** |
| Backspace | Removes the last digit while typing | – |
| Changing an admin card | An existing admin card must be tapped first | **ACCESS DENIED!** |
| Admin write | The card is read back from EEPROM and compared | **EEPROM ERROR!** |
| Unknown card on the PC | No attendance entry is made | **NOT FOUND** |
| Add user on the PC | Card ID and employee ID must be new and not empty | Error message, nothing added |
| Admin card as employee | Not allowed | "Cannot Enroll Admin card" |
| PC not connected | No reply within 2 seconds | **PC TIMEOUT**, no false success |

---

## 🧪 Chapter 10 — Test Cases

Tick **Pass** or **Fail** after testing on the hardware.

| ID | Input / condition | Expected result | Result |
|---|---|---|---|
| T01 | Registered card, first scan | IN recorded, **IN** shown | ☐ |
| T02 | Same card, second scan | OUT recorded, duration calculated | ☐ |
| T03 | Unregistered card | **NOT FOUND**, no attendance entry | ☐ |
| T04 | Admin card | Admin menu on the PC | ☐ |
| T05 | Add employee in the PC menu | New card accepted on later scans | ☐ |
| T06 | Change admin card, restart | New card restored from EEPROM | ☐ |
| T07 | EINT0 and a valid RTC entry | RTC updated | ☐ |
| T08 | Invalid RTC entry | Rejected on the LCD | ☐ |
| T09 | Disconnect the Linux PC | **PC TIMEOUT**, no false success | ☐ |
| T10 | Rapid repeat scan | Handled by the duplicate policy | ☐ |
| T11 | Two complete sessions | Durations added correctly | ☐ |
| T12 | Daily and monthly report | Correct employee-wise totals | ☐ |

---

## 🩺 Chapter 11 — Troubleshooting

| Problem | Possible Cause | What to Do |
|---------|----------------|------------|
| LCD is blank or shows only dark boxes | Contrast not set, or no power | Turn the LCD's contrast pot slowly; check the board's power LED |
| LCD shows garbage characters | Data wires in the wrong order | Check D4–D7 → **P0.20–P0.23**, RS → **P0.17**, EN → **P0.18**, RW → **P0.19** |
| Flash Magic cannot connect | Board not in ISP mode, or wrong settings | ISP switch to **LOAD**, press **RST**; check the COM port, baud rate and oscillator = 12 MHz |
| Keys give wrong digits or nothing | Rows / columns swapped or a loose wire | Rows → **P1.16–P1.19**, columns → **P1.20–P1.23** |
| Can't type the digit `0` | It has no key of its own | Press **any key in the right-hand column** |
| Card number does not show | RFID wiring or baud rate | Reader TX → **P0.9 (RXD1)**, 9600 baud. Check the reader with a USB-to-UART converter |
| **PC TIMEOUT** on every scan | PC program not running, wrong port, or wrong cable | Start `./attendify`, check `/dev/ttyUSB0`, check the MAX232 wiring on **P0.0 / P0.1** |
| Unable to open serial device | Port name or permission | Use `ls /dev/ttyUSB*`, and add your user to the `dialout` group |
| **NOT FOUND** for a valid employee | Card not in the CSV | Add the user from the PC admin menu |
| **EEPROM ERROR!** | I2C wiring, pull-ups or power | Check SDA/SCL on **P0.3 / P0.2**, 4.7 kΩ pull-ups, 3.3 V supply, address pins |
| Admin card lost after restart | EEPROM write failed | Re-save the card and look for **ADMIN SAVED!** |
| Clock shows wrong time after power off | RTC battery missing | Fit the backup cell, then set the time from the edit menu |
| Delays and baud rate look wrong | Clock speed is not what the code expects | Set **CCLK = 60 MHz** and **PCLK = 15 MHz** in the startup file |

---

## 📁 Chapter 12 — The Files

**`mc_files/` (microcontroller)**

| File | What's inside |
|---|---|
| `main.c` | `main()`: starts everything and runs the main loop |
| `uart.c` | UART0 and UART1 drivers, RFID frame parser, PC frames and replies |
| `rtc.c` | RTC setup, clock display, and the EINT0 edit menu |
| `i2c.c` | I2C driver, EEPROM read and write, admin card storage |
| `lcd.c` | LCD setup and text output |
| `keypad.c` | Keypad scanning |
| `eint.c` | Edit button interrupt (EINT0) |
| `timer.c` | Delay functions and the free-running timer |
| `inc/userio.h` | Function list, constants and shared flag |

**`pc_files/` (Linux)**

| File | What's inside |
|---|---|
| `src/main.c` | Opens the serial port and handles incoming frames |
| `src/uart.c` | Serial port functions (termios) |
| `src/csv_file.c` | Load and print the CSV, search users, work-minutes calculation |
| `src/help_func.c` | Save CSV, USER scan handling, admin menu, sorted insert |
| `inc/uart.h`, `inc/userio.h` | Declarations and the `struct emp` record |
| `attendsw.csv` | The attendance database |

---

## 🔭 Epilogue — Limits and What's Next

- A PC must be connected for attendance to be recorded.
- Card sharing allows proxy attendance, because possession of a card is not proof of identity.
- CSV storage is simple but not a real database.
- A very fast repeat scan is treated as a new scan (no duplicate-scan delay yet).
- Pressing EINT0 while a menu is waiting for a key does not exit until a key is pressed.
- **Ideas:** PIN or fingerprint as a second factor, move the CSV to SQLite, separate IN and OUT readers, offline buffering when the PC is off, late-arrival and overtime reports.

---

## 👤 Author

**Yugesh Roshan**: [@Yugesh17repo](https://github.com/Yugesh17repo)
