# Metroid HDS

Dual-screen Android NES frontend for AYN Thor. Previously named Atlas Dual.

## 0.11 • Enemy visibility and door transitions

[Install Metroid HDS 0.11](releases/Metroid-HDS-0.11.apk?raw=true) over 0.10. The signing certificate and existing widescreen preference are unchanged.

- Recover active enemies rejected by the HD 2.0 early visibility check before their normal draw routine. The renderer reads the current animation without changing game RAM. Enemies can remain stationary until the original engine updates them.
- Match live room buffers to the centre view and use the PPU's scrolling pages for horizontal doors. System shows **Door scroll** during a matched crossing. Extend the foreground, door and fade layers into the margins.
- Spawning, AI, projectile range and collisions still follow the original game. Some objects, vertical transitions and special effects can remain clipped or repeat. This is an experimental display extension.

The desktop regression uses the local patch's visibility routines, controlled enemy slots, an intentionally incorrect map coordinate during a simulated door crossing and the pack's full fade. Tests do not cover retail gameplay on Thor.

APK SHA-256 `f7e014c25c64f164c747f6b8bcaf91a5920451388f06dec6f8edce694a681a44`

## 0.10 • Experimental widescreen across five areas

[Install Metroid HDS 0.10](releases/Metroid-HDS-0.10.apk?raw=true) over 0.9. Your HD 2.0 pack and widescreen preference carry over. Use **System** to switch between 4:3 and 16:9.

- **Wide active** uses the live camera and the current area's room table. The decoder covers 234 room definitions across five banks. The extra terrain can show stale blocks or a mismatched neighbour near a door.
- **Side walls** continues outer background tiles in shafts, transitions or scenes that fail alignment. Missing neighbours also use this effect. It can repeat details at the edges. Menus and unsupported game states stay centred.
- **Edge sprite frames** counts frames with sprite output in the margins since launch. The renderer reads animation and placement data at the two HD 2.0 visibility checks. It uses the pack's tile rules where available and falls back to NES graphics. No changes to spawning, AI or hit detection. Unspawned enemies, objects culled earlier, special explosion offsets, custom boss routines and position-dependent HD effects may be absent or incomplete.

After the desktop build and `bash check.sh`, run `bash widescreen-test.sh /path/to/MetroidHD.zip` using the inner pack. These diagnostics exercise bank decoding, five area selections, both margins, a seam-crossing sprite, shaft fallback and scrolling. They use a test program with controlled sprite data. Retail gameplay on Thor still needs verification.

APK SHA-256 `211cd114962485eed63225d28704fd04f56a075225d5774430490cebcfbad279`

## 0.9 • Experimental widescreen

[Install Metroid HDS 0.9](releases/Metroid-HDS-0.9.apk?raw=true) over 0.8. Both builds use the same signing certificate. Keep your existing HD 2.0 pack.

On the lower screen open **System** and tap **4:3 / Original**. Look for **16:9 / Brinstar active** in the opening horizontal corridor. Tap the same control again to restore 4:3. The setting persists.

The renderer adds 86 HD pixels on each side of the original 512 × 480 frame in four supported rooms. It checks the scene against the live tile data before extending the view. Unsupported scenes stay centred. At corridor boundaries a side may stay black. Scenery can show seams or stale breakable blocks. Enemies, pickups, projectiles and interactions remain within the original game rules.

After the desktop build and `bash check.sh`, run `bash widescreen-test.sh /path/to/MetroidHD.zip` with the inner V2.0 ZIP. This checks fallback, scrolling and both margins with a diagnostic program and a controlled backdrop. The diagnostic does not run the retail game. Android gameplay remains unverified.

APK SHA-256 `91444766efd90ef201633b244640cc6cba12b48a0898bc7d8773fdb3d082b825`

## 0.8 • Exploration HUD

[Install Metroid HDS 0.8](releases/Metroid-HDS-0.8.apk?raw=true) as an update. The signing certificate matches 0.7.

Map and World Map reveal visited cells only. The HUD hides future areas, unearned equipment, blank groups and undefeated bosses. Collected pins can be toggled. The new item meter counts 37 distinct upgrades and expansion pickups. Duplicate sources of one ability count once. Boss bonuses and doors are excluded.

Use System → Quick save before leaving and Quick load to restore exploration. A fresh launch starts with a blank map. Pre-0.8 saves lack a matching exploration snapshot, so mapping resumes from the loaded position. Older saves may omit previously swapped beams until observed again.

Desktop tests covered reveal rules, marker visibility, progression, menu navigation, inventory extremes, ZIP handling and signatures. Real game telemetry, quick loads and display routing still need a Thor playtest.

APK SHA-256 `9d9dc6403ed82181bcd915769a78be03f1bb1961051aa104dcfe1533755626c2`

## 0.7 • HD pack artwork

[Install Metroid HDS 0.7](releases/Metroid-HDS-0.7.apk?raw=true) as an update. Retain the existing app data. The signing certificate matches 0.6.

With the standard V2.0 pack already imported, the launcher reads the title background, wordmark and font from your device. The Samus tab uses the pause menu panel, glow, Power Suit and Varia Suit portraits, and item labels. Equipment changes follow the live game flags. No external graphics or music are included in this APK.

* If you see the fallback title, check System → Artwork. HD indicates pack artwork. SET indicates an image you selected yourself. Restore defaults removes your custom picture copies and returns to the pack.
* If the pack is missing, select Import HD ZIP from the mission menu. The outer archive and the inner pack are both supported.
* Desktop preview checks used V2.0 graphics and simulated inventory data. Controller, navigation and ZIP tests passed. Check on-device display and real upgrade transitions on a Thor.

APK SHA-256 `76f93c0b503c85eb47df21a85a91feb7e058bdc7f8ebc5e3ad54590330557d1a`

## 0.6 • Thor test build

[Download Metroid HDS 0.6](releases/Metroid-HDS-0.6.apk?raw=true) · [Screen preview](releases/Preview-0.6.jpg)

Install over 0.5 using Update. The app label and icon changed. The package ID, certificate, imports, controller settings and save paths are unchanged. Keep the prior installation intact. APK SHA-256 `4c30872166cd7a831337e3bc92f511c3e4fece3226d855bd53fd4d11083d7f56`.

![Metroid HDS desktop layout previews with simulated gameplay data](releases/Preview-0.6.jpg)

* Press Start or tap the title, then choose Start HD with your existing import.
* The lower tabs are Map, Samus and System. Choose System → Controls to remap, then tap System to return. Controls are also available from the launcher under System.
* From the launcher choose System → Artwork to select a landscape title image and individual standard and Varia portraits. Use a transparent PNG with a single pose for each portrait. The Varia portrait is used when its upgrade flag is set. Images are stored privately on your device. Restore defaults removes only these local artwork copies.
* The built-in title lettering, orbital background and equipment diagram are original. No game screenshots, sprites or HD pack files are bundled. Gameplay pack import and custom menu pictures are separate.
* Desktop checks covered title navigation, controls, item flags, boss tracking, ZIP import handling, APK signatures and sample layouts. Physical display routing and the Android image picker still need a device test.

## Earlier builds

## Atlas Dual 0.5 • Thor test build

[Install 0.5](releases/AtlasDual-0.5.apk?raw=true) as an update over 0.4. Keep the existing app installed to retain its data. Same package and verified signing certificate. APK SHA-256 `42fd5ed7cf213b8018b896af90319ab65cffa18ef5a178958f4f20aacd86bec5`.

![Desktop layout previews with synthetic data](releases/Preview-0.5.jpg)

These are desktop layout previews with synthetic data. Android fonts and the actual map will differ.

* Navigate the launcher by touch or D-pad and A. Select Controls to change bindings before starting, or tap the Controls tab during play. Select an action, then press a gamepad button. Back cancels. Duplicate choices swap. Rebinding during play pauses the game. Resume from System. Directions and Android Back stay fixed. Trigger bindings require Android button events.
* X switches between Follow Me at 2.5× and World Map. Tracking centres on your current room. Drag to explore freely, then tap Follow Me to return. The last explicit mode choice is saved.
* Suit shows current upgrades grouped by weapons, suit and movement, plus tank counts and missile capacity when available. The original armour diagram changes colour with the suit upgrade.
* Playback starts with buffered audio and runs on the sound device clock. Check System for audio underruns after a few minutes in HD. Compare with Play without HD if sound still skips.
* Desktop checks passed for controller swaps, map centring at 1,024 positions, world bounds, pickup flags, boss tracking, state rollback, ZIP handling and APK signatures. Audio, physical controls and dual-display behaviour still need a Thor playtest.

## Atlas Dual 0.4 for Android ARM64

[Download the tested APK](releases/AtlasDual-0.4.apk?raw=true) · [Test results](TESTS.txt) · [GPLv3](LICENSE)

Version 0.4 booted and loaded on the owner’s AYN Thor. The desktop test notes below describe separate checks. The APK in releases is the original signed build. Its SHA-256 is `afc657644943b0aec043fa2b67cad2a7c973d44e1ddecc62d050fd04e792299a`.

Use `develop` for ongoing changes. Keep your ROM, HD pack and signing keys outside version control.

Experimental standalone NES frontend built for the AYN Thor. No Nintendo game, art, audio, patch or third-party enhancement pack is included. Probe.nes is an original hardware diagnostic generated by app/probe.py. The app runs offline and uses Android's document picker.

## Upgrade from 0.1–0.3

Close the old app, open AtlasDual-0.4.apk and select Update. Keep the old installation and its private data in place. If the installer refuses, stop and keep the exact error. Do not uninstall. Game, pack, map history and save naming are unchanged. This release is signed with the same local certificate. Do not redistribute a signing key.

## 0.4 startup fix

The Android frontend now renders each HD frame only through the libretro path. The desktop decoder previously ran simultaneously on the same tile and condition objects. The renderer also skips incomplete tile buffers and out-of-range background blocks. Standard NES playback keeps its original path. Large tile rule lists are filtered for the current frame using frame-wide memory and timing tests while preserving per-pixel conditions and ordering.

Tap Start HD with the existing import. Test the title screen before touching quick load. If Android terminates the process, reopen the app and read the message on the launcher before playing again. The local record stores coarse startup milestones and, on Android 11 or newer when available, displays the most recent process exit reason. The report is a clue, not a precise crash log. A force stop or Android reclaiming a background process can also leave a record.

After building the Linux test and running check.sh, use python3 hdregression.py /path/to/MetroidHD.zip with a trusted local inner archive to check two cartridge configurations and repeat launches. The script uses the supplied manifest and image filenames, blank test images, and original test programs. It skips all audio, retail ROMs and pack patches.

## 0.3 HD loader fix

Press Start HD with the existing import. Check System on the lower display after the title screen. HD GRAPHICS ACTIVE reports that the HD renderer has called a custom tile or background drawing path since launch. The status is not based on scaling alone. The number of paths fixed records case-insensitive lookups. File lookup prefers an exact path, handles Windows separators and accepts only a unique case-insensitive alternative. Missing required PNGs now stop HD startup with the name and line. Missing optional backgrounds can still be skipped. For example, the Google Drive archive omits LavaAirGlow0.png. No missing artwork is supplied by this build.

The 0.2 loader could save unmodified NES state under a pack profile when HD loading failed. Do not quick-load such a state into the patched game. Start from the title screen to test. No save conversion is performed.

## Lower display

The top strip shows energy and the current region. Room count gives way to ammo when unlocked. The blue grid shows only explored cells. Area boundaries and corridor joins are approximate. Drag to pan, use Follow Me to centre and tap a confirmed pin for details. R1 cycles Map, Samus and System. The inventory lists acquired abilities, including observed beam swaps.

The US history reader skips doors. Boss detection uses statue flags and the final escape timer. The meter uses game memory and observed upgrades rather than a built-in game percentage. Patched layouts and incomplete pickup histories can affect accuracy.

## First run

1. Switch on the lower screen. Launch Atlas Dual on the upper display. Disconnect external displays for this test. The app uses the first active secondary display it can present to.
2. Tap System → Test displays. The top should cycle colours. Hold A for green. Look for a 512 × 480 readout on the lower screen (overscan settings can change height). Left and right move the marker. The test uses its own files, a minimal 2× pack and no game assets.
3. Try System → Quick save, move, then tap Quick load twice. Press Back to return to the launcher. Save before leaving. Quick save overwrites the single slot for that profile. Imported data and saves are private to this installation. Uninstalling clears them.
4. For the Aclectico Google Drive distribution, the complete UnZipMeFirstMetroidHD_V2_0.zip or its inner OpenMeMetroidHD/MetroidHD.zip is supported. Import your own original unpatched US Metroid .nes file, then import a trusted Metroid HD 2.0 ZIP with exactly one hires.txt and all referenced files inside its folder. Keep filenames and case intact. If you have a 7z, multiple variants or nested ZIPs, extract the desired variant and zip its folder first. Limit 2 GiB extracted and 24,000 entries. Allow space for the previous pack during replacement.
5. Press Start HD when a pack is present. A pack with patch records must list the exact ROM hash. The resolution in System is the actual video output. A width near 256 suggests the pack did not activate. A higher value verifies scaling only. Check the artwork too. Use Play without HD to isolate pack problems.
6. Use D-pad or left stick, A, B, Start and Select. L1 pauses emulation, R1 cycles tabs. With one display R1 also shows and hides the panel. Tap map + or − to zoom, drag to pan and tap Follow Me to recenter. In System, tap Quick load twice to confirm.

## Limitations

No physical Thor or retail ROM was available for verification. The desktop smoke test exercises the shared frontend and modified core. It cannot validate Android display routing, touch, timing, graphics substitutions in a specific pack or audio playback on the device. The game HUD stays visible. Map coordinates are screen cells, not exact player pixels. The map colours identify visited sectors. Stock US RAM assumptions may need adjustment for hacks. Equipment flags and health are read-only estimates. Marker assumptions are listed above. Save states are experimental and specific to the ROM and hires.txt contents. Back up important game data separately. This build is locally test-signed.

## Building

Linux x86-64, Bash, Java 21 runtime with keytool, Python 3, zip, make, readelf. Put these unpacked tools next to this README (names below are paths used by the scripts).

* android-ndk-r27c from Google's android-ndk-r27c-linux.zip
* android-15 from Google's build-tools_r35_linux.zip (Build Tools 35.0.0)
* android-35 from Google's platform-35_r02.zip
* ecj.jar from Maven Central org.eclipse.jdt ecj 3.38.0

Run bash core.sh, bash java.sh, then bash package.sh. The last step creates a local debug key if needed. Use your own release signing process for distribution. A rebuild signed by a different key cannot update the test installation in place.

Run python3 ziptest.py to test nested ZIP handling. Run bash navtest.sh for the standalone navigation tests. Optional Linux test with GCC development headers and libraries installed: bash testbuild.sh followed by bash check.sh. Run from the project root. For a clean build after moving the project, remove the generated .o and .pch files and the Libretro/obj folder first.

## Source and licence

GPL version 3. See MesenCE-master/LICENSE and the notices in individual source files. MesenCE from https://github.com/libretro/MesenCE commit 355db60085898d413a5283b754295bc4419b4b69. Modified 29 December 2026 for this build. The included core enables HD packs, forwards the completed NES HD frame to the libretro filter, exports four cartridge counters, two statue flags and the bounded item log and adjusts the NDK build. The original app and test harness are in app/. The unmodified upstream desktop UI is unnecessary for this target.

Map layout reference https://github.com/khansen/metroid-editor/blob/master/metmap.cpp
US RAM labels https://arcarc.xmission.com/Web%20Archives/6502disassembly.com/nes-metroid/Metroid_USA.html

## Experimental ARM64 recomp

See [the private build guide](recomp/README.md) for HDS Recomp 2.0 alpha 1. The 0.11 app remains separate.
