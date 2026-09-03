# Console Timer

A simple Windows console timer with keyboard control and threaded time tracking.

## Features

- Start / pause / resume with the **Space** key.
- Reset with the **R** key (prints last time before reset).
- Real-time display in `HH Hour MM Min SS sec` format (single-line update).
- Pause time is accounted for when resuming.
- Uses `std::chrono::steady_clock` for accurate timing.
- Multi-threaded: separate threads for input handling and timer logic.

## Requirements

- OS: Windows (uses `GetAsyncKeyState`).
- Compiler: C++11 or higher with threading support (e.g., MSVC, MinGW).
