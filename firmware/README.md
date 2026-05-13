# Pathways 2 — Firmware

ESP32 controller for a 96-cell binary display made of SCS0009 servos arranged in an **8 wide × 12 tall** grid. Each cell rotates between two angles (default 30° / 120°), so the device acts like a bistable pixel matrix.

Features:

- **`DisplayMatrix` abstraction** — get/set cells by index or `(x, y)`, batch updates, diagnostics.
- **REST + WebSocket API** for live UI updates and control.
- **Manual mode** — toggle individual cells, set all-left / all-right, save current as a named matrix.
- **Auto mode** — every random `[0.3, 1.5]s` interval, either flip 1-3 random cells (80%) or transition to a saved matrix using one of 14 transition styles (20%). All percentages, intervals, and the transition duration are runtime-configurable.
- **Transitions** — sweep H / V / 4 diagonals, center-out, out-to-center, 4-direction snakes. ~2s default.
- **Diagnostics** — ping every servo and visualize unresponsive IDs.
- **WiFi captive portal** — first boot, join `Pathways2-Setup` AP to configure your network.

## Hardware

| | |
|---|---|
| **Board** | ESP32 DevKit (WROOM-32) |
| **Servos** | 96 × Feetech SCS0009, IDs 1–96, single bus at **1 Mbps** |
| **Bridge** | Feetech URT-2 (handles half-duplex direction internally) |
| **UART pins** (defaults, in `src/Config.h`) | TX=GPIO17 → URT-2 RX, RX=GPIO16 ← URT-2 TX |

Wire the URT-2's TTL header: GND ↔ GND, ESP32 GPIO17 → URT-2 RX, ESP32 GPIO16 ← URT-2 TX. The URT-2's servo-bus side connects to your daisy-chained SCS0009 servos.

## Project layout

```
firmware/
├── platformio.ini       # board, libs, partitions
├── partitions.csv       # 1.5MB app + ~2.4MB LittleFS
├── src/                 # firmware sources (.h + .cpp together)
├── data/                # LittleFS payload (React build lands here)
└── ui/                  # React + Vite frontend
```

## First-time setup (VSCode)

1. Open `firmware/` in VSCode.
2. Accept the PlatformIO extension recommendation (or install `platformio.platformio-ide`).
3. PlatformIO will download the toolchain on first build. No other system installs required.

## Build & flash firmware

```
pio run                  # compile
pio run -t upload        # flash firmware
pio device monitor       # serial logs
```

## Build & flash the UI

```
cd ui
npm install
npm run build            # outputs to ../data/
cd ..
pio run -t uploadfs      # flash LittleFS image
```

After flashing both, reboot the board. On first boot it opens a captive portal AP (`Pathways2-Setup` / `pathways2`); join it and pick your WiFi. The serial monitor prints the device's IP — open `http://<ip>/` in a browser.

## Develop the UI with hot reload

```
cd ui
cp .env.example .env     # set VITE_DEVICE=http://<your-esp32-ip>
npm run dev              # http://localhost:5173, /api and /ws proxied
```

Iterate on UI, then `npm run build && pio run -t uploadfs` to ship.

## REST + WS reference

| Method | Path | Body | Effect |
|---|---|---|---|
| GET | `/api/state` | – | Current state JSON |
| POST | `/api/cell` | `{index, state: "left"\|"right"\|"toggle"}` | Set / toggle a cell |
| POST | `/api/all` | `{state: "left"\|"right"}` | Set every cell |
| POST | `/api/mode` | `{mode: "auto"\|"manual"}` | Switch mode |
| POST | `/api/settings` | `{minIntervalMs, maxIntervalMs, flipProbability, minFlips, maxFlips, transitionDurationMs, leftTicks, rightTicks, moveSpeed}` (all optional) | Patch runtime settings |
| POST | `/api/matrices/save` | `{name}` | Save current matrix |
| POST | `/api/matrices/load` | `{name}` | Snap matrix to a saved layout |
| POST | `/api/matrices/delete` | `{name}` | Delete a saved matrix |
| POST | `/api/diagnostics` | – | Ping all 96 servos (~1.5s) |

WebSocket at `/ws` pushes the full state JSON every 100ms while a client is connected.

## Architecture

- `ServoBus` — thin wrapper around Feetech's `SCSCL` (SCServo Arduino library). Talks SCS0009 over `Serial1` to the URT-2 bridge. Uses `SyncWritePos` for batched cell updates; carries `moveSpeed` from settings on every call.
- `DisplayMatrix` — 96-cell model with dirty-tracking; `flush()` writes only changed cells in one sync packet.
- `MatrixStore` — saved matrices persisted to `/matrices.json` on LittleFS. Defaults seeded to *All Left* and *All Right* on first boot.
- `Transitions` — 14 visit orderings (sweeps, diagonals, center, snakes). Each emits a permutation of cell indices plus a `[0,1]` timing per cell.
- `Animator` — non-blocking auto-mode loop. State machine: Idle (waiting for next event) ↔ Transitioning (advancing through a Plan).
- `WebInterface` — `AsyncWebServer` + `AsyncWebSocket`, serves the React bundle from LittleFS and exposes the REST API.
- `g_stateMutex` (in `Config.h`) — `std::recursive_mutex` guarding shared state between the AsyncTCP task and the main loop. Lock idiom: `auto lock = std::unique_lock(g_stateMutex);`.
