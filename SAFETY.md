# Safety and legal notes

It is a **proof of concept** for show cars. Treat everything here as guidance for a careful hobby install,
not as legal advice or a certified design.

## 1. Where you may use it

- **Intended use: shows, off-road and private property, and parked display.**
- **Public roads: assume no, until you have checked.** Lighting rules vary by state and country, but many have the
  same few limits:
  - **Red lights visible from the front** are commonly reserved for emergency and authorised vehicles.
  - **Flashing, oscillating or moving lights** are commonly restricted to emergency, utility and other authorised
    vehicles.
  - **Extra lamps** must not be mistaken for, or hide, the lamps the law requires.
  - **Turn, Brake and Hazards mirroring** adds extra signal lamps. Where the law allows that, they must face the
    rear, use the right colours (red for brake; red or amber for turn, as your rules say), follow the car's real
    signals exactly, and never replace the car's own lamps.
  - **Red and blue, or red and white, flashing together** are emergency-vehicle signals. Showing them where they
    could be mistaken for police or an ambulance can be treated as impersonating an emergency vehicle. The Police and
    Ambulance patterns are for shows, off-road and private property only: never on a public road.
- Check your own state, province or country's vehicle code, or ask the agency that inspects vehicles there. If the
  answer isn't clear, keep it for shows and off-road use.

## 2. Don't distract anyone

- Mount it where the driver can't see it from the seat, and switch it off while driving.
- Use the web UI only while parked, never from the driver's seat on the move.
- Don't aim it at other drivers, and keep the brightness low enough not to dazzle at a show.

## 3. Leave the car's safety systems alone

Make **no connection** to, and do not block or move:

- airbags, seat-belt pretensioners, brakes, ABS, steering or stability control;
- driver-assist cameras, radar and parking sensors (front grilles and bumpers often hide them);
- the CAN bus, OBD-II port or any control module;
- headlights, reversing lights or the number-plate lamp;
- the brake, turn and hazard circuits, **except** through the relay-isolated signal input in section 4a;
- the airflow through the grille and radiator.

## 4. Power and wiring

- **Its own circuit.** Take power from the battery through an inline fuse, or from a spare non-safety circuit
  through an add-a-fuse tap. Never splice into factory lighting or safety wiring.
- **Fuse at the source**, as close to the battery or tap as it will go, rated for the **wire**, not just the load.
- **Wire** sized for the current with margin, automotive-rated insulation, and grommets or loom wherever it passes
  metal edges or the firewall. No bare joints: crimp and heat-shrink.
- **Switch** it with a manual switch, so it is off unless you choose to turn it on.
- **Regulate**: run the LEDs and controller from an automotive-rated 12 V to 5 V converter that handles the voltage
  spikes and dips a car produces (cranking, load dump).
- **Mount** it securely so it can't come loose at speed, and keep it away from heat and moving parts.
- **Reversible:** no drilling or cutting. Note every connection so it can come out again cleanly.

## 4a. Reading the car's signals (relay isolated)

The bar is meant to follow the car's turn, brake and hazard signals. It may only **listen** to them:

- **Isolate.** Each signal drives a relay coil or optocoupler input; the bar's side of the relay or opto is a
  separate circuit. Nothing from the bar can reach the car's lamp wiring.
- **Don't load the circuit.** The input should draw only a few milliamps, so the car's lamps, bulb-out warnings and
  flash rate stay normal. If the dash shows a bulb-out warning or the indicators flash fast, disconnect and rethink.
- **Fuse the tap** close to where it joins the lamp circuit, sized for the thin signal wire.
- **Tap cleanly:** plug-in harness adapters or proper taps at the lamp connector; never cut, strip or splice factory
  wires, and never tap airbag, ABS or CAN wiring.
- **Fail safe:** if the bar or its input fails, the car's own lamps must keep working as if it weren't there. Test
  that before driving.
- **Check it on every start:** brake, both indicators and hazards, with someone watching the car's own lamps.

## 5. Before you switch it on

- Battery and fuse are within reach, and you know how to disconnect quickly.
- Nothing is pinched, hot or loose, and the fuse rating matches the wire.
- With the switch off it draws nothing, so it won't drain the battery while parked.

## Disclaimer

Shared as-is, without warranty of any kind. Modifying a vehicle can affect its safety, warranty, insurance and
legality. If you build or install anything from this project, you do so at your own risk and you are responsible for
following the laws where you use it.
