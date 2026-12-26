# Editor Maestro (Geode Mod for GD 2.2091 & 2.2081)

A 100% deterministic, humanlike Geometry Dash Level Editor assistant built with **C++23** and the **Geode SDK**, configured with a multi-target **GitHub Actions** pipeline that compiles `.geode` binaries for both **GD 2.2091 (Geode v6.1.0)** and **GD 2.2081 (Geode v5.11.2)**.

## Key Features
- **0% AI / 100% Human Craftsmanship:** Uses deterministic sightline rules, speed-portal physics, and layered architectural presets—never unpredictable neural slop.
- **Chess.com-Style Gameplay & Pre-Crash Grading:** Evaluates placements (`[!!] Brilliant`, `[!] Great`, `[+] Good`, `[?!] Inaccuracy`, `[?] Mistake`, `[??] Blunder`) and detects infinite spawn loops or blind portal hazards before playtesting.
- **Song-Sync & NONG / MP3 Support:** Sets Song IDs, imports local `.mp3`/`.ogg`/`.wav` NONG tracks, and places beat-synced gameplay and Pulse triggers.
- **One-Time Animated Tutorial:** Plays an animated 4-step walkthrough on your first editor session (replayable anytime in Mod Settings).
- **Controller & Bluetooth Support:** Native gamepad navigation (`CONTROLLER_Y` opens Maestro, D-Pad moves objects, `RB` nudges by grid step) plus cross-mod compatibility with Jukebox and BetterEdit.

## Building `.geode` Files with GitHub Actions
1. Create a new repository on GitHub and push all files from this folder.
2. Open the **Actions** tab in your GitHub repository.
3. Select **Build Editor Maestro (.geode)** and click **Run workflow** (or push a commit).
4. Download the compiled `.geode` packages from the **Artifacts** section and drop them into your `geode/mods` folder!
