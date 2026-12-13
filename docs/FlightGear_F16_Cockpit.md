# F-16C cockpit from the FlightGear F-16

The F-16C's cockpit is the 3D cockpit of the FlightGear F-16 (Block 50/52, `variant-id` 5):

- Source: https://github.com/NikolaiVChr/f16 (`Models/Cockpit`), commit `2d96f2055501f593d5786d5c3df49b587d57f48c`
- License: GNU General Public License, version 2 (`licenses/FlightGear_F16_GPL-2.0.txt`)
- Authors: `licenses/FlightGear_F16_authors.txt`. For the cockpit, mainly Martin "Pegasus" Schmitt, Prohm "Rama" Snitwong,
  Nikolai V. Chr. ("Leto", "Necolatis") and J Maverick 16, with the other FlightGear F-16 contributors

Because the cockpit's geometry and textures are GPL-2.0, the files made from them, and this mod as distributed with
them, are under GPL-2.0 as well.

## What was changed

- Read by `tools/fg_cockpit.py` (AC3D and FlightGear XML) and `tools/gen_f16_cockpit.py`; written into the F-16C model by
  `tools/gen_f16_exterior.py` (Blender).
- Moved into the aircraft's frame so that the head-up display's combining glass stands where the F-16C model's does.
  The textures are packed onto three atlas pages (`F16C_Pit0..2_BCR`).
- Each of the 231 switches (`tools/f16_fg_map.py`) is cut out as a model of its own under
  `Assets/Vehicles/Planes/F16C/Switches`, turned or slid as FlightGear's animation of it does.
- The throttle and rudder pedals are the aircraft's moving parts; the pilot's eye is FlightGear's cockpit view.
- FlightGear's Nasal/Canvas displays are not used: the game draws its own screens onto the displays' faces. The pilot
  figure and the kneeboards are left out.

## Display logic ported from FlightGear (2026-12-13)

The game's own screens were extended after the FlightGear F-16's display code (GPL-2.0,
https://github.com/NikolaiVChr/f16). Nothing of the Nasal/Canvas code runs in the game: the pages were written anew in
Enforce Script, following FlightGear's page layouts, button assignments and display rules. The radar warning receiver
display was not ported.

- DED (`Nasal/ded.nas`): LIST and MISC menus with RCL/ENTR entries, and the pages DEST, VIP, NAV, MAN, EWS, VRP, INTG,
  DLNK, CORR, MAGV, OFP, INSM, GPS, DRNG, BULL, WPT, HMCS, HARM and F-ACK; the INS page laid out as FlightGear's
  (`Scripts/Game/ISA_FC_Ded.c`).
- EHSI (`Nasal/ehsi.nas`): bearing pointer tail, TO/FROM flag, the invalid CDI shown broken with its flag, distance in
  whole and tenth miles with a cover, PLS and source letters, and the mode named for a second after a change
  (`ISA_FC_Mfd.c` `Situation`).
- HUD (`Nasal/HUD/HUD_main.nas`): the mode window's order (on the ground, flaps/wheels, armed mode, ILS, ALIGN),
  FLYUP with a break away cross when the ground is less than eight seconds away, and the TACAN window
  (`ISA_FC_Hud.c`).
- MFD (`Nasal/MFD/display-system.nas`): the TFR (E-scope), DTE and TCN formats, the master menu entries for them, and
  the CNTL pages of the FCR and HSD; the HSD shows range rings, the route and the bullseye as HSD CNTL chooses
  (`ISA_FC_Mfd.c`).

- HUD weapons (`HUD_main.nas`): the EEGS funnel and a SNAP line of rounds (SMS OSB 3 chooses), the analogue range
  bar round the gun pipper, the dynamic launch zone drawn in FlightGear's shape with closure, radar range or loft angle
  above it, and the steering circle that shrinks inside the no escape range with its ideal launch dot.
- Existing MFD formats (`display-system.nas`): the FCR, HSD, TGP and HAD buttons in FlightGear's positions (range
  arrows with the scale between them on the left), the cursor's bullseye bearing and range on the FCR, the HSD drawn
  heading up with DEP/CEN, the radar cone and targets, and the SMS inventory in FlightGear's stair layout.

These files are a derivative of GPL-2.0 code and are under GPL-2.0.
