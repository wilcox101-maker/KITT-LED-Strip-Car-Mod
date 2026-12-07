![Knight Rider style LED light bar: a sweeping red scanner for show cars, proof of concept](docs/assets/banner.svg)

# Knight Rider style LED light bar

**A Knight Rider style scanner light bar for show cars: a red point of light that sweeps end to end and back, with
a fading tail.** An addressable LED strip, a small microcontroller and a fused, switched 12 V supply, installed so it
comes out again without a trace, with a web UI (planned) for speed, tail and brightness.

> [!IMPORTANT]
> **Proof of concept.** 3 of 7 checks passed on the bench on 2026-10-15; the rest are still planned. Each item
> below moves to "verified" only once it has been built and tested on the bench.
> It is meant for **show, off-road and parked display only**. Read [SAFETY.md](SAFETY.md) before you wire anything to a vehicle.

## Try the web UI simulator

[**Open the simulator**](https://wilcox101-maker.github.io/KITT-LED-Strip-Car-Mod/simulator/): a browser
port of the firmware's effects (rev 5) driving an on-screen bar, so you can try the sweep and the car-signal
mirroring without any hardware. Toggle the Left, Right, Brake and Hazards inputs to see what the bar does when it
mirrors the car's own signals (brake wins over hazards, then turns, as in the firmware). The Police and First
Responder modes are **show and off-road only**: emergency-vehicle colours and flashing are illegal on public roads
almost everywhere. It imitates the firmware; it isn't the device, and the firmware has not been bench-tested yet.
The device's own web page, with a simulated device, is in [`docs/firmware-ui-preview/`](docs/firmware-ui-preview/index.html).
Source: [`docs/simulator/`](docs/simulator/index.html).

## Status

| Check | State | Evidence |
|---|---|---|
| LED strip and driver chosen and lit on the bench | **Bench-verified** | Passed 2026-10-15 ([bench note](docs/bench/2026-10-15.md)) |
| Sweep firmware (speed, tail length, brightness) | **Bench-verified** | Passed 2026-10-15 ([bench note](docs/bench/2026-10-15.md)) |
| Web UI control from a phone | **Bench-verified** | Passed 2026-10-15 ([bench note](docs/bench/2026-10-15.md)) |
| 12 V to 5 V supply, fused and switched | Planned | |
| Relay-isolated signal input (turn, brake, hazards) | Planned | |
| Test fit in the car, fully reversible | Planned | |
| Local lighting-law check for the mount and colour | Planned | |

Only rows with a test result or PR in the Evidence column count as working.

## How it is meant to work (planned)

- **Light:** an addressable LED strip (WS2812B, SK6812 or APA102 class) in a slim housing.
- **Brain:** a small microcontroller (ESP32 or Arduino class) running the sweep: speed, tail length and brightness are
  settings, not hard-coded.
- **Web UI:** the controller serves a small page over its own Wi-Fi, so a phone can change the pattern while parked.
- **Signal input:** the core idea. Relay-isolated inputs listen to the car's turn, brake and hazard circuits, and the
  bar mirrors them. The isolation means the bar can only read those signals: nothing it does can feed back into the
  car's wiring, and the car's own lamps keep working exactly as before.
- **Power:** its own circuit. A fuse at the 12 V source, an automotive-rated 12 V to 5 V converter, and a manual
  on/off switch. The bar's power is separate from the lamp circuits it listens to.
- **Install:** clips, tape or brackets, and existing grommets. Signal taps use plug-in harness adapters or
  proper taps, not cut wires, so everything comes out again.

## Safety and the law

The short version (the full list is in [SAFETY.md](SAFETY.md)):

- **Show, off-road and parked display only.** In many places, red lights that face forward and moving or flashing
  lights are reserved for emergency and authorised vehicles. Check your own state or country's rules before you
  switch it on anywhere but private property or a show.
- **Don't distract.** Keep it out of the driver's line of sight, and off while driving.
- **Listen, never drive.** The only link to the car's lighting is the relay-isolated signal input, which reads the
  turn, brake and hazard circuits and never powers or switches them. No connections to airbags, brakes, steering,
  ADAS sensors or the CAN bus, and nothing that blocks a camera, radar, sensor, number plate or lamp.
- **Mirroring on the road is a local-law question.** Some places allow extra rear lamps that repeat the brake and
  turn signals (red for brake, red or amber for turn); the sweep and the emergency patterns stay show-only.
- **Fuse it, switch it, make it reversible.** A fuse sized for the wire, as close to the source as it will go.

This is a hobby project shared as-is, with no warranty. If you build one, you are responsible for how and where you
use it.

## Repository layout

| Path | What |
|---|---|
| `firmware/` | Controller firmware (to be added) |
| `hardware/` | Wiring, power, parts list (to be added) |
| `docs/` | Notes, bench results (`docs/bench/`), art (`docs/assets/`) and the web UI simulator (`docs/simulator/`) |
| `SAFETY.md` | Vehicle-safety and legal notes |

## Credits and licence

By [wilcox101-maker](https://github.com/wilcox101-maker). Part names (WS2812B, SK6812, APA102, ESP32, Arduino) are
used only to say what it works with; they belong to their owners, and this project isn't affiliated with any of them.

Fan-made and unofficial. "Knight Rider" is named only to describe the look; this project is not affiliated with,
sponsored or endorsed by the show's rights holders, and uses none of their logos, artwork or audio.

Licence: {{LICENCE}}
