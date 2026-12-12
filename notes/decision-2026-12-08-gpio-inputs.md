# Decision 2026-12-08: turn/brake inputs are maker-assigned GPIO

The owner, 2026-12-08 (answering the vehicle-inputs yes/no in the handoff): "Leave them as GPIO assignments that are left
to the maker to utilize as needed"

- The firmware's seven active-LOW inputs stay as GPIO assignments with no relay or vehicle-signal design built in.
- `SAFETY.md` is unchanged; any wiring to a car follows it, and wiring into the owner's own car is still his decision.
- Closes the "Vehicle inputs" item in `notes/handoff-2026-12-07.md`.
