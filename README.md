# Metroid HDS

### Metroid HD • Dual Screen • AYN Thor

**Target release: v0.1 — first public Metroid HDS edition**

Metroid HDS is an unofficial fan project designed to bring the original NES Metroid to the AYN Thor with enhanced visuals and a purpose-built dual-screen experience. The aim is to make Zebes feel more immersive and accessible without replacing the game that made it special.

## Gameplay screenshots

Captured on the AYN Thor, showing both displays.

| New title screen & mission setup | Same Starting point, New feel! |
| :---: | :---: |
| <img src="2e5554a8-7b18-44d9-948b-9d65f1fedea6.webp" width="420" alt="New HD title screen and mission setup"> | <img src="brinstar-map.webp" width="420" alt="Brinstar opening area in widescreen"> |
| A redesigned HD intro screen and new mission setup menu, with difficulty options, enhanced movement, HD graphics and audio settings. | The opening area of Brinstar, showcasing the widescreen presentation and new HD textures. |
| **Samus equipment screen** | **Dual screen vertical and horizontal parallax effects** |
| <img src="equipment.webp" width="420" alt="Samus equipment and collection progress"> | <img src="elevator-transition.webp" width="420" alt="Dual-screen elevator transition"> |
| A new equipment and upgrade collection screen inspired by Super Metroid and Metroid: Zero Mission. | Both displays follow Samus down the elevator shaft, showcasing the scrolling parallax backgrounds. |
| **Dual-screen Field Mode** | **Lighting, particle foreground & background effects** |
| <img src="field-mode.webp" width="420" alt="Extended vertical gameplay"> | <img src="c790f34c-b071-418d-b67d-fa62e83e475e.webp" width="420" alt="Beam lighting and lava effects in Norfair"> |
| Field Mode extends the play area across both displays, alongside the new eight-directional aiming system. | New dynamic beam lighting illuminates the surrounding environment, alongside lava particle effects and heat haze. |

## What Metroid HDS adds

The current development direction includes:

- HD graphics and character artwork using the Metroid HD pack.
- Extended widescreen environments and improved presentation.
- A dedicated lower-screen interface with an exploration map, fog of war, equipment and collection tracking.
- Field Mode, extending the visible environment onto the lower display.
- Enhanced lighting, particles, missile effects and environmental heat haze.
- Modernised menus, controls and audio options.

These enhancements are under active development; coverage and behaviour may vary by room and build.

## Preserving the original Metroid experience

Metroid HDS is built around a simple philosophy: **modernise the experience, not the game itself.**

The original 1986 Metroid established a unique sense of isolation, mystery, exploration and discovery. Rather than reinventing that experience, Metroid HDS aims to enhance it through modern hardware, richer visuals and thoughtful quality-of-life improvements, whilst remaining faithful to what made the original so special.

The original world of Zebes, its interconnected environments, enemies, bosses, secrets, item progression and non-linear exploration remain at the heart of the project. There is no intention to replace the original campaign, simplify its challenges or fundamentally change how the game is played.

Even the new dual-screen mapping system has been designed with this philosophy in mind. The world gradually reveals itself as you explore, equipment appears as you acquire it, and discoveries are earned through gameplay rather than presented to you from the beginning.

Widescreen environments, HD artwork, atmospheric effects and the dedicated secondary display are intended to deepen immersion, not distract from the original experience.

Ultimately, Metroid HDS aims to offer a fresh way to experience a classic, whether you are returning to Zebes after decades away or discovering it for the very first time.

**Enhanced, not replaced. Modernised, not reinvented. Still Metroid.**

## Download and installation

Metroid HDS v0.1 is being prepared for the AYN Thor (Android ARM64). The public distribution build and local asset importer are currently in development.

### Requirements

- Metroid HDS APK (pending publication).
- Your own legally obtained original USA Metroid NES ROM (.nes).
- Aclectico's Metroid HD v2.0 graphics and music pack, available from the [original Metroid HD distribution thread on Zeldix](https://www.zeldix.net/t2058-metroid-hd). The thread also provides the separate IPS patch and alternative music packs. Exact supported pack variants will be confirmed before release.

### Planned first-time setup

1. Install and launch Metroid HDS.
2. Select your original Metroid ROM.
3. Select the supported HD pack archive downloaded from its original distribution page.
4. Allow Metroid HDS to validate and prepare the required game data, graphics and audio locally.
5. Configure your mission options and begin playing.

The public build is intended to exclude the original ROM, Nintendo-derived compiled game code and third-party HD artwork and audio. These will not be hosted as part of the APK. The import process and final compatibility requirements are subject to development and testing.

## Credits and acknowledgements

Metroid HDS builds on the work of the wider Metroid and retro-development community. Thank you to the original authors:

- [Nintendo](https://www.nintendo.com/) — original Metroid game, characters and world.
- [Aclectico — Metroid HD](https://www.zeldix.net/t2058-metroid-hd) — HD graphics and original enhancement pack. The linked community thread also credits JUD6MENT for the separate orchestral music set.
- [Matthew Stanley / MetroidNESRecomp](https://github.com/mstan/MetroidNESRecomp) and [nesrecomp](https://github.com/mstan/nesrecomp) — recompilation technology and widescreen development referenced in the HDS development work.
- [MesenCE / libretro](https://github.com/libretro/MesenCE) — emulator and HD-pack foundation used during initial development.
- [khansen / metroid-editor](https://github.com/khansen/metroid-editor/blob/master/metmap.cpp) — map layout reference.
- [Rick N. Bruns](https://www.vgmaps.com/) — original map reference.
- [Metroid USA disassembly](https://arcarc.xmission.com/Web%20Archives/6502disassembly.com/nes-metroid/Metroid_USA.html) — game memory reference.

The Metroid HDS-specific work focuses on Android integration, dual-screen presentation, interface design and graphical enhancements. Third-party code and assets remain subject to their respective licences and creator permissions. See the repository licence and source notices for the existing development code; the final release's dependency and asset permissions must be checked before distribution.

## AI-assisted development

Metroid HDS has been developed with the assistance of Codex, which has helped with writing and refining code, debugging, implementing new features and preparing project documentation.

The project's creative direction, design decisions and hands-on testing on the AYN Thor have been led by me. I believe in being open and transparent about the use of AI throughout development, whilst recognising and giving credit to the talented original creators whose work has helped make this project possible.

And, of course, a special thank you to my lovely fiancé for putting up with me, my countless projects and all the hours I've spent bringing this one to life!

## Development

This is an independent, unofficial, non-commercial fan project and is not affiliated with or endorsed by Nintendo. Metroid and its characters belong to their respective rights holders.

Please report reproducible issues with your device, build version and the affected room or feature.

