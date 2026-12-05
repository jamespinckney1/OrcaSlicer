# Print-shop features in this fork

This fork of OrcaSlicer carries a set of shop-specific additions on top of upstream. Everything
lives behind clearly named files so upstream merges stay manageable. Shop data files are stored
under the app data directory in a `shop/` folder (`~/Library/Application Support/OrcaSlicer/shop/`
on macOS) and survive upgrades.

## Look

`scripts/apply_qidi_theme.py` recolors the Orca teal accent family to the Qidi Studio blue palette
across GUI sources, SVG icons and embedded web pages, and the splash/about/app icons are Qidi
Studio's. Re-run the script after merging upstream to recolor new icons; it is idempotent.

## Filament profiles

`scripts/shop_profiles/gen_filaments.py` generates per-printer filament presets from manufacturer
catalog data in `scripts/shop_profiles/data/*.json` (QIDI, Fiberon/Polymaker, SUNLU, Overture,
Creality, YOOPAI; the sibling `.md` files hold the research notes and caveats). YOOPAI also resells
Creality filament; only YOOPAI-branded products are in its file. The generator updates presets it
generated earlier and never touches upstream ones. Shop printers: Qidi X-Plus 4, Creality
Ender-3 Pro, Creality CR-10 Smart, Bambu Lab A1. Each preset inherits the vendor bundle's existing
printer-specific generic for its material and overrides manufacturer temperatures, bed, density,
fan and notes. After editing data, run `python3 scripts/shop_profiles/regen.py`, which does all of
the following and bumps the vendor version (`--check` only reports whether the committed profiles
are stale). By hand, run the generator then, per touched vendor:

    python3 scripts/orca_profile_tool.py normalize    --vendor <Vendor>
    python3 scripts/orca_profile_tool.py update-index --vendor <Vendor>
    python3 scripts/orca_profile_tool.py generate-id  --vendor <Vendor>
    python3 scripts/orca_profile_tool.py check        --vendor <Vendor>
    python3 scripts/shop_profiles/check_load_order.py <Vendor>

The last step checks what `check` does not: every parent exists, is not the preset itself, and is
listed before its children in `<Vendor>.json`. The slicer loads the lists in order, and one preset
that fails to load stops it loading the rest of the vendor, printers included (on 2026-10-13 a
self-inheriting `QIDI PLA-CF @Qidi X-Plus 4 0.2 nozzle` and a child indexed before it hid every
Plus 4 printer). `--fix` moves parents ahead. The generator picks parents from upstream presets
only, never from ones it generated.

**Always bump the vendor version after any profile change.** OrcaSlicer runs from an installed copy
of each vendor bundle in the user's settings folder (`system/<Vendor>`) and only replaces it when the
bundle's `version` in `resources/profiles/<Vendor>.json` is higher. Shop builds use a `.90.` third
component (Qidi `02.04.90.x`, BBL `02.08.90.x`, Creality `02.03.90.x`) so the online profile updater,
which serves upstream `.00.`-level versions, never replaces the shop bundles. Increase the last
component on every profile change, and keep the `.90.` level after merging upstream.

Speed and temperature: filament presets carry speed as max volumetric speed. On 0.4 mm profiles the
manufacturer's max print speed (converted at 0.45 mm line width x 0.2 mm layers) sets it, up to the
highest value upstream already ships on that printer for that material; on other nozzle sizes it can
only lower the printer profile's value. Where the manufacturer publishes speed-to-temperature bands
(`speed_temp_bands` in the data files, currently SUNLU), the nozzle temperature comes from the band
matching the speed that printer's default process actually runs at (Plus 4 / A1 about 250 mm/s,
Ender-3 Pro about 45, CR-10 Smart about 40, limited by the max volumetric speed), and the first
layer temperature from the band for the first layer speed. Bands that sit entirely below the
product's rated range are treated as copy errors and ignored. OrcaSlicer has no in-print
temperature-by-flow control, so printing much faster or slower than the printer's default process
means adjusting temperature along the bands listed in each preset's notes.

Data fields beyond the manufacturer's numbers: `bed_temp_recommended_c` overrides the top of the
bed range when the manufacturer names a starting value (a wide 60-100 C range would otherwise put
PETG on a 100 C bed); `shop_overrides` holds tuning measured on shop printers, per printer and
nozzle, with a note that lands in the preset.

Machine-specific tweaks: the Ender-3 Pro presets assume the Creality Sprite Extruder (direct
drive, 0.8 mm retraction) and a CR Touch (`M420 S1` after homing); the Plus 4 presets note the
Phaetus Conch hotend.

## Start G-code library (Printer settings > Machine G-code)

A "Saved start G-code" row above the start G-code box lists named snippets saved per printer
model. "Save current as..." stores the current start G-code under a name; picking a snippet
replaces the start G-code and marks the preset modified. Stored in `shop/start_gcode_library.json`.
Code: `src/slic3r/GUI/StartGCodeLibrary.*`, hooks in `Tab.cpp` (`TabPrinter::*start_gcode*`).

## Project auto-naming (Preferences > General > Project)

"Suggest configuration-based project names" proposes
`<file>_<printer>_<filament>_<nozzle>_<sup|nosup>.3mf`, e.g. `bracket_XP4_SUN-PLA+_0.4_sup.3mf`,
when saving a project; an earlier suffix is stripped so names do not stack. "Project folder" is the
folder offered for projects that have no file yet. Code: `src/slic3r/GUI/ShopNaming.*`; app config
keys `shop_project_autoname`, `shop_project_dir`.

## Shop process defaults

Every system process preset, whatever its vendor profile says, starts with no brim and, for when
supports are enabled, tree supports with manual placement, the Tree Slim style, "On build plate only"
on and "Ignore small overhangs" off (`PresetBundle::load_system_presets_from_json`). They are applied
after the vendors load, never written to the profiles or their caches, so profile updates and
regeneration cannot undo them; whether supports are enabled stays with the preset. User presets and
projects that set one of these keep their own value, so a project saved with the old defaults opens
as "modified" against the new ones. The profile validator sees the vendors' profiles unchanged.

## Saved presets are recognised (no false "unsaved changes")

A project saved against a system preset with changes opens as "system preset (modified)", and Orca asks to
save those changes on every project switch, even when the user has already saved exactly those settings
as their own preset (e.g. `0.20mm Standard @Qidi XPlus4 -standard`). `GUI_App::shop_adopt_matching_saved_presets`
selects the user's saved preset instead whenever a modified preset's settings equal it (ignoring only the
options that name or place a preset: inherits, compatible_*, *_settings_id, ...): right after a project
loads (before its initial presets are recorded, so the project is not marked changed) and before every
unsaved-changes prompt. Names ending in "Copy" lose to the user's own names; then the most recently saved
wins. Saving over one of the user's own presets says "Saving updates your preset ..." in normal text
instead of the orange "already exists" warning (overwriting always worked).

## Shop machine switcher (sidebar, "Machine" row)

Save the current printer + process + filament selection under a machine name; picking the name
applies all three (and the physical printer/host if one was saved). Stored in
`shop/printers.json`. Code: `src/slic3r/GUI/ShopPrinters.*`, `Sidebar::*shop_printer*` in
`Plater.cpp`.

## QIDI Box

* Filament sync: `MoonrakerPrinterAgent::fetch_qidi_box_filament_info` reads the printer's
  `multi_color_controller` object (live schema captured in
  `scripts/tests/fixtures/qidi_box_multi_color_controller.json`; legacy `boxes[]` shape kept as a
  fallback) and feeds the slots into Orca's AMS mapping. Slot states: 0 empty, 1 ready, 2 loaded.
* Mapping: before `SDCARD_PRINT_FILE`, the agent writes `SAVE_VARIABLE VARIABLE=value_t<i>
  VALUE='slot<k>'` for each filament mapped in the send dialog; QIDI's `T<n>` macros read those.
* Controls: the "Box" button on the Machine row opens `QidiBoxDialog` with Load
  (`EXTRUDER_LOAD SLOT=slotN`), Unload (`EXTRUDER_UNLOAD`), Eject (`MULTI_COLOR_BOX_UNLOAD`) and
  Read RFID (`MULTI_COLOR_READ_RFID`) per slot, sent through the connected device.
* Filament changes unload hot (Plus 4 change G-code): after the cut the printer waits for the old
  filament's print temperature + 30 C (at least its top temperature, at most 10 C above it) before
  `UNLOAD_T`, and stays at least that hot while the next filament loads and purges the old one
  out; then it returns to print temperature. Matte PETG jammed when unloaded at print temperature.
  The G-code export enforces the same rule (`GCode/ShopHotUnload.*`) on any change G-code that calls
  `UNLOAD_T`, so it survives an overwritten printer profile, a user preset or a project's own
  settings; on change G-code that already does it, it changes nothing.
* Unloads outside the change G-code (touchscreen, end G-code, the Box dialog) are not heated.
  `docs/shop/plus4/retired/hot_unload.cfg` tried a printer macro that renamed `EXTRUDER_UNLOAD`; it is retired
  and must not be installed: the Box module registers that command late on some restarts, and Klipper
  then halts ("Existing command 'EXTRUDER_UNLOAD' not found in gcode_macro rename").

* Box slots for classic uploads (`ShopBoxMapping.*`): the printer loads each tool from the slot its
  `value_t<n>` saved variable names. Box sync copies only types and colours ("not including AMS slot
  information"), and the classic Print dialog upload never wrote `value_t<n>`, so a print used the map an
  earlier one left (a clear filament synced from slot 3 loaded the red slot 2). After Upload, for a
  Moonraker/OctoPrint host whose printer reports a Box, a window lists the filaments the plate uses (from
  the slice result; the plate's saved filament list exists only for a plate loaded from a sliced 3MF) with a
  dropdown of loaded slots, pre-filled with the one slot labelled in exactly the filament's colour, else the
  last sync or upload choice (remembered as `shop_box_sync`, which goes stale when slots are relabelled),
  else the n-th loaded slot; OK writes `value_t<n>` (not while the printer is busy).
  Each dropdown also offers the external spool (the printer's `slot16`, labelled by `color_slot16` /
  `filament_slot16`), remembered per filament like a slot. QIDI prints from the external spool with the
  Box turned off (touchscreen: "Do not enable QIDI BOX"; the `T<n>` macros load nothing while the saved
  variable `enable_box` is 0) and the spool fed straight into the toolhead inlet, so it feeds one filament
  and cannot share a print with Box slots: the window refuses such a mix. With the plate's one filament
  on the external spool, OK writes `enable_box = 0` instead of a tool map and reminds you to feed the
  spool; a later upload that uses Box slots writes `enable_box = 1` again. With no loaded Box slots the
  external spool is the default. On a Qidi printer the sidebar shows that remembered choice: the
  filament's number badge reads "EXT", and the filament's menu has an "External spool (QIDI Box off)"
  check item that sets it ahead of the upload (one filament at a time).
  "Also update the Box's slot labels" (on by default, remembered as `shop_box_relabel`) syncs back:
  the Box cannot see colours, and each slot's label is three saved variables the touchscreen edits,
  `color_slot<n>` (index into `[colordict]` of the printer's `officiall_filas_list.cfg`, 24 colours),
  `filament_slot<n>` (index into its `[fila<n>]` entries) and `vendor_slot<n>`. The chosen slots get
  the closest QIDI colour (a clear filament takes QIDI's clear, #D9E3ED) and, when the slot's material
  type differs, the first QIDI entry of the filament's type; the Box reports the change at once.
  QIDI's Klipper needs `VALUE="'slotN'"`: `VALUE='slotN'` is rejected, which also kept the Device-tab
  send's mapping from ever applying (fixed).

Setup: add the Plus 4 as a physical printer with host type Moonraker, connect it on the Device
tab, then use the sidebar filament sync.

## Quick start (Process settings > Others > Print start)

"Quick start (skip Box purge)" is a process option, so it can live in a dedicated "Quick" process
preset. The Plus 4 start G-code passes it as `PRINT_START ... QUICK=1`.

Purge decision (slicer side): every print sent from this slicer, by either send path, records the
filament preset and colour it starts with, per printer (`shop/last_print_filament.json`, keyed by
the physical printer host or device IP). With Quick start on, Print plate compares the new print's
first filament with that record. Same filament: `FLUSH=0`, no prompt. Different filament: a warning
naming both, with Full purge (default) / Quick purge anyway / Cancel. No record yet: `FLUSH=1`.
The decision is written into the sliced G-code's `PRINT_START` line before it is sent. Whether the
Box unloaded at the end of the last print does not matter. Prints started outside this slicer do
not update the record.

Printer side (`docs/shop/plus4/quick_start.patch`, full file `gcode_macro.cfg.quickstart`): with
`QUICK=1`, `FLUSH=0` skips the 5-round Box flush (the nozzle-clean purge and wipe still run) and
`FLUSH=1` or no FLUSH runs it. Leveling keeps `Z_TILT_ADJUST` and the nozzle height measurement,
skips the `Z_VIBRATE` bed shake, and loads the full-bed `default` mesh (never the part-scoped
`kamp` mesh, which only covers the previous part), but only once `SHOP_FULL_MESH` has built it
(saved variable `shop_full_mesh_ok`); until then quick start runs normal leveling. A mesh must be
captured after `Z_TILT_ADJUST`, like a normal start, or the gantry tilt is applied twice; QIDI's
stock `default` mesh on this printer was not (0.68 mm left-right tilt along the Z-tilt probe line).
`SHOP_FULL_MESH BED=80` homes, runs `Z_TILT_ADJUST`, measures the nozzle and probes 81 points;
run it run it after a plate change or every few weeks, from the printer console or from the
Device tab's shop toolbar (Rebuild full-bed mesh, which checks the printer is idle, asks for the
bed temperature and runs the macro in the background). QIDI firmware updates replace
`gcode_macro.cfg`; re-apply the patch after updating. The original file is kept on the printer as
`gcode_macro.cfg.bak-quickstart-2026-10-10`.

Print-start prime (`docs/shop/plus4/chute_prime.patch`): QIDI's `PRINT_START` cleans the nozzle,
holds it at 140 C through leveling (about 5 minutes), then heats it in the front corner and goes
straight to the start G-code's 3 mm prime and purge line, about 17 mm of filament. PETG that sat in
the nozzle comes out curled for its first few centimetres and loops around the nozzle, so that short
purge carried it into the first layer as strings and globs. The patch heats over the chute instead,
purges 60 mm there and wipes it off like QIDI's resume (part fan on for 2 s, shake over the chute,
six brush passes, fan off) before returning to the front corner. Re-apply it after a firmware update
replaces `gcode_macro.cfg`.

## 3D Envision hand-off (Send to Slicer)

3D Envision's File > Send to Slicer (Shift-Cmd-P) and Send to Slicer On > <machine> write the visible
bodies as a 3MF into `shop/inbox/` in the slicer's settings folder, plus a sidecar
`<same name>.json` with `name` and an optional shop `machine`, then ask macOS to open the 3MF in the
slicer. A model that arrives from that folder (at launch or while running) opens as a new project
named after the part, geometry only, after the usual save prompt for the current project; with a
machine it also applies that shop machine's presets. Files from anywhere else open as before, so
web links or other apps cannot trigger this path. Code: `src/slic3r/GUI/EnvisionInbox.*`,
`Plater::open_envision_send`, hooks in `GUI_App::MacOpenFiles` and the startup file loading.
3D Envision prunes sends older than a day.

## Sliced G-code editor (File > Export > Edit sliced G-code)

Opens the current plate's temp G-code, the same file Export G-code and Send use, with find and
go-to-layer. Save keeps a one-time `.orig` backup, writes the file, re-runs the G-code processor
and reloads the preview. Re-slicing overwrites the edit. Code: `src/slic3r/GUI/GCodeEditDialog.*`,
`Plater::edit_sliced_gcode`.

## Shop calibration log (Calibration > Shop calibration log)

A per-printer, per-filament log of calibration results (pressure advance, flow ratio, max
volumetric speed, temperature, notes). "New from current presets" seeds an entry from the active
printer and filament; "Apply to filament preset" writes the values into the current filament
preset (unsaved; save the preset to keep it). Stored in `shop/calibration_results.json`. Code:
`src/slic3r/GUI/ShopCalibration.*`, `CalibrationLogDialog.*`.

## Device tab shop toolbar

- **Rebuild full-bed mesh...** runs `SHOP_FULL_MESH` on an idle printer (home, heat, Z-tilt, probe
  the whole bed, save it as the `default` mesh Quick start loads).
- **Bed mesh health** (collapsed by default): the printer's mesh as an angled 3D surface, with
  Front / Back / Left / Right labels as seen standing at the door (left is the viewer's left, X
  minimum). It separates tilt (a plane fit) from warp and lists maintenance suggestions. Drag to
  rotate. Code: `BedMeshAnalysis.*` (no GUI), `BedMeshView.*`.
- **Quick restart...**: see "Quick restart" below.
- **Camera calibration...** and the failure-check status line: see below.

## Print failure check (Print dialog > "Failure check")

Camera spaghetti detectors guess what a healthy print looks like, so big tree supports set them off.
This check compares the camera with what the G-code says has been printed, so supports, brims and
purge lines count as expected material.

- **Checkpoints.** On upload the slicer adds `SHOP_CHECKPOINT N=<n>` lines to the upload's own copy
  of the G-code (an exported file never carries them): a reference photo before the start G-code's
  purge line (or just before the first layer when there is none), so the purge line runs straight into
  the first layer instead of being left to ooze through a park; the purge line then counts as expected
  material. The start G-code leaves the bed far below the first layer (50 mm on the Plus 4, inside
  `PRINT_START`), so the photo is preceded by the purge line's own approach move, repeated up to its first
  height change (on the Plus 4 `G0 X.. Y.. Z5`; never below 2 mm), tagged `; shop failure check: to the purge
  line's height` and wrapped in `SAVE_GCODE_STATE` / `RESTORE_GCODE_STATE` so the job's modes and feed rate are
  untouched. A reference photo with the bed 50 mm lower showed the plate in other shadows and through more
  calibration error than the checks that followed, and the first few checks of every job read that as material
  or holes. One after the first layer (none inside it: a park and return under-extrudes briefly, which the first
  layer shows most), one about 1 mm up (catches a body that starts above the bed), then every 10 %
  of the layers (10 % to 90 %). A job that already
  has checkpoint lines keeps them, so a slicer restarted mid-print reads the same numbering.
  Klipper drops every move inside the `EXCLUDE_OBJECT_START/END` block of an object excluded during
  the print, so a checkpoint there would pause over the print without parking. The layer-change
  checkpoints therefore go just after the object block that is open at the layer change (Orca ends it
  after the layer's retract and wipe, where the timelapse frame goes).
- **Printer side** (`docs/shop/plus4/failure_check.cfg`): at a checkpoint the printer retracts,
  lifts 5 mm, parks at the purge chute with Qidi's own pause moves, and waits. `SHOP_CHECK_OK`
  pushes 4 mm of filament through over the chute (refilling what oozed while parked, so the nozzle
  doesn't under-extrude back on the print; not at the reference photo, which comes right after the start
  purge at the chute, where a refill keeps oozing into a string on the first layer), turns the part fan up for 2 s so what hangs from the nozzle hardens, then shakes it off over the chute
  and wipes six times on the brush behind it (Qidi's resume wipe, so no string follows the nozzle; the fan then
  returns to the print's speed) and resumes, `SHOP_CHECK_HOLD` stays paused and beeps (hotend off after 15 minutes; Resume reheats).
  With no answer in 45 s the printer resumes on its own, so a closed slicer or a Wi-Fi drop never
  strands a print. The checkpoint saves the same states as Qidi's PAUSE, so Resume on the
  touchscreen works during a checkpoint or a hold.
- **Camera.** The photo is the printer's `/webcam/?action=snapshot`, the same mjpg-streamer (`webcamd`)
  that Qidi Link's live view uses. It can keep running with a dead capture (it froze when the Box's MCU
  shut down and Klipper restarted): the stream sends no frames and snapshots time out. A snapshot that
  gets no answer in 10 s restarts `webcamd` through Moonraker and waits up to 20 s for a photo; still
  none, the print resumes unchecked and the phone (when notifications are set) is told once per job.
- **Comparison** (`FailureCheck.*`, no GUI): both photos are resampled onto a 2 mm bed grid using
  the camera calibration and the toolhead Z at each photo (the bed moves in Z, the camera does not),
  staying 10 mm clear of the plate edge.
  - Exposure: bright parts make the camera re-expose and change contrast. A tone curve (brightness now
    to brightness in the reference) is learnt from plate at least 16 mm from anything the G-code
    prints and applied by brightness, never by position, so a failure cannot teach it to hide itself.
  - Change: colour difference, plus texture (dark matte filament hides the plate's glitter) while the
    exposure barely moved. The threshold is the empty plate's noise level, raised where the reference
    photo's glitter is strong.
  - Alignment: the calibration is only good to about a centimetre and its error varies across the bed,
    so each separate part (with its supports and brim) is lined up with what changed, within 16 mm on
    the first layer; later checkpoints start from those offsets and may move a part only 6 mm. The
    error also varies across a big part, which can then look up to ~10% larger or smaller than
    projected, so on the first layer a part of 40 mm or more may also be scaled (88-112%) about its
    centre, when it is clearly visible and the scale clearly fits better; later checkpoints keep it.
    With a first-layer filament much lighter than the plate, parts are lined up only with cells that
    are clearly bright (at least halfway from the plate's brightness to the brightest changed cells):
    on a dark plate the camera's glow spreads a white part onto the plate around it, which also
    "changed", and fitting that glow chose a 12% larger outline whose edge then read as holes.
  - Unexpected material: solid patches (most of each cell's neighbours changed) beyond a margin of
    8 mm plus the printed height up to 24 mm (tall parts cast shadows and reflect light; beside a 150 mm
    part the reflections stayed within 8 + 12 mm, while the full height hid a tall panel that fell over
    beside the print), counted only where at least 32 mm2 lies a further 16 mm out; 3 cm2 or more fails
    the check. Plate the part closes in on every side (the inside of a box or frame, found by flooding
    the plate from the bed's edge without crossing the part) gets the full printed height instead of the
    24 mm cap: inside a 22 cm riser frame the plate 4-6 cm from the walls darkened as much as black
    plastic would. A part that falls over lands outside the walls, where the cap still holds.
  - Reflections: the plate mirrors the lit toolhead parked at the back and the vertical guide rods
    beside it, and the reflections move as the bed drops. The mirror image of the toolhead's lower 20 mm
    (the shroud) is masked in each photo at its own bed height. A vertical rod's reflection continues
    the rod's own image line, which is fixed because the camera and rods are fixed to the frame, so plate
    samples within 8 px of the rod lines in the calibration (`frame_lines`, image segments top first;
    kept when recalibrating) are ignored within 10 mm + 1.2 x bed height of the plate edge.
  - Shadows: as the bed drops, the gantry's and the parts' shadows move across the plate and hide its
    glitter, which reads like dark filament, and bright parts make the camera re-expose, which dims the
    glitter around them. When every filament the job uses (by the G-code's "filament used [mm]"; a
    project often lists every loaded Box spool) is much lighter than the plate (60 levels brighter than
    its median in the reference photo), only patches that got brighter count as unexpected material; a
    darker patch is a shadow. A patch must also brighten the plate by at least a quarter of what the
    job's printed parts show over it: a smooth, glossy plate picks up a faint sheen from light bounced
    off white parts, and its low noise would otherwise let that through. Dark or unset colours count
    both ways.
  - Missing material: when at least 60% of the latest layer shows no change, the check fails if the
    job's filament colour is set and clearly differs from the plate, and is uncertain otherwise. A cell
    on a part's edge with change one cell (2 mm) away counts as seen (leftover calibration error; a
    ring a few millimetres wide is all edge). Fewer than 30 cells (a thin wall or post) are not judged:
    high up, a cell or two of calibration error puts thin features on the parts' own shaded walls, which
    look as dark as the plate.
    Above the first layers, cells where dark filament could not show as a change are left out too. Deep in
    the chamber, the plate at the back or inside a tall part's walls gets as dark as black plastic, and the
    tone curve maps a black wall top to the plate's reference brightness. Black plastic is taken as half a
    tone-curve band above the camera's black level (the photo's darkest 5%). A cell is left out when that
    brightness, through the tone curve, would not pass the change test: the same 3 x 3 smoothing and the
    same texture-raised threshold. A dark part knocked over onto the plate can teach the tone curve that
    dark is plate, which leaves out the latest layer; it is then caught as material where the G-code has
    none.
  - Gone since the previous checkpoint (after the first layer, filament much lighter than the plate): a
    part that fell over lands beside the print, inside the margin, and its old place shows plate again,
    but so do the parts' shaded side walls when compared with the empty plate. So the material printed by
    the previous checkpoint is placed in 3D every 2 mm and looked up in that checkpoint's photo and in this
    one (the bed's drop is known): a wall in shade now was in shade then too. A point that stood out from
    the plate then and is back to within 30% of the plate's brightness now is gone; the check fails when
    the largest patch of 8 x 8 pixel blocks that are mostly gone is at least 32 blocks and 10% of all the
    material the previous photo showed. On the saved jobs good prints reached 19 blocks (6%), and 18% of a
    small part (7 blocks); a tall panel knocked over between 30% and 40% gave 75 blocks (25%). A part too
    small to cover 32 blocks is not caught this way. `cpN.json` records the photo compared with
    (`previous`, `previous_z`, `previous_checkpoint`) and `gone_share`.
  - Stopped growing since the previous checkpoint (any filament): when the filament stops feeding (a
    tangled or empty spool, a jam) the nozzle prints in the air, and against the empty plate the part
    still reads as material: the line of sight to where the new layers belong runs on into the part, and
    black filament deep in the chamber looks like the plate behind it anyway. The camera is fixed to the
    frame, so a growing part keeps its top at the nozzle's height in the picture, while a part that
    stopped is the previous picture moved down with the bed. Parts come from the G-code's
    `EXCLUDE_OBJECT` blocks (the whole print is one part without them). A part is judged when it is
    still printing and should have grown at least 10 mm since the previous checkpoint, on its rim: pixels
    that only its top 8 mm shows (no lower material of any part there), two pixels in from the edge, at
    least 40 of them. Both photos are smoothed (5 x 5) and the current one compared with the previous
    one moved by the bed's drop ("nothing new") and unmoved ("top still there"). The part has stopped
    when "nothing new" explains the photo at least four times better (ratio 0.25 or less) than both "top
    still there" and the difference between the two explanations (which must average 10 or more, so a
    black rim against a black chamber is not judged). On the saved jobs healthy parts read 0.49 or more.
    Feeding the previous photo, moved by the bed's drop, in as the current one (an emulated stall) on
    three tall jobs (black TPU tires, a TPU cushion) judged 24 of 30 checkpoints and caught 23 (0.00 to
    0.19; the miss read 0.36). A part that stops less than about the rim's height short of the latest
    layer is not caught (calibration and blur are a few millimetres), so a stall is usually caught at the
    first checkpoint a full interval after it.
    `cpN.json` records `stall_parts` (judged), `stalled_parts` and `stall_ratio` (the lowest).
  - First layer, part by part (filament the camera can see): a peeled or folded first layer is still
    mostly "there", so plate-wide coverage misses it. Each part's solid first-layer cells (the G-code
    fills at least 60% of the cell; sparse support base and outlines are left out) are compared with the
    part itself: with light filament a cell darker than half the part's median brightness is a hole
    (bare plate, or plate in the shadow of a lifted flap; comparing with the part, not the reference,
    ignores a spot that glinted in the reference). With dark filament a hole is a cell that barely changed
    and kept the plate's colour: glossy black under the case light's reflection can look as bright as the
    plate, but neutral where the bronze plate is warm, so a cell whose warmth ((R-B)/brightness) moved 0.3
    more than the empty plate's did has material on it (Lizard badge: plate within -0.13..0.15, the black
    cells read as holes -0.64..-0.43). A first layer in several filaments (a black disc with a green inlay)
    gets each filament's colour; the calibration cannot place an inlay a few millimetres wide cell by cell,
    so plate that looks like any of the layer's filaments is left out and a hole looks like none of the
    part's filaments. As for missing material, an edge cell next to a cell showing material is not a hole. The check fails when 25% of a part's solid cells are holes, or when holes form a patch of 60 mm2 at least 4 mm inside the part. On the saved jobs good
    first layers reached 10% and 8 mm2; a peeled, folded one 392 mm2. Holes are drawn orange.
  - Reference mismatch: a hand in the reference photo blocks and bounces the chamber light, so patches of
    plate change brightness once it is gone (on the gold plate, a patch read as 21 cm2 of black filament).
    The frame around the plate (walls, gantry, rods; the plate with a 20 mm margin and the parked toolhead
    left out) cannot change during a print, so it is compared too, after the same tone-curve exposure
    match, in 8 x 8 pixel blocks. When its largest solid changed patch (blocks whose eight neighbours also
    changed) covers 4% of it, the reference no longer shows the scene and the verdict is uncertain. On the
    saved jobs a hand gave 6%; good jobs 0 to 0.5%, and 2.2% when white parts made the camera re-expose a
    lot (scattered reflections, not a solid patch). At a first-layer checkpoint that photo then becomes the
    job's reference (`cpN.json` records `base_checkpoint`); the material it already shows is left out of
    the missing and hole counts.
- **Replaying a checkpoint.** `scripts/shop_tests/failure_check_replay.cpp` reruns one comparison from
  a job folder and draws what the check saw.
- **Verdicts.** Pass: the print resumes silently. Fail: the printer holds and beeps, and a window shows
  the photo (red = unexplained material, orange = expected but not seen, green = outline of the
  lined-up G-code) next to a top view of the G-code, with Resume / Cancel print. Uncertain: the print
  resumes with no popup; the Device tab status line and the job folder record it. Without a camera
  calibration every checkpoint photo is shown for review and the print resumes after 25 s unless you
  press Keep paused.
- **Failure check service** (Preferences > General > "Failure check service", `scripts/shop_checkd/`).
  With an address set, the slicer still adds the checkpoints at upload, then hands the job (G-code,
  the printer's camera calibration, the ntfy settings) to an always-on service, which watches the
  printer, compares with the same engine and sends the phone notifications, so checks go on while the
  slicer is closed. The slicer then only mirrors it: the Device tab status line ("checked by the
  service") and, for a held checkpoint, the Hold window, recomputed from the service's photos and
  alignment so it looks the same. A service that cannot be reached at upload leaves the job to the
  slicer (the upload message says so). The service's API needs its token ("Failure check service
  token", printed at install). Install and API: `scripts/shop_checkd/README.md`.
- **Phone notifications** (Preferences > General > Phone notifications, `ShopNotify.*`). With an
  [ntfy](https://ntfy.sh) topic set (`shop_notify_topic`; empty = off, nothing is ever sent), a
  failed check also sends a high-priority notification with the job name, the checkpoint, the first
  reason and the checkpoint photo (`cpN.jpg`, uploaded as an attachment; if the server refuses the
  attachment the text is sent alone). Resume print / Cancel print in that window send a short
  follow-up. The server is `https://ntfy.sh` unless `shop_notify_server` names another one. Install
  the ntfy app on the phone and subscribe to the same topic; anyone who knows the topic can read
  it, so pick one that is hard to guess. "Send test notification" saves what is typed and sends one
  message to it, with the latest checkpoint photo attached when there is one. Pass, uncertain and review checkpoints never notify; a camera that stays dead does, once per job, and so does each checkpoint skipped because the toolhead did not park.
- **Camera calibration** (Device tab, printer idle, empty plate): the printer moves to 11 poses
  (`SHOP_CAMERA_POSE`); you click the plate corners at bed heights 10 and 170 mm and the nozzle tip
  at a 3 x 3 grid. The plate's exact size is solved for, so the printable area is only a first
  guess. Saved per printer in `shop/camera/<host>.json`.
- **Calibration with a test print** (Device tab, "Calibrate with a test print..."; modeless, needs a click
  calibration to start from): photographs the empty plate at bed heights 10 / 60 / 120 / 170 mm, puts
  17 dots (12 mm, 0.4 mm tall) spread over the bed into a new project to print with a light filament,
  and when that print completes photographs the dots at the same heights (saved at once, so a later
  problem never costs a reprint; Measure offers to reuse them). The dots' exact centres come from the
  printed G-code (downloaded from Moonraker, named by `print_stats` or, once Qidi's end G-code has
  cleared that, the job history; first-layer islands 8-20 mm across, so purge lines and skirts are
  left out); each is found in the photos near where the current calibration puts
  it (a changed patch of about the expected size, thin lines removed), giving ~60 exact points at four
  heights. Saved only when it beats the current calibration on the same points; the replaced one is
  kept in `shop/camera/testprint/<host>/`. On rendered scenes: worst error 1.7 px vs 11.5 px from clicks;
  on the Plus 4 (2026-10-12): 58 dot positions, 0.63 px average vs 12.6 px for the click calibration,
  after which every saved job lines up with no offset or scale.
- **Missed reference photo.** The reference is taken at checkpoint 0 only while the slicer runs; if
  it was closed then, a job compares with the most recent earlier job's reference (`cp0.jpg`, its Z
  from that job's `cp1.json`): the same plate and side, normally. The camera calibration's empty-plate
  photos are not used: they can show another plate or side, whose printed markings read as material.
  The status line and `cpN.json` say when the stand-in was used. A checkpoint that cannot be compared
  says why in its review window (no calibration, photo size, no reference) instead of always "not
  calibrated".
- **Late slicer.** A slicer that starts while the printer is parked can see a checkpoint just before
  its 45 s timeout resumes the print. Handling a checkpoint first resets the timeout to 60 s, and a
  photo taken after the toolhead has left the park position (X95 Y324) is discarded as missed. A
  printer that waits at a checkpoint without having parked (a checkpoint inside an excluded object,
  in a job uploaded before checkpoints left object blocks) gets `SHOP_CHECK_OK` at once and a warning
  notification: the toolhead hides the print, so that checkpoint is skipped.
- **Files.** Watched jobs: `shop/failure_check/jobs.json` (a restarted slicer resumes watching).
  Per job: `shop/failure_check/jobs/<time>_<name>/` with the G-code copy, every checkpoint photo
  (`cpN.jpg`) and its result (`cpN.json`); the last 15 jobs are kept. After a quick restart the earlier attempt's photos and
  results move to `attemptN/` in the job folder.
- **Tests.** `scripts/shop_tests/failure_check_test.cpp` (build line at the top) checks the G-code
  planner on a real job, the calibration on a simulated wide-angle camera, and the comparison on
  rendered scenes (good first layer, missing first layer, support tower, spaghetti, a part knocked
  loose, an exposure change, a tall part that stopped growing) plus two real snapshots for camera noise.
- **Limits.** Moonraker printers whose bed moves in Z (the Plus 4); uploads through the classic
  Print dialog, not `.gcode.3mf`. The bed strip under the park position (back, around X 95) is not
  checked. Material the same colour as the plate cannot be seen.

## Quick restart (Hold window or Device tab, "Quick restart...")

A print that goes wrong in its first layers (it fails the failure check, or you pause it) is printed again from
layer 1 on the same plate, without the start sequence: you clear the plate while it stays on the bed, press
Resume, the nozzle gets a quick purge at the chute and layer 1 starts again. Homing, Z tilt, the bed mesh and the
measured nozzle height are kept, so it takes a minute instead of the full start.

- **How it restarts.** The paused print is rewound in place. Klipper's `M26 S<byte>` sets a virtual-SD print's
  file position whenever the print is paused (checked in Qidi's Plus 4 Klipper source), and resuming reads on
  from there. Nothing else changes: the same file keeps playing, so the bed mesh stays loaded, the Z offset that
  the start G-code's nozzle measurement set stays, the Box tool map (`value_t<n>`) is untouched, and the end
  G-code still unloads the filament at the end. The other way, cancelling and uploading a trimmed job that skips
  the start G-code, was ruled out: Qidi's `CANCEL_PRINT` and `PRINT_END` clear the mesh (`BED_MESH_CLEAR`),
  disable the steppers (losing homing) and turn the heaters off, so the trimmed job would have to home and
  measure the nozzle again, which is the re-leveling a quick restart avoids. It would also be a new job for
  Moonraker's history and for the failure check, and would need a second upload of the whole G-code.
- **Markers** (`ShopQuickRestart.*`, no GUI). Every job uploaded through the Print dialog to a printer that has
  the macros gets two lines, after the failure-check checkpoints when there are any: `SHOP_RESTART_POINT
  POS=<byte offset>` just before layer 1, or above the failure check's reference-photo checkpoint and the moves that
  bring the bed up for it (before the start G-code's purge line) so a restart takes a new photo of the empty plate
  and draws the purge line again, and `SHOP_RESTART_LIMIT` at the start of layer 4, or just before the first
  filament change (`TOOL_CHANGE_START`, `CUT_FILAMENT`, `UNLOAD_T`, a `T<n>` naming another tool, `M600`)
  when that comes earlier: a restart prints layer 1 with the filament now in the nozzle, so it is only offered
  while that is still layer 1's filament. POS is zero-padded to a fixed width, so the marker's own length never
  depends on it. A job that starts layer 1 in absolute extrusion (M82), has no layer markers or has CR line
  endings gets no markers (the upload message says so). Exported files never carry them.
- **Printer side** (`docs/shop/plus4/quick_restart.cfg`, `quick_restart.patch`). `SHOP_RESTART_POINT` checks
  that POS equals its own `virtual_sdcard.file_position` (a macro on a line sees that line's start) and records
  it with the file size and the layer-1 hotend and bed targets, part-cooling fan and pressure advance;
  `SHOP_RESTART_LIMIT` turns the offer off. `SHOP_QUICK_RESTART` runs only on a paused print of the marked file
  past the point and before the limit, still homed. It cancels the failure check's timeout and 15-minute
  cool-down, sets the hotend and bed to their layer-1 targets, lowers the bed to at least Z 60 for room to
  scrape and turns the hotend off after 30 minutes of waiting. `SHOP_QUICK_RESTART_RESUME` (or Resume on the
  touchscreen or in Fluidd: the patch makes Qidi's `RESUME` hand over while a restart is armed for this very
  pause) reheats, restores the print's coordinate modes, purges 35 mm at the chute and wipes as Qidi's resume
  does, raises the bed back to Z 10, sets the layer-1 fan and pressure advance, saves `PAUSE_STATE` where the toolhead is (so
  `BASE_RESUME`'s return move does not go back to the abandoned layer), sets the file position with `M26` and
  resumes; the job's own moves then take the nozzle down to layer 1. The patch also makes `CANCEL_PRINT`
  disarm. `SHOP_QUICK_RESTART_CANCEL` backs out with the print still paused.
- **Slicer side** (`ShopQuickRestartDialog.*`). The failure check's Hold window shows "Quick restart..." when
  the held checkpoint is within the first 3 layers; the Device tab's shop toolbar has it for any pause. Both
  ask the printer first (paused, marked job, past the point, before the limit, `print_stats.info.current_layer`
  at most 3, homed; the same rules as the macro) and say why when it is not possible, then confirm, run
  `SHOP_QUICK_RESTART` and show the banner "Clear the plate without removing it" with Resume and Don't
  restart. Closing the banner leaves the printer waiting; the touchscreen's Resume still restarts.
- **Failure check.** `SHOP_RESTART_POINT` counts restarts (`restarts`). The slicer's monitor and the failure
  check service both read it with the checkpoint state; when it goes up they move the earlier photos to
  `attemptN/` and forget the reference photo, the first-layer alignment and the handled checkpoints, so the
  restarted print is checked from a new empty-plate photo like a new job (same G-code and job folder).
- **Power-loss recovery.** Qidi's virtual_sdcard counts executed lines for it, and `M26` does not reset that
  count, so a power-loss recovery after a quick restart would resume too late in the file. Reprint instead.
- **Tests.** `scripts/shop_tests/quick_restart_test.cpp` (build line at the top) marks real saved jobs and
  synthetic ones, reads them back the way Klipper's virtual_sdcard does (POS equals the marker's own file
  position), checks where the point and limit land, that only the markers were added and that marking twice
  changes nothing, and checks when the restart is offered.

## Not yet verified on hardware

Box sync in the UI, the mapping push, and the slot-state semantics were built from the live
Moonraker queries of one Plus 4 but have not been exercised end to end with a print. The failure
check's printer macros, camera calibration and live checkpoints have not run on the printer yet;
the comparison has only been tested on simulated photos and two real snapshots. Quick restart has not run on
the printer yet: its macros are not installed, and the marker arithmetic is tested against Qidi's
virtual_sdcard code, not a live rewind.
