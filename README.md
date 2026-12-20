# Medicine Storage Temperature Tracker

**Engineering domain:** Healthcare (pharmacy and vaccine cold storage)

A small, modular command-line program written in C that checks temperature readings against the safe storage range of each medicine and reports whether every medicine is **SAFE, WARNING, UNSAFE (compromised) or EXPIRED**.

Repository: https://github.com/Amogh-Patil-PVG/Medicine-Storage-Temperature-Tracker

---

## Problem Statement

In small clinics, pharmacies and health centres that store temperature-sensitive medicines, staff currently find it hard to know whether a stored medicine is still safe to use after the storage temperature leaves its safe range. Paper log sheets and spreadsheets lead to missed excursions, unmeasured exposure time, overlooked expiry dates and inconsistent decisions.

## Proposed Solution

The program keeps a database of medicines (name, safe temperature range, longest time allowed out of range, expiry date). The user enters temperature readings with timestamps. Each reading is checked against every medicine, the time spent out of range is measured, and a status is decided by fixed rules instead of memory. A report lists the medicines that need attention.

## Features

- Medicine database: add, edit, delete and find by name (up to 10 medicines)
- Manual entry of temperature readings with timestamps (minutes since monitoring started)
- Input validation for names, temperature range, times and dates
- Range check and excursion-time calculation for every reading
- Status decision: SAFE, WARNING, UNSAFE, EXPIRED
- Sort by expiry date and filter by status
- Status report on screen and in `report.txt`
- Data saved to and loaded from `medicines.txt`
- 36 gTest unit tests and a Makefile that builds and tests the project

## How the Status Is Decided

The first matching rule wins:

| Order | Condition | Status |
|---|---|---|
| 1 | Today's date is after the expiry date | EXPIRED |
| 2 | The medicine was already compromised earlier | UNSAFE (stays UNSAFE) |
| 3 | Reading is inside the range (limits included) and any earlier excursion was within the allowed time | SAFE |
| 4 | Reading is outside the range for no longer than the allowed time | WARNING |
| 5 | Outside the range for longer than the allowed time, or back in range after too long | UNSAFE |

## Architecture

```
              +-----------------------------------+
              |              main.c               |
              |  menu, user input, program flow   |
              +----+----------------+-------------+
                   |                |             |
         +---------v------+  +------v-----+  +----v--------+
         |    medicine    |  |   storage  |  |   report    |
         |  records and   |  | save, load |  | status      |
         |  status logic  |  | text file  |  | report      |
         +----------------+  +------+-----+  +----+--------+
                  ^                 |             |
                  +-----------------+-------------+
                  all use the Medicine type (medicine.h)

                         medicines.txt        report.txt
```

## Modules

| Module | Files | Responsibility |
|---|---|---|
| Main | `src/main.c` | Menu, user input and program flow |
| Medicine | `src/medicine.c`, `include/medicine.h` | Medicine record, validation, range check, status decision, search, sort, filter. No input or output, so it is fully unit tested |
| Storage | `src/storage.c`, `include/storage.h` | Save and load the database file |
| Report | `src/report.c`, `include/report.h` | Status report written to any output stream |

## Folder Structure

```
Medicine-Storage-Temperature-Tracker/
├── src/
│   ├── main.c
│   ├── medicine.c
│   ├── storage.c
│   └── report.c
├── include/
│   ├── medicine.h
│   ├── storage.h
│   └── report.h
├── tests/
│   └── test_medicine.cpp
├── Makefile
├── README.md
└── .gitignore
```

## C Concepts Used

- Structures (`Medicine`) and enumerations (`Status`)
- Fixed-size arrays, with no dynamic memory (suited to embedded systems)
- Pointers and pass-by-reference (`Medicine *m`, `int *count`)
- Multi-file modular design with header files and include guards
- File handling (`fopen`, `fscanf`, `fprintf`, `fclose`)
- String handling (`strcmp`, `strcpy`, `strlen`) and formatted input and output
- `switch` statements, loops and an insertion sort
- Return codes for error handling

## Coding Standards

- Standard C99, compiled with `-Wall -Wextra` and no warnings
- Files in lowercase (`medicine.c`); functions named `module_action` (`med_add`, `storage_load`); types in PascalCase (`Medicine`); constants in capitals (`MAX_MEDICINES`)
- 4-space indentation, function braces on their own line, no tab characters
- One responsibility per function; no global variables; the logic modules never read the keyboard
- Every public function is documented in its header file

## Prerequisites

- `gcc` and `make`
- For the tests: `g++` and the Google Test library
  - Ubuntu or WSL: `sudo apt install build-essential libgtest-dev`
  - Windows: use WSL, or MSYS2 with `pacman -S mingw-w64-ucrt-x86_64-gcc make mingw-w64-ucrt-x86_64-gtest`

## Build

```
make all
```

This creates the executable `monitor` (`monitor.exe` on Windows).

## Run

```
make run
```

or run the program directly:

```
./monitor
```

The program asks for today's date as `YYYYMMDD`, then shows a menu:

| Option | Action |
|---|---|
| 1 | Add a medicine |
| 2 | List all medicines |
| 3 | Enter a temperature reading |
| 4 | Edit a medicine |
| 5 | Delete a medicine |
| 6 | Find a medicine by name |
| 7 | Sort by expiry date |
| 8 | List by status |
| 9 | Show and save the report |
| 0 | Save and exit |

Your data is saved in `medicines.txt` when you exit and loaded the next time you start.

## Test

```
make test
```

This builds the C modules with `gcc`, builds the test file with `g++`, and runs all tests. Expected last line: `[  PASSED  ] 36 tests.`

To remove generated files:

```
make clean
```

## Sample Input

Today's date `20261220`, then:

```
1                                  (add a medicine)
Vaccine_A 2 8 30 20270630          (name, min C, max C, allowed minutes, expiry)
1
Insulin 2 8 15 20270301
3                                  (enter a reading: temperature, time in minutes)
5.0 0
3
9.0 10
3
9.5 30
2                                  (list)
9                                  (report)
0                                  (save and exit)
```

## Sample Output

After the three readings (5.0 at minute 0, 9.0 at minute 10, 9.5 at minute 30):

```
  Vaccine_A            -> WARNING
  Insulin              -> UNSAFE
```

List:

```
Name                    Min    Max   MaxExc    Expiry  Status
Vaccine_A               2.0    8.0     30 m  20270630  WARNING
Insulin                 2.0    8.0     15 m  20270301  UNSAFE
```

Insulin was out of range for 20 minutes and only 15 are allowed, so it is UNSAFE. Vaccine_A was out for 20 minutes and 30 are allowed, so it is only a WARNING.

Report (also saved to `report.txt`):

```
=== MEDICINE STORAGE REPORT (date 20261220) ===
Total medicines: 2
  SAFE    : 0
  WARNING : 1
  UNSAFE  : 1
  EXPIRED : 0

Needs attention:
  Vaccine_A            WARNING  expiry 20270630
  Insulin              UNSAFE   expiry 20270301
```

Saved database (`medicines.txt`), one line per medicine: name, min, max, allowed minutes, expiry, status number, excursion start time.

```
Vaccine_A 2.0 8.0 30 20270630 1 10
Insulin 2.0 8.0 15 20270301 2 10
```

## Unit-Testing Summary

36 tests in `tests/test_medicine.cpp`, covering positive, negative and boundary cases:

| Area | Tests | Examples |
|---|---|---|
| Date validation | 4 | Month 13, day 00, year 1999 |
| Adding medicines | 6 | Min not below max, duplicate name, full list |
| Status decision | 12 | Exactly 2.0 and 8.0 C are safe; 30 minutes is WARNING, 31 is UNSAFE; UNSAFE never reverts; expiry day itself is not expired |
| Find, edit, delete | 5 | Order kept after delete; a compromised medicine stays compromised after an edit |
| Sort and filter | 3 | Soonest expiry first; empty list |
| Status names | 1 | The four status texts |
| File storage | 3 | Save then load keeps every field; missing file; bad path |
| Report | 2 | Counts and listed medicines; report file creation |

## Error-Handling Summary

- Functions return codes: `0` success, `-1` list full or not found, `-2` invalid data, `-3` duplicate name.
- All typed input is checked; invalid input shows a message and returns to the menu without changing data.
- A reading whose time is earlier than the previous reading is rejected.
- A missing data file is treated as an empty database on the first run.
- If the database cannot be saved, the program reports it and exits with code 1.

## Known Limitations

- All medicines share one storage unit, so each reading applies to every medicine.
- Maximum 10 medicines; names cannot contain spaces (up to 19 characters).
- Time is a manual counter in minutes that starts at 0 each run. Continue counting from the previous session so a saved excursion start time stays meaningful.
- Readings are not stored, only the resulting status.
- Excursion time is measured between readings, so frequent readings are more accurate.
- The temperature of a reading is not checked for physical plausibility.
- Temperatures are saved with one decimal place.
- The date check does not verify the number of days in each month.
- A damaged line in `medicines.txt` stops loading without a message.

## Future Enhancements

- Read readings from a file, then from a real sensor with a timer or real-time clock
- Support several storage units
- Replace the numeric return codes with a named status enumeration
- Move the menu code into a separate user-interface module
- Keep a reading history and add Mean Kinetic Temperature
- Buzzer or LED alert on an embedded board when a medicine becomes UNSAFE

## Team Members

| Name | Roll number | Division / batch |
|---|---|---|
| Amogh Patil | 25112016 | S.Y.B.Tech E&TC-A |

## Disclaimer

The temperature limits and allowed times in this project are example values entered by the user. Real storage limits must come from the manufacturer and local health regulations. This software is a learning project, not a certified medical-device system.