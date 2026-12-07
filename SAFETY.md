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
  - **Turn, Brake and Hazards patterns** imitate signal lamps for shows. Never use them in place of the car's own
    indicators, brake lights or hazards, never wire them to those circuits, and never show them on the road where
    they could be mistaken for real signals.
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
- headlights, brake lights, indicators, reversing lights or the number-plate lamp;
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

## 5. Before you switch it on

- Battery and fuse are within reach, and you know how to disconnect quickly.
- Nothing is pinched, hot or loose, and the fuse rating matches the wire.
- With the switch off it draws nothing, so it won't drain the battery while parked.

## Disclaimer

Shared as-is, without warranty of any kind. Modifying a vehicle can affect its safety, warranty, insurance and
legality. If you build or install anything from this project, you do so at your own risk and you are responsible for
following the laws where you use it.
