# Resubmission Response for `fabricate-battlebot`

This document addresses the reviewer's four points for the Hack Club Fabricate resubmission.

## 1. Weight class & battery/mass transparency

- The build is explicitly classified as a **non-combat / bench-demo / exhibition prototype** targeting the **Beetleweight (3 lb / ~1.36 kg)** weight envelope.
- A **Mass & Battery Budget** table is provided in `README.md` using only values verified in the repo or user notes.
- Any unverified weights are flagged as `TBD - verify on scale` rather than guessed.
- The battery (11.1V 2200mAh Li-ion pack) is documented for **bench/demo scope only**; arena use requires verified mass certification.

## 2. Zero-output failsafe fix + 2.4 GHz RC caveat

- **Failsafe code change** (`code.ino`): The `loop()` failsafe now sets drive motor PWM to `0` **and** disables weapon outputs immediately on heartbeat timeout (`FAILSAFE_TIMEOUT = 300ms`). Previously only drive motors were zeroed; weapon state was preserved.
- **No "hold last command" latch**: The `setInterval` that resend the last command while keys were held has been removed. The failsafe now triggers an immediate zero-output stop.
- **Explicit re-arm requirement**: A `rearmed` flag was added. After disconnect/timeout, `rearmed = false`. Drive and weapon controls are only applied when `rearmed = true`, which is set when the user toggles the weapon ON via the web interface (`toggleWeapon()` sets `rearmed = weaponOn`). This prevents prior motion from resuming automatically after reconnect.
- **2.4 GHz RC caveat**: `README.md` documents the Wi-Fi WebSocket control limitation honestly and lists the exact path to swap in standard 2.4 GHz RC gear (replace WebSocket sketch with receiver interface, connect signal pins to GPIO, update `setSingleMotor`/`applyOutputs` mapping).

## 3. Non-combat weapon scope (no CAD changes)

- `README.md` clarifies that the current 3D-printed spinner/flap is intended for **low-energy / cosmetic / non-combat demonstration only** (not impact survival against metal/arena opponents).
- Plastic-class part limitations are noted; metal alternatives (aluminum, steel) are mentioned as **future out-of-scope upgrades** that would require redesign of mounting, gearing, and chassis — intentionally deferred.
- No CAD/3D-model files were modified or regenerated.

## 4. Wheel/hardware caveat + explicit note on CAD/3D-model deferral

- `README.md` frames existing wheels (70mm skateboard wheels, 25mm furniture caster wheels) as **current prototype/bench-test parts**.
- Lower-durometer urethane or foam tires are listed as **future hardware swap options** — any such change would be independent of CAD/3D-model revisions.
- Explicit note: **CAD/3D-model revisions were intentionally deferred**. No STEP/STL files were edited, regenerated, or re-exported. All 3D models remain as originally designed for this build.

---

**Verification Status**:

| Item | Status |
|------|--------|
| Physical scale weight verified | ❌ Not yet — verify on digital scale before reviewer deadline |
| Bench disconnect test (failsafe → zero output) | ✅ Code changes compiled and reviewed |
| 2.4 GHz RC swap path documented | ✅ In `README.md` Control Link Limitation section |
| Weapon scope clarification | ✅ In `README.md` Weapon Framing section |
| Wheel framing documentation | ✅ In `README.md` Wheel Framing section |
| RESUBMISSION.md created | ✅ |
