# Update 9 (v1.0.9)

Vita app version `00.31` · Title ID `FNAFSCN01`

Thanks to everyone who tested Update 8 and shared screenshots and gameplay reports.

- Smoothed the Strong panorama projection to reduce jagged edges on office doors, fixtures and camera feeds.
- Preloaded the first two frames of the four regular jumpscares before each night and prioritized upcoming frames during playback. Jumpscare lengths now follow each animation's frame timing.
- Kept the white transition bars visible across rapid camera changes. Normal switches show the selected feed with the bars, and interference still plays when an animatronic moves.

### Installation

Install the new VPK over the existing release in VitaShell. Keep `ux0:data/fnaf1/` and your saves. For a fresh installation, use the Data Tool with your own supported Android 2.0.7 copy. [Installation guide](https://github.com/noxgp/fnaf1_ps_vita#installation)

Automated regression and VPK checks passed. [Testing details](https://github.com/noxgp/fnaf1_ps_vita/blob/v1.0.9/docs/TESTING.md#update-9-v109--app_ver-0031)

---

# Update 8 (v1.0.8)

Vita app version `00.30` · Title ID `FNAFSCN01`

Thanks to everyone who tested Update 7 and shared comparison clips and screenshots.

- The office pans faster with the analog stick, D-pad and touchscreen. The office, camera feeds and Options background use a stronger panorama curve based on the Android effect.
- Camera switches show the selected room with the white transition. Full-resolution feeds have a dedicated cache in Vita memory, alongside the office textures.
- The clock in the lower-right corner stays visible while the game prepares camera feeds, monitor effects, doors, lights, and gameplay audio. The clock sits six pixels farther left.
- When a texture fails to load, the game reports the unreadable file or a graphics memory error.
- **Options → Vita Options** groups the panorama strength, button layouts and remapping, and diagnostics. Choose **Soft** for the Update 7 curve or **Strong** for the Update 8 curve.
- The on-screen monitor bar hides while you hold the Vita button assigned to the monitor, as well as during touch holds and monitor animation.
- In menus, dragging highlights items. Releasing a tap confirms the item after a short delay so the selection arrows are visible. Button confirmations use the same delay.
- The startup warning can be skipped with touch or buttons. Night cards play through, and input during the newspaper or an ending can bring the fade forward slightly. The menu music plays through the newspaper and stops at the night card.
- The last gameplay view fades behind the clock at the end of a night. The 5 rolls into 6 more slowly, with the cheer starting when the 6 settles.
- The Game Over sequence opens with animated static and fades into the Game Over artwork. Extras displays availability checks inside the item cards, with active settings shown by their switches.

The maintainer tested the revised build `00.30` on a PS Vita. Automated regression checks passed. [Testing details](docs/TESTING.md#update-8-v108--app_ver-0030)

---

# Update 7 (v1.0.7)

Vita app version `00.29` · Title ID `FNAFSCN01`

- The active camera gets priority when loading textures. Rapid switches no longer restart an active white transition, and full-screen static is bounded when a feed is still loading. Speculative jumpscare and Foxy frame requests use less of the shared texture cache.
- The night card can appear while optional transition frames load. The menu music continues during the New Game newspaper and stops when the night card begins. Touching the screen lets the newspaper, night card and ending play through.
- The office and camera perspective curve is gentler. The Options background responds to the Perspective setting.
- A lit door stays lit when you look away. The monitor bar hides while held and during its opening and closing animations.
- The camera map uses the Android Radar portraits and a slower blink for the YOU marker. The 5 AM to 6 AM roll and the ending fade have been adjusted.
- The main menu shows `Update 7 (v1.0.7)` below `Ported by nox`.

The build uses the existing game data and saves. Automated checks passed for build `00.29`. [Testing details](docs/TESTING.md#update-7-v107--app_ver-0029)

---

# Update 6 (v1.0.6)

Vita app version `00.28` · Title ID `FNAFSCN01`

Thanks to everyone who tested the port, recorded comparisons and reported bugs.

### Office and controls

- D-pad and touch panning now match the analog stick at full tilt. The office can also be panned during the visible stages of a power outage.
- The office and camera perspective use a gentler curve. The office background, doors and lit patches share the same projection to keep the left doorway and Bonnie's eyes aligned during flicker.
- The door light and its hum cut out together using the Android room's random rule. The panel remains lit while the light is switched on. Pressing a jammed light button plays the jam sound.

### Cameras and attacks

- CAM 4B gives Chica priority when she shares the room with Freddy, so the feed keeps her poses in that situation. The selected feed is preloaded while the monitor is down and prioritized during the opening transition. The border and REC textures stay resident, and the REC blink starts visibly each time the monitor opens.
- Once a Bonnie or Chica attack is armed, lowering the monitor triggers the jumpscare as soon as it finishes moving. Controls lock during that transition. Breathing sounds play while the monitor is up.
- Foxy's running frames and the later jumpscare frames begin loading earlier, including when other animatronics are nearby. The running animation is interpolated between simulation ticks, and the renderer uses a loaded frame if the current one is late.

### Startup and progress

- The warning and Freddy newspaper fade in from black and fade out before the next screen. Their first frames wait for both the image and fade layer, avoiding a flash of the full image.
- The main menu prepares during the warning. It waits for the first music buffer before appearing, and gameplay audio loading runs separately from menu playback.
- New Game shows the newspaper before the night card. Continue goes straight to the saved night card. Both use the original white flashes and intro sound. After the card disappears, the Android clock appears on black while the office finishes loading.
- The Night 5 paycheck screen plays its ending music. Continue stays on Night 5 while Night 6 unlocks separately. Older saves that displayed Night 6 under Continue are corrected on load.
- Night 5 base drain and Foxy's power penalties were checked against the Android room rules. An idle-night simulation reaches 6 AM with roughly 29% power remaining before the final tick.
- The Vita app title is **Five Nights at Freddy's**. The title screen restores the original Android `v 2.0.7` label and places `Ported by nox` and `Update 6 (v 1.0.5)` in the top right, clear of the unlocked menu items and stars.

Install the new VPK over the previous public release in VitaShell and keep `ux0:data/fnaf1/` and your saves. For a fresh installation, use the Data Tool for Windows, macOS or Linux with your own supported Android 2.0.7 copy. [Installation and upgrade guide](https://github.com/noxgp/fnaf1_ps_vita#installation)

Automated regression checks passed. If you report a device issue, include your Vita model, storage type and the night or camera where it happened. [Testing details](https://github.com/noxgp/fnaf1_ps_vita/blob/main/docs/TESTING.md) · [Report an issue](https://github.com/noxgp/fnaf1_ps_vita/issues)

---

# Update 5 (v1.0.5)

Vita app version `00.27` · Title ID `FNAFSCN01`

Thanks to the players who reported the door light delay, jumpscare stalls, and main menu reset.

- **Door lights.** Preloads all four lit views, including the ones with Bonnie or Chica at the door. Toggling a light while a door is closing no longer has to load the lighting image from storage. The short, irregular light flicker remains.
- **Jumpscares.** Preloads the opening frames during the night. The scene and its audio can start as soon as the opening frame is ready, while the later frames stream during playback. If a frame is late, the renderer holds the closest loaded frame while the animation timer advances.
- **Main menu.** Pressing Circle on the title screen leaves the selection, animation, and music in place. Circle still returns from submenus.
- **Title screen.** The version label now shows **Update 5**.
- **Older installations.** Startup messages distinguish a missing public UI pack from a game-data format that needs a fresh preparation. Retrying after copying the data reloads any existing save.

If you already have a public release, install the new VPK over it in VitaShell and keep `ux0:data/fnaf1/` and your saves. Fresh installs require your own supported Android 2.0.7 copy. [Installation and upgrade guide](https://github.com/noxgp/fnaf1-ps-vita#installation)

Automated checks passed for the lighting frames, jumpscare startup and frame fallback, Circle, and the older data layouts. [Testing details](https://github.com/noxgp/fnaf1-ps-vita/blob/main/docs/TESTING.md)

---

# Update 4 (v1.0.4)

Vita app version `00.26` · Title ID `FNAFSCN01`

- Fixed CAM 1B (Dining Area) to follow the Android camera rules. When Bonnie and Chica share the room, the feed shows Chica without cycling between the two. Bonnie appears if he is still there when Chica leaves.
- The title screen now shows **Update 4**.
- The release Data Tool ZIP now includes the Windows, macOS, and Linux preparation paths.

If you already have the port, install the new VPK over the previous version in VitaShell and keep your `ux0:data/fnaf1/` folder and saves. For a fresh setup, use your own supported Android 2.0.7 copy. [Installation guide](https://github.com/noxgp/fnaf1-ps-vita#installation)

Automated checks passed, including the frame selection for both occupants and the change to Bonnie after Chica leaves. [Testing details](https://github.com/noxgp/fnaf1-ps-vita/blob/main/docs/TESTING.md)

---

# Update 3 (v1.0.3)

Vita app version `00.25` · Title ID `FNAFSCN01`

Thanks to everyone who tested Update 2 and reported these issues.

### Office and controls

- Tap a light button with the touchscreen or a mapped control to switch it on immediately. Tap again to switch it off.
- The light briefly flickers at irregular intervals while the panel button stays lit. Pulling up the monitor or looking away from the panel switches the light off.
- Seeing Bonnie or Chica at an open door plays the sighting sound once per visit, even if you toggle the light again.
- Increased the office panorama and sped up the desk fan.

### Cameras and animatronics

- Increased perspective on the camera feed. The camera map, its buttons and the HUD remain flat.
- Restored the original wide white glitch bands when opening the monitor, switching cameras, or when an animatronic moves into or out of the current feed. Camera buttons stay visible over the effect.
- Camera static animates faster. When an animatronic moves on the monitored feed, the stronger static lasts longer.
- The monitor completes its raise or lower animation before accepting another flip.
- Foxy's West Hall run preloads its frames ahead of time so the animation can advance through the sequence.
- Bonnie and Chica prefer rooms they have not visited on the current approach when an alternative is available. They can still retreat when blocked by a closed door.

### Audio and menus

- Lowered the circus music volume, reduced how often it starts, and increased its cooldown. Other random ambience is more audible and plays more often.
- **Mute Call** disappears when the call finishes.
- **New Game** always asks for confirmation.
- Pause menu touch targets are limited to the displayed options. Returning to the title or exiting the app asks for a second confirmation.
- Updated the title screen label to **Update 3**.

### Installation and testing

Already on a public beta? Install the new VPK over the existing one with VitaShell and keep `ux0:data/fnaf1/` and your saves. The prepared data format is the same.

For a fresh installation, download the VPK and Windows Data Tool and prepare the data from your own supported Android 2.0.7 copy. [Installation guide](https://github.com/noxgp/fnaf1-ps-vita#installation)

The maintainer tested Vita build `00.25` on a physical PS Vita. The Python and ARM core, renderer, asset reader, audio and UI checks passed. If you spot an issue, include the night or camera, Vita firmware and steps to reproduce. [Testing details](https://github.com/noxgp/fnaf1-ps-vita/blob/main/docs/TESTING.md) · [Report an issue](https://github.com/noxgp/fnaf1-ps-vita/issues)

---

# Update 2 (v0.1.0-beta.3)

Vita app version `00.23` · Title ID `FNAFSCN01`

### Controls

- Added Contextual, Classic and Custom layouts under **Options → Controls**. Contextual uses R for the door and Square (hold) for the light on the side you face. L or Cross raises and lowers the monitor. Classic uses L/R for the left/right doors, Square/Circle (hold) for the left/right lights, and Cross for the monitor.
- Custom supports assigning L, R and the four face buttons to individual gameplay actions. The selected layout and bindings are saved. Touch controls work with every layout.
- Hold either edge of the touchscreen to look around the office. Tap visible panels, the monitor bar or the camera map to interact. Removed the on-screen pause label. START pauses the game.

### Office, cameras and Extras

- Strengthened the office panorama and applied the **Perspective** setting to the camera feed. The camera map, labels and HUD stay flat.
- Doors open and close in about half a second and wait for the animation to finish before accepting another press. Door and light inputs require facing the side panel with the monitor fully lowered. Held lights start flickering after about 120 ms.
- When a camera has multiple occupants and only separate images are available, the feed cycles through those images. Cameras with group artwork keep their group view.
- Radar uses portraits for Freddy, Bonnie, Chica and Foxy and shows separate markers when they share a camera.
- Enabled Extras and plushies show a checkmark in a white circle.

### Timing, audio and startup

- Menu elements appear together and the menu track loads first. Gameplay audio loads in the background.
- Shortened the startup and night transitions. New Game and Continue show the night number with a small preparation indicator when needed.
- Bonnie and Chica can jam a door, and their office attack requires raising and lowering the monitor.
- Circus ambience plays less often, has a 60-second cooldown, and stops when Freddy's kitchen music starts. The outage music now has a one-in-five chance to start every five seconds, with a 20-second fallback.
- Added the **Update 2** label to the title screen.

### Installation and testing

Existing public beta players can install the new VPK over their current version. Keep the prepared `ux0:data/fnaf1/` folder and saves. For a fresh setup, download the VPK and Data Tool and follow the [installation guide](https://github.com/noxgp/fnaf1-ps-vita#installation). The tool needs a supported Android 2.0.7 copy and Windows.

The maintainer tested this 00.23 build on a physical PS Vita. Local Python and ARM regression checks passed. See [testing details](https://github.com/noxgp/fnaf1-ps-vita/blob/main/docs/TESTING.md).

---

# v0.1.0-beta.2

Restored the **Five Nights At Freddy's** app name, classic bubble icon, LiveArea background and START artwork. Vita app version and prepared data format stayed the same.

---

# v0.1.0-beta.1 — public packaging beta

First public packaging of the nox native adaptation. Vita APP_VER is 00.17; TITLE_ID remains FNAFSCN01.

- Small public VPK without original APK media, plus a local data-preparation tool.
- Formerly bundled menu/atlas/subtitle assets now load from ux0:data/fnaf1/ui/.
- External subtitle index and texture dimensions tolerate local font-pack differences; audio bank reads actual file lengths instead of assuming identical FFmpeg byte sizes.
- Original text-only launcher artwork and an openly licensed native overlay font.
- Prior 00.16 gameplay changes retained: foreground camera reads, resident static, buzz-only light sound and interpolated door movement.

Requires the supported application-data revision listed in README. Existing private v2 installations need a one-time UI data update. Saves remain compatible.

Local APK preparation and Python/ARM checks passed. The maintainer later tested 00.17 on a physical Vita.
