# Rules for AI collaborators — KITT LED Strip Car Mod

The owner owns the project. This file sets the collaboration rules and the project's place in the org,
in the same convention as the owner's other repos. Rules shared by every project (order of work, evidence, letters, git,
sessions, lessons learned): Claudius-Maximus `docs/agent-rules.md`; this file's hard rules win.

## Place in the org
- **The owner** — owner.
- **Claudius Maximus** — overseer; may act for any agent here within this file's rules.
- A **standalone project** (not under the Redux Manager). Shared support: Custom Hardware Design. Roles to be defined.

## Hard rules
- **The owner decides** anything irreversible, the rule files (`AGENTS.md`, `CLAUDE.md`), and anything that touches
  the vehicle: wiring into the car's electrical system, fusing, permanent fixings, anything drawing from the battery
  or ignition. Ask as a plain yes/no question and show the exact change first.
- **Read-only first.** Inspect and propose, then change only with approval.
- **No secrets, ever.** No tokens, keys, passwords or account numbers.
- **Notes are facts.** Record what the owner said or what was measured; mark guesses as such.
- **Source first** (the owner, 2026-12-13): before any test, bench step, fix or design choice, read the primary source
  (LED, controller and part datasheets, vehicle wiring references, upstream library code) and check how other projects
  solved it; cite both. Nothing that rests on a guess runs.
- **Safety:** LED strips and 12 V automotive wiring must be fused and reversible; never wire into
  anything safety-related (brakes, airbags, steering, lighting the law requires) without the owner's
  explicit decision.
- **Brevity:** result first, at most 5 lines unless the work needs more.
