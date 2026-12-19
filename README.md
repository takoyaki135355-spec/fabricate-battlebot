# Battlebot - The Ultra Destroyer 3000
## Built for Hackclub Fabricate 2026
### Arham Syed | Sudokys


This Project includes:
- My journey
- Required parts
- 3D Models
- Wiring diagrams
- Code

---

Wiring Diagram:
![image](https://cdn.hackclub.com/01a23bb9-da56-703a-9957-c5a50064c3bc/paste-1796298362422.png)

---

Images:
![image](https://cdn.hackclub.com/01a23bbf-16bf-7360-b6c3-408653f46853/paste-1796298705763.png)
![image](https://cdn.hackclub.com/01a23bc1-0f90-78f8-ac59-751d62a0bad9/paste-1796298836481.png)
![image](https://cdn.hackclub.com/01a23bc1-a33f-741a-a89c-cfa41884a753/paste-1796298873869.png)
![image](image.png)
![image](https://cdn.hackclub.com/01a23bc5-1382-780c-9590-ea55a08583ba/paste-1796299092159.png)

Resumbission info:  (Written by Nemotron 3.5 Lightning Free)

**Scope & Weight Class**: This build is a non-combat / bench-demo / exhibition prototype targeting the **Beetleweight (3 lb / ~1.36 kg)** weight envelope. It is **not tournament-ready** and is intended for bench testing, developer demos, and Hack Club Fabricate exhibition purposes only.

**Control Link Limitation**: This bot uses a Wi-Fi WebSocket link (phone-to-ESP32 AP) for control. It is **not arena-legal as-is** because Wi-Fi does not provide the reliable, low-latency, dedicated 2.4 GHz channel required for combat robotics. To swap in standard 2.4 GHz RC gear later:
- Replace the ESP32 WebSocket sketch with a standard Flysky/Futaba/JR receiver interface
- Connect the receiver's signal pins to available GPIO pins
- Update the `setSingleMotor` / `applyOutputs` mapping to match receiver pulse widths
- The existing motor driver (L298N) and pinout can remain, but the signal source changes from WebSocket to PPM/SUMD/SBUS

**Mass & Battery Budget**:

| Component | Verified Weight | Notes |
|-----------|----------------|-------|
| Battery (Doublepow 12V 18650 pack) | TBD - verify on scale | 11.1V Li-ion, protection board included |
| ESP32 DevKitC | TBD - verify on scale | |
| Dual L298N Motor Drivers (2x) | TBD - verify on scale | |
| N20 / 25GA-370 Motors (2x) | TBD - verify on scale | |
| Swivelling furniture caster wheels (2x) | TBD - verify on scale | 25mm x 45mm |
| 70mm skateboard wheels (2x) | TBD - verify on scale | Rubber PU |
| Rocker switches (2x) | TBD - verify on scale | 10mm x 15mm |
| Buck converter (LM2596) (3x) | TBD - verify on scale | |
| 3D printed chassis/body/flap/blades/housings | TBD - verify on scale | PLA material, no metal |
| **Estimated total** | **TBD** | **Verify on digital scale before submission** |

**Battery & Safety Caveats**: The listed 11.1V 2200mAh Li-ion pack is documented for bench/demo scope only. Arena use requires verified mass certification, current limiters, and a proper 2.4 GHz RC link. Bench/tethered testing only. Always verify power draw and heat dissipation before extended operation. Use a scale to confirm actual weight — many values are estimated from component datasheets and may differ in practice.

**Pre-Power / Bench Safety Checklist**:
- [ ] Physical kill-switch / cutoff verified (disconnect battery before flashing firmware)
- [ ] Weapon disabled on boot (confirm `weaponActive = false` and PWM = 0 at power-on)
- [ ] ESP32 firmware flash confirmed power-off before USB connection
- [ ] Motor driver inputs confirmed disconnected from ESP32 during code upload
- [ ] Battery pack voltage and polarity verified (11.1V Li-ion, positive/negative aligned)
- [ ] Current limiters in place (benchtop power supply or fuse rated for motor max draw)
- [ ] No loose wires or exposed connections under power
- [ ] Clear area — ensure no people or pets in the bench-test zone
- [ ] Observer present for first power-on (especially with weapon enabled)

**Weapon Framing**: The current 3D-printed spinner/flap is intended for **low-energy / cosmetic / non-combat demonstration only**. It is not designed to survive impacts against metal arena opponents. Plastic-class parts may deform or break upon contact; metal alternatives (e.g., aluminum, steel) would require redesign of mounting, gearing, and chassis — out of scope for this bench-demo prototype. The weapon system is functional as a low-RPM exhibition feature but must not be presented as impact-survivable combat hardware.

**Wheel Framing**: Existing 70mm skateboard wheels and 25mm furniture-caster wheels are current prototype/bench-test parts. They are suitable for low-speed demonstration on smooth surfaces. Lower-durometer urethane or foam tires may be swapped in the future for improved grip/noise — any such hardware change would be independent of CAD/3D-model revisions and deferred to a future build iteration.


