# HDS Recomp 2.0 alpha 30

### Alpha 30

- Straight-down fire now uses airborne poses through the jump and fall in HD and NES modes.
- Increased heat shimmer displacement by 8% without changing its timing or range.

### Alpha 29

- In dual-display mode use the lower screen to select Original or Easy, enhanced movement, HD settings, System, cartridge and texture import. Press Start or tap Start Game on the upper screen. D-pad, A and B also operate setup. Single-display mode retains the original launcher.
- Load HD texture pack accepts the HD 2.0 ZIP or its outer distribution ZIP. The importer reads only PNG regions defined by the private build layout. Menu art, angled pose overrides, map previews and audio use the existing bundled resources. Re-run textures.py with the private pack to generate assets/hd-layout.txt before packaging.
- System → Display separates Lighting from Beam Glow. Audio gives HD Audio its own row. Controls shows a schematic of both halves of the handheld.
- Advanced has independent overlays. GAME counts simulation updates, POST counts successful upper surface submissions, UI counts lower View draws, and FIELD counts new Field bitmaps drawn. Hz reports the display mode. These counters cannot confirm physical panel scanout.
- Advanced → Cheats offers infinite energy, infinite missiles and eight equipment switches. Equipment changes take effect in gameplay, including after resuming from pause. The two beam replacements are mutually exclusive. Quick saves can retain changes. Infinite resource switches clear on return to the launcher.
- The lift room keeps its side mask on return. Death wipes the lower view to black over 460 ms and clears the actor cache at the transition to the menu. Gameplay restores the panel.
- From the private build directory run `bash ../recomp/link.sh lift && ./testgame` and repeat with restart, assist and shaft. The lift check simulates both directions with the original USA cartridge.

### Alpha 28

- The upper launcher owns selection. The lower display follows the selected option with a briefing and current button assignments.
- Easy uses terrain previews generated locally from the matching cartridge and texture pack. The shared room decoder supplies terrain only. Captured rooms supersede previews. Exploration, collection and save data remain separate. Map → Help toggles an ordered objective, compass direction and clue. It starts enabled in Easy. Direction is relative to the target and does not calculate a traversable route.
- Easy keeps wide enemy updates, pipe checks and visibility. The proximity routine tests the central 256 pixels before initiating attacks. Independent enemy scripts, existing attacks and contact damage remain active.
- Modern angled poses combine the supplied aiming art with a distance-driven stride and airborne frames. Correct the NES palette indices, buffer A while running and slightly increase initial jump speed.
- Both views fade through dark during the elevator bank switch. Mist has uniform base density across blue Brinstar. Heat follows visible lava, including side margins and real rooms in Field.
- System → Game → FPS Counter measures simulation updates and newly drawn Field bitmaps per second. These rates do not measure panel refresh. Field requests one capture per update when the UI is ready. Map polls twice as often as before.
- Existing private build folders need to run `python3 ../recomp/atlas.py` after generating textures. Use a clean prepare for the updated actor hooks. Keep the generated atlas private.

### Alpha 27

- Reconstruct the departing elevator camera from the destination slot during the bank change. Read the live PPU for the outgoing tiles. The lift test now checks HD on every frame.
- Apply aim at the cartridge projectile creation instruction after position setup. The check covers each projectile slot even when it is recycled on the firing frame. Keep the complete diagonal muzzle and extra headroom when aiming up.
- Interpret the Thor face buttons by physical position. B jumps, Y shoots, X toggles missiles and A morphs. The launcher uses A to select and B to go back. Preserve custom mappings and migrate untouched Alpha 26 defaults.
- Limit heat shimmer to air immediately above visible Norfair and Ridley pools. The phase follows simulation time. The effect runs before the actor and HUD passes, separately from room lighting. Use System > Atmosphere to disable. Run the heat harness with `bash ../recomp/link.sh heat && ./testgame` from the private build folder.

### Alpha 26

* Area handoff runs on the interruptible CPU path during elevator state 6. Map and Field accept the bank transition flag. An explored room retains an outline when terrain capture is delayed.
* Choose Normal or Easy and press Start or double tap. Easy uses a separate quick save, 99 starting energy, a full room outline map, and a suggested next objective. Its map uses the cartridge's world grid. Detail still comes from explored rooms. Suggested objectives follow a fixed order and can be hidden with Pins.
* Easy limits pipe checks and enemy activation outside the central play area. Long Beam and missiles can reach the outer widescreen margins in either mode.
* Modern Movement is optional. Tap Down to crouch, repeat for Morph Ball once acquired, or press A to morph. L2 aims low, R2 high, both up. Hold Down in midair to aim below. Jump buffering and a little extra falling acceleration assist landings. Experimental poses use static aiming frames. Check muzzle alignment, movement, missiles and room boundaries on hardware.
* B jumps, Y shoots, X toggles missiles, L1 and R1 change tabs, Select opens pause with quick save and load. This version uses a new binding profile. Choose System on the launcher to switch HD atmosphere on or off.

For optional private poses, run `python3 ../recomp/poses.py /path/to/nes.png /path/to/hd.png` from tmp20 after preparation, before compiling. Use a four-pose 96×32 NES strip and a 336×336 HD sheet with 56-pixel cells. The first four rows are Power right/left and Varia right/left. Columns are level, diagonal up, diagonal down, crouch, crouch up and crouch down. Recompile the actors object after changing the NES header. Keep artwork and generated headers private.

Run the host build, then `bash ../recomp/link.sh lift && ./testgame` from tmp20. Repeat with shot and shaft. The lift test seeds the Brinstar elevator and checks arrival and map capture in Norfair. Compile movement_test.c separately for the input and projectile checks.

Alpha 25 fixes Brinstar terrain colours to the centre of the blue and brown connecting tunnel. A smooth background blend spans the tunnel on both screens. Other areas, sprite palettes and cartridge fades keep their existing behaviour.

Alpha 24 keeps the central 256 pixels visible throughout horizontal door scrolls. The moving shaft mask only clips scenery in the outer widescreen margins.

Alpha 23 limits decorative liquid to two to four courses. The lower tabs now follow Map, Field, Samus, System for touch and controller navigation.

Alpha 22 shares the vertical fill below connected doorways between Field and the shaft margins. Floor blocks extend down three to seven courses per column before changing to shaft rock. The boundary stays fixed when switching views. Real lower rooms and liquids retain priority.

Android ARM64 port using the cycle recompiler, upstream widescreen renderer and expanded actors. The Android host presents the top screen through ANativeWindow and feeds CPU and cartridge RAM to the existing Thor progress display. System switches between the 426×240 renderer and an experimental 852×480 texture pass. Quick saves use a separate slot and app ID from 0.11.

The texture compiler takes artwork from the local 2.0 ZIP. It matches a subset of tile, palette and animation rules. The original cartridge runs without the pack patch. The host handles pack playback. Expect some original sprites, incorrect colours and missing effects. Opening Brinstar has desktop smoke coverage. Door scrolling, bosses, other regions, device audio and the secondary display need physical testing.

## Personal build on Linux x86-64

Use full Git clones of [MetroidNESRecomp](https://github.com/mstan/MetroidNESRecomp) and [nesrecomp](https://github.com/RetroPortingToolKit/nesrecomp). prepare.sh extracts selected files at pinned revisions. Use an original USA iNES cartridge file and the local HD 2.0 archive. Install gcc, git, patch, Python 3 with Pillow and DejaVu Sans Mono Bold, zip, Java 17 and the Android tools. Set ANDROID_NDK_HOME to NDK r27c, BUILD_TOOLS to Android build-tools 35, ANDROID_JAR to the API 35 android.jar, ECJ_JAR to the Eclipse compiler JAR and KEYSTORE to a single-key signing keystore. Export KEY_PASSWORD for the store and key.

Run from the project root with a fresh tmp20 directory name available.

```sh
bash recomp/prepare.sh /path/MetroidNESRecomp /path/nesrecomp /path/user.nes /path/UnZipMeFirstMetroidHD_V2_0.zip
cd tmp20
bash ../recomp/compile.sh host && bash ../recomp/link.sh host && ./testgame
bash ../recomp/compile.sh arm && bash ../recomp/link.sh arm && bash ../recomp/apk.sh
```

The desktop smoke test runs two scripted boots, switches graphics, checks audio and exercises a save and load. The signed HDS-Recomp-2.0-alpha6.apk installs as uk.thor.hdsrecomp. Select the same USA cartridge or its ZIP on first launch. Use System to save manually before quitting.

Keep tmp20 private, including the APK, extracted artwork, snapshots and generated code. See NOTICE.txt and the upstream licences included by apk.sh. Rebuild from a fresh work directory after changing headers or build flags.

### Launcher in Alpha 2

Press the Thor START button from the title screen or tap Start Game on the lower screen. On first use, select the USA ZIP or .nes in the Android picker. Successful validation starts the game. Import NES or ZIP is a separate option that returns to the menu after import. Change cartridge only replaces an installed cartridge after validation. The lower display switches to the game panel on launch and returns to menu controls on exit.

### Sprite handling in Alpha 3

For common running, standing, jumping and shooting layouts, match both helmet tiles and the feet in the current actor packet. Draw a full 2× pose once, retaining sprite priority and clipping. Remaining poses use the individual tile renderer. The compiler removes solid magenta placeholders, includes beam and effect tiles, and supplies a separate pose strip for each supported suit and firing mode. Pickups keep their mapped animation across NES palette cycling. The new private texture cache is textures-v2.bin.

The desktop smoke test counts whole poses and unmatched non-HUD sprite tiles in the opening sequence. It includes a deliberate NES-only interval, a quick save and load, and a second boot. Coverage is limited to that route.

### Pose alignment in Alpha 4

A complete pose now owns its off-grid cannon tile. Projectiles remain independent. Standing and airborne art uses a corrected horizontal offset, running animation tracks world travel, and aiming up uses full-height strips. The new textures-v3.bin replaces older caches after successful installation. Test both directions, firing while pushing against a wall, changing direction, jumping and aiming upward.

### Lighting and missile effects in Alpha 5

With HD textures enabled, System offers independent Lighting, Particles and Shake buttons. Lighting adds local glows to Samus, pickups and projectiles. Particles include ambient motes, warmer embers in Norfair and Ridley, missile exhaust and a short impact burst. Shake moves the world by at most four HD pixels for nine frames. The energy and missile HUD is composited after the effects. These options persist on the device. The NES graphics path is unchanged.

For the private desktop missile regression run `bash ../recomp/link.sh fx` from tmp20 after building host objects. Run `./fxtest 7` and `./fxtest 3` for all effects and no shake respectively. The test seeds temporary missile ammunition in its own desktop session, checks for false impacts on shots that leave the screen, and verifies the number of frames of shake after a hit.

### Environmental lighting in Alpha 6

System → Room lights controls a separate HD pass for area colour, animated fixtures, door glow and visible liquid surfaces. The existing Lighting switch controls player and projectile lighting. Particles controls the rising sparks above lava. The world pass runs before actors and the HUD. Door sprites supply the colour and position of each door light.

The texture compiler now accepts four-digit tile indices, separates the Kraid and Tourian graphics banks, and maps the original Norfair stone block to the corresponding HD sheet. Rebuild textures.bin with the 2.0 pack when upgrading. The app creates textures-v4.bin on first launch. Run the desktop missile regression with argument 15 to include room lighting.

### Alpha 7 lighting

The HD renderer uses a surface-dependent screen blend. Dark backgrounds catch little light and bright textures retain channel headroom. Doors use one continuous light per emitting strip. Fixtures have smaller source regions and shallower pulses. The liquid edge casts a short reflection, with fewer embers. The broad overhead colour wash is gone. No texture reimport is required.

### Alpha 8 camera and beams

When a scrolling room reuses a nametable before the last picture has been displayed, resolve the displayed scroll against the nearby CPU world coordinate. This preserves the PPU's fine scroll without blending frames. Run the wrap checks with `cc scroll_test.c -o /tmp/hds-scroll && /tmp/hds-scroll` from recomp. Re-run preparation in a fresh build directory for the updated renderer hooks.

The Lighting switch also controls the beam core and coloured surface reflection, anchored to the displayed projectile tile.

### Alpha 9 lower display and sound

The map samples the physical cell occupied by the player, excluding adjacent cells that the game preloads. It builds a 128 × 120 terrain bitmap from the room's tiles and attributes, using available HD textures with a console tile fallback. Each cell opens as a whole when entered. Live actors and doors drawn as sprites are excluded. Use pinch or +/− to zoom, drag to pan and tap the crosshair to resume following. Pins are filtered by exploration and collection or defeat. Quick save writes the snapshots to terrain9.bin beside the state. Rooms from earlier saves have outlines until revisited.

System contains Game, Display, Audio, Controls and Advanced. Tap the gold bars to set volume or beam glow. The player/projectile lighting master switch is in Advanced. Audio runs at 48 kHz with band-limited APU synthesis. Clear bypasses the added tone filter. Smooth and Warm mix in progressively more low-pass filtering. Tap Buffer to cycle 65, 110 and 165 ms requests, subject to Android's buffer limits. Longer buffers can prevent dropouts at the cost of latency. Underruns are cumulative for this audio track.

For desktop terrain regression, copy map_test.c to a private test build in place of the main harness when linking the host objects. The test exercises the opening corridor, including preload, and checks that adjacent terrain is inaccessible.

### Alpha 10 audio mixer

Under System → Audio, drag Master, Music or SFX in 10% steps. The new buses start at 100% and Master retains the old Volume preference. The mixer follows the driver's per-channel effect reservation and continuation flags before filtering, preserving shared-channel interruptions and the original balance at equal levels. It changes playback only. The game can still interrupt a music voice for a muted effect. Reset Audio restores all three levels, tone and buffer defaults.

For a private desktop check, use mix_test.c as the host link harness and run it with music and SFX percentages as two arguments. The test measures peak samples during the title, idle gameplay and a beam shot. It does not write audio files.

### Alpha 11

Enable HD textures and System → Audio → HD Audio for local pack playback. The host streams the supplied recordings through stb_vorbis and routes game events to the Music and SFX buses. Unmapped effects can be silent. Late game cues need testing. HD title, selection and password layouts use pack artwork, supplemental glyphs and live game state.

Quick Save now commits the game, terrain and discovery data together. Older quick saves remain readable until the first new save takes precedence. Terrain encoding runs on a separate worker. Loading refreshes the paused HUD and replaces exploration history.

From tmp20 run bash ../recomp/link.sh media followed by ./testgame and ./testgame long to check pack decoding, cue changes, state restoration and the idle title loop. Keep assets and builds private.

### Alpha 12

Vertical scrolling limits terrain and non-HUD actors to the shaft column. HD keeps the ambient backdrop in the margins. Horizontal rooms retain the expanded view. Brinstar uses world coordinates to blend its two backdrops. The Morph Ball uses eight complete frames per suit/weapon combination, aligned at the floor. Regenerate textures.bin and recompile both widescreen units after upgrading.

The host shaft test forces vertical scroll on a live gameplay frame and checks both graphics modes. It also changes the streaming cell and facing direction with a fixed camera. Real door transitions still need device testing.

### Alpha 13 and 14

In vertical shafts, only exits on the player's side of the wall reveal neighbouring terrain and sprites. Visibility is evaluated separately for each side of each visible map cell. The desktop shaft test checks a false exit and real left and right passages in both graphics modes.

On a second display, select Field or use a free L2 or R2 trigger. Tap the view or press the trigger again for Map. L1 retains pause and R1 cycles the tabs with the default bindings. The experimental view shows the next 192 game pixels below a vertical shaft, centred on the 256-pixel play area. It refreshes every second game frame. Terrain is read without marking rooms visited. Only already submitted sprites are eligible, so offscreen enemies and pickups can be absent. The upper display retains physics and camera control.

Run bash ../recomp/link.sh shaft and ./testgame from tmp20. The checks simulate camera positions with live Brinstar room data. Verify trigger events, presentation timing and physical alignment on the handheld.

### Alpha 15

Field stays on screen until manually dismissed. Connected shafts show the actual terrain below. At solid floors and in horizontal corridors the last course of floor tiles repeats with staggered blocks and darker shading at depth. This is a visual extension only. It does not unlock map cells or change collisions. During short gaps without a gameplay frame the lower screen holds its last image.

### Alpha 16

Field now resolves each column of rooms under the camera separately in either scroll direction. Display available terrain from the current area even across solid boundaries. Where there is no lower room, repeat the last 16 pixels of terrain in place with depth shading. Capture tile and palette information before sprite and effect passes to preserve local changes. Previewing a room does not mark it explored. The shaft harness checks a split view, a scrolling seam, and a change to one visible floor tile.

### Alpha 17

System → Display → Fill Tiles controls the decorative continuation in Field mode. On repeats the bottom blocks with depth shading. Off shows the plain background. Real lower rooms still render on either setting. This preference defaults to on and is saved for both HD and standard graphics.

### Alpha 18

The first row of Field filler continues the visible floor. Deeper rows rearrange whole 16×16 blocks from the same run of terrain and vary their shading slightly. Room coordinates and depth determine the pattern, so returning to the same spot restores the same arrangement. Real lower rooms and the Fill Tiles switch keep their previous behaviour.

### Alpha 19

The existing Fill Tiles switch also controls the outer margins of vertical shafts. Closed sides use stable variations of the shaft's own wall blocks at full brightness. Open sides retain the widescreen room and actors. A liquid reaching the bottom of an adjacent room continues in the corresponding columns beneath it for two to four blocks before meeting the pool bed. The lower screen also preserves liquid columns during fill. These extensions are visual only.

Run the shaft harness to compare closed margins, the playable region and genuine exits with fill off and on. The pool test uses a simulated door and Brinstar acid terrain. Check late-game liquid variants and door transitions on hardware.

### Alpha 20

Removed the depth fade and per-block brightness changes from the shaft margins and lower Field view. Liquid fill uses stable world-space offsets within its HD body texture to break up repeated lines. The original surface, real rooms, normal game lighting and Fill Tiles switch retain their existing behaviour.
