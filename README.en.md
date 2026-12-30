# Blood Engine

**English** | [Русский](README.md)

A self-contained 2D/3D game engine and editor written in [Blood](https://github.com/anomalyco/blood). Rendering, physics, animation, audio, networking, the scripting runtime and the editor are its own code; the external pieces are the Blood compiler, ANGLE/OpenGL ES, and third-party libraries/SDKs (DLSS, FidelityFX, Vulkan loader, etc.).

> This is **not** the Blood language. Blood is a separate MIT-licensed project, and this engine is a large program written in it. A full local distribution ships the `blood-0.0.27-windows-x86_64/` compiler next to the engine; it is needed only for building, not for running the prebuilt `.exe` files.

## Download

Ready builds are on the [releases page](https://github.com/asde2/blood/releases/latest). Unpack the archive on the system where you are going to run it. Step by step for every device, phones included: [How to run](#how-to-run).

| System | File | Needs |
|---|---|---|
| Windows | `BloodEngine-*-Windows.zip` | Windows 10 or 11, 64 bit |
| macOS | `BloodEngine-*-macOS.zip` | macOS 13 or newer, Intel or Apple Silicon |
| Linux | `BloodEngine-*-Linux.tar.gz` | Ubuntu 22.04 or newer, Fedora, Arch, SteamOS, 64 bit |

> The macOS build is new. It was tested through a compatibility loader, not on a real Mac yet. If you have one, please tell in [Issues](https://github.com/asde2/blood/issues) how it went.

## Screenshots

<table>
<tr>
<td colspan="2"><img src="docs/screenshots/falling-tree.jpg" alt="A cut tree falls and becomes blocks again"><br><sub>A cut tree falls and becomes blocks again</sub></td>
</tr>
<tr>
<td width="50%"><img src="docs/screenshots/voxels.jpg" alt="Voxels break where they are hit"><br><sub>Voxels break where they are hit</sub></td>
<td width="50%"><img src="docs/screenshots/voxels-editor.jpg" alt="Voxels in the editor: brush and colors"><br><sub>Voxels in the editor: brush and colors</sub></td>
</tr>
<tr>
<td width="50%"><img src="docs/screenshots/rain.jpg" alt="Rain, wind and cloth"><br><sub>Rain, wind and cloth</sub></td>
<td width="50%"><img src="docs/screenshots/snow.jpg" alt="Snow settles on top"><br><sub>Snow settles on top</sub></td>
</tr>
<tr>
<td width="50%"><img src="docs/screenshots/blocks.jpg" alt="Block world: a house, a bag and torches"><br><sub>Block world: a house, a bag and torches</sub></td>
<td width="50%"><img src="docs/screenshots/blocks-cave.jpg" alt="A cave with crystals"><br><sub>A cave with crystals</sub></td>
</tr>
<tr>
<td width="50%"><img src="docs/screenshots/blocks-editor.jpg" alt="A block world in the editor: brush and palette"><br><sub>A block world in the editor: brush and palette</sub></td>
<td width="50%"><img src="docs/screenshots/blocks-snow.jpg" alt="Mountains and snow"><br><sub>Mountains and snow</sub></td>
</tr>
<tr>
<td width="50%"><img src="docs/screenshots/editor.jpg" alt="Scene editor"><br><sub>Scene editor</sub></td>
<td width="50%"><img src="docs/screenshots/music.jpg" alt="Music studio: time line, clips made by functions"><br><sub>Music studio: time line, clips made by functions</sub></td>
</tr>
<tr>
<td width="50%"><img src="docs/screenshots/physics.jpg" alt="Physics: an explosion, bricks and glass"><br><sub>Physics: an explosion, bricks and glass</sub></td>
<td width="50%"><img src="docs/screenshots/race.jpg" alt="A race: a car with suspension, day and night"><br><sub>A race: a car with suspension, day and night</sub></td>
</tr>
<tr>
<td width="50%"><img src="docs/screenshots/terrain.jpg" alt="Terrain and materials in the game"><br><sub>Terrain and materials in the game</sub></td>
<td width="50%"><img src="docs/screenshots/materials.jpg" alt="Node editor of materials"><br><sub>Node editor of materials</sub></td>
</tr>
<tr>
<td width="50%"><img src="docs/screenshots/cutscene.jpg" alt="Cutscene with subtitles"><br><sub>Cutscene with subtitles</sub></td>
<td width="50%"><img src="docs/screenshots/shaders.jpg" alt="Custom shaders"><br><sub>Custom shaders</sub></td>
</tr>
<tr>
<td width="50%"><img src="docs/screenshots/editor-2d.jpg" alt="2D mode with tiles and lights"><br><sub>2D mode with tiles and lights</sub></td>
<td width="50%"><img src="docs/screenshots/split-screen.jpg" alt="Two players on one screen"><br><sub>Two players on one screen</sub></td>
</tr>
<tr>
<td width="50%"><img src="docs/screenshots/dialogues.jpg" alt="Dialogue graph"><br><sub>Dialogue graph</sub></td>
<td width="50%"><img src="docs/screenshots/languages.jpg" alt="The same script in 21 languages"><br><sub>The same script in 21 languages</sub></td>
</tr>
<tr>
<td width="50%"><img src="docs/screenshots/interface.jpg" alt="Editor of game menus"><br><sub>Editor of game menus</sub></td>
<td width="50%"><img src="docs/screenshots/build.jpg" alt="Building for seven targets"><br><sub>Building for seven targets</sub></td>
</tr>
</table>

## Ideas and bugs

- Have an idea? [Suggest it](https://github.com/asde2/blood/issues/new?template=idea.yml). Anybody can, and [all ideas are here](https://github.com/asde2/blood/issues?q=is%3Aissue+is%3Aopen+label%3Aidea).
- Something is broken? Open an [issue](https://github.com/asde2/blood/issues/new/choose).

## At a glance

| Item | Count |
|---|---|
| Engine core (`engine`, version 0.7.0) | 157 `.blood` files, about 70,000 lines |
| Editor (`editor`, version 0.7.0) | 55 `.blood` files, about 22,000 lines |
| All workspace packages | about 121,000 source lines (Blood, C, JS, Python, Swift, Java) |
| Automated tests in code | 386 `test` blocks (295 in `engine`, 70 in `editor`, the rest in supporting packages) |
| Game scripting languages | 21 |
| Languages of the editor | 8, and your own can be added inside the editor |
| Demo project | 20 scenes, 107 scripts, 84 textures, 15 models, 17 effects, 13 shaders, 10 materials, 5 animations, 3 screens, 2 cutscenes, 1 dialogue |
| Built-in documentation | 36 HTML pages in `engine/build/docs/` |
| Starter scripts and templates | about 100 files, including examples for all 21 languages |

The engine and editor are early versions (0.7), and the API is still changing. The Blood 0.0.27 compiler is pre-alpha; its README has separate warnings about cryptography/TLS and about changes without backward compatibility.

## Features

### Scenes, objects and hierarchy

- A scene is a JSON file in `levels/`. The project (`project.json`) defines the name, starting scene, window size, graphics, language for new scripts, multiplayer and other settings.
- 2D and 3D in one editor: a 3D view, a side view (2D with gravity) and a top-down view (2D without gravity). 2D has an orthographic camera, sprites, draw order and a crisp-pixel mode.
- Object types: cube, sphere, cylinder, cone, model, sprite, camera, sun, lamp, spot light, particles/effect, sound, text, empty object, group, tilemap, terrain and block world. Scripts create objects with `GameObject.Create`, `Instantiate` and `Destroy`.
- Group hierarchy: children inherit the parent's position, rotation and scale; scripts can reparent objects (`parent`) and inspect children (`childCount`).
- Prefabs live in `assets/prefabs/` and are available in every scene. Each prefab instance is independent.
- An object can have several scripts. There is object pooling (`Pool.Warm/Get/Return`), `OnSpawn`/`OnDestroy` events, and automatic reuse of slots freed by destroyed objects so long sessions do not grow without bound.

### Graphics

- OpenGL ES 3.x through EGL/ANGLE; the backend is Direct3D 11 or Vulkan on Windows, Metal on macOS and the native driver on Linux. `gles/` also contains a raw FFI layer: 357 GLES 3.2 functions and 44 EGL 1.5 functions.
- Batching/instancing: identical objects are drawn together (the project claims "one draw call for a thousand identical cubes").
- Sun with a shadow map; soft, hard, "live" and toon shadows; shadows from lamps and spotlights, with the nearest lights chosen when there are too many. Per object you can disable shadow casting or receiving, or keep only the shadow. Texture cutouts produce shaped shadows.
- Procedural sky (color, clouds, stars) or a custom 2:1 panorama / 4:3 six-face cubemap; sky rotation and brightness. HDR files are not read.
- Fog, ambient light, corner darkening (AO-like) and contact shadows in corners.
- Post-processing: bloom/glow, exposure, contrast, saturation, vignette, sun rays, filmic look, full-frame tint and a custom fullscreen shader.
- Anti-aliasing: MSAA 2x/4x/8x, FXAA, SMAA 1x and TAA.
- Upscaling: plain stretch, FSR 1, temporal upscaler (TAAU), NVIDIA DLSS (RTX 20–50) and AMD FSR 4 with FSR 3 fallback. Internal render scale is 67/58/50/33 %, plus a sharpening amount. DLSS/FSR require Direct3D 11; there is no frame generation.
- Quality presets Low/Medium/High/Ultra, with individual controls for shadows, samples, render scale, bloom and corners. FPS and draw-call statistics (F3), screenshot (F12).
- Grass that moves in the wind and bends under feet. It does not grow on roads, floors or under water.
- Decals: bullet marks, cracks, puddles, road marking. They lie on any surface.
- Baked light: lamps and the sun bounce off the walls; the baking runs inside the editor.
- Weather (rain, snow, storm, fog) and a day and night cycle.
- Whatever is hidden behind walls is not drawn.

### Materials, shaders and effects

- A material is a separate file in `assets/materials/` that can be shared by many objects. There is a simple mode (color, texture, shine, metal, bump, opacity, glow, texture flow) and a node editor like those in Blender/Unreal.
- Material maps: color, normal, height, roughness, metal, ambient occlusion, emission. Bump can be derived from a color image. Layers — snow, dirt, rust, moss, dust — each with placement rules. Special properties: clearcoat, fuzz, subsurface (skin/leaves), transparency.
- Built-in materials include gold, steel, glass, neon, lava, brick, rock, planks, wet stones and red plastic; built-in node presets include rusty metal, brick with snow, live lava, water, hologram, marble and lacquered wood.
- Custom GLSL shaders (`.glsl` in `assets/shaders/`) with `surface`, `vertex` and `screen` entry points. A `uniform` with an initial value becomes an editor field and can be changed from scripts (`SetFloat`, `SetColor`, `SetTexture`). Built-in shaders include water, lava, grass, hologram, dissolve, toon, shield, rainbow, outline and fullscreen retro/pixels/night/rain.
- Effects are `.fx` files made of particle layers: emission shape, count and delay, speed, gravity, wind, drag, floor bounce, texture/frames, size and color over lifetime, glow, rotation and environment lighting. There are 17 built-in effects: fire, smoke, explosion, sparks, muzzle flash, splashes, magic, portal, heal, dust, rain, snow, leaves, fountain, fireworks, teleport and hit.
- Ribbon trails behind moving objects (lifetime, width, color, glow).

### Animation

- Custom clips in `assets/animations/` (`.anim`): tracks for position, rotation, scale, color, glow, visibility, frame, texture and calls to script functions. Keys can be dragged along the timeline; interpolation can be smooth, linear or stepped. A clip stores offsets from the base pose, so any copy of the object can use it.
- Timeline in the editor (F8): new animation, length, loop/once mode, keys, tracks and preview in the scene.
- Frame-by-frame 2D animation: a sprite from a sprite sheet (columns, rows, frame, FPS) or an image-swap track.
- Skeletal models: `.glb` and `.gltf` with bones, meshes, textures and embedded clips (idle/walk/run, etc.); `Play`, `CrossFade`, `PlayOnce`, `Stop`. FBX is not read; convert it to GLB in Blender.
- One-line Tween animations: `Tween.Move/Rotate/Scale/Color/Value`, `PingPong`, `Stop`, in/out/inOut/linear/back/elastic/bounce easing and an end callback.
- Signals between scripts: `Events.Emit/On/Off`.
- Cutscenes (`assets/cutscenes/`): a separate timeline with tracks for the camera, movement, animation, sound, subtitles, fade, show/hide, effects, shake, actions and dialogue. The camera can look at an object; there is a "camera eyes" preview and skipping by holding Space/Enter/Escape.

### Physics, collisions and navigation

- A custom physics engine: bodies are described by signed distance fields (SDF), and collisions are tested by sampling points. Shapes: boxes, spheres, cylinders and cones; a body can consist of several shapes.
- Body modes: "Stands" (static), "Falls" (dynamic), "Walks" (capsule character) and "Passes through" (no collision). There is gravity, sleeping, stacking boxes, rolling balls, slopes and pushing objects.
- A model can automatically produce up to 4/8/16/32 bounding boxes. The centre of mass is computed from all shapes.
- Hitboxes: a custom body that may differ from the visual, plus named zones ("Head", "Sword", etc.). Zones do not push, but rays and scripts can detect them. `Physics.Raycast` returns the object, point, normal, distance and zone; there are `OnHitboxEnter`, `SetHitbox`, `HitboxTouches`, `HitboxPosition` and a debug wireframe display (F4).
- Navigation without baking: grid pathfinding against the current colliders; doors and obstacles are accounted for automatically. `MoveTo` leads to a target, `FindPath` returns a path, `Debug.ShowPaths` displays it. Step up 0.4 m, drop 2.5 m; top-down 2D works the same way, and in side-view 2D an object walks toward its target and jumps when blocked.
- A spatial grid for fast nearby-object queries.
- Joints: hinges, ropes, springs, sliders, motors and welds. They break under a heavy load if you give them a strength.
- Water with swimming, ladders, trampolines, conveyors, air streams, sticky and slippery surfaces.
- Explosions with a shock wave, breakable objects, thrown projectiles, carrying things by hand.
- Four-wheel cars with suspension, drifting and a handbrake; side-view 2D cars too.
- Ragdolls for models with bones: a character falls, can be pushed and gets up again. Hands reach for objects and feet stand on steps (inverse kinematics).

### Realism

- One wind for the whole scene: it bends grass and trees, carries smoke, rain and snow, moves cloth and ropes, pushes light things. Behind a wall it is calm.
- Rain wets surfaces and leaves puddles with rings, snow settles on top, under a roof it stays dry.
- Cloth: flags, curtains and canopies that the player and things push aside.
- 14 materials with their own weight, friction, bounce and sound. Steps sound different on grass, wood and stone.
- A sky with a red sunset and haze, cloud shadows, eyes that adapt to light.
- Three kinds of physics to choose from: game, like in life and cartoon. They can change while the game runs.

### Voxels

- A separate object type made of small cubes, up to 400 thousand in one object. It can be moved, turned and dropped.
- A brush in the editor: build, remove, paint, fill, mirror along two axes. Eight ready shapes.
- A cube, a sphere, a `.glb` or `.obj` model turns into voxels with one button, colors included. `.vox` files from MagicaVoxel open directly.
- Destruction: hits, explosions and scripts knock cubes out where they land. A part without support comes off and falls with its own weight.
- Script commands: `Dig`, `AddVoxels`, `PaintVoxels`, `MakeVoxels`, `Crumble` and the event `OnVoxelsBroken`. Holes are kept in saved games and seen by everybody over the network.

### Block worlds

- A separate object type: a huge world of blocks that makes itself around the camera and never ends. Six kinds: normal, mountains, islands, floating pieces, flat and empty.
- Meadows, forests, deserts, snow, sea, caves, ore and lava. The same world number always gives the same world.
- 47 ready blocks and your own ones: side pictures, hardness, light, transparency, plants, falling sand, water.
- Light of the sun and of torches goes into caves and fades with distance. Sand falls, water runs into pits, explosions tear holes.
- In the editor the world is built with a brush: place, dig, replace, pick a block from the world, undo.
- A ready game in one click: a player with a pickaxe, a bag, 16 recipes, four pickaxes, explosives, day and night, enemies in the dark.
- Blocks without support fall: cut a tree at the bottom, it topples over and then becomes blocks again. One button turns this on.
- 21 script commands: `Blocks.Get`, `Set`, `Break`, `Fill`, `Ray`, `Explode`, `Light` and others. Whatever is built goes into saved games and is seen by everybody over the network.

### Terrain and tiles

- Terrain is a square heightfield with water and up to six ground layers. Sculpting brushes (raise/lower/smooth/flatten/noise), painting, planting models and prefabs, automatic ground placement by height and slope. Layers have settings: texture repeat, bump, shine, tint, normal map and hidden repeats.
- In-game terrain can be dug and painted from scripts: `GetHeight`, `Dig`, `PaintGround`, `GetGround`, `SetGround`. Snow/dirt can affect character speed. Terrain edits last until the scene is restarted.
- A tilemap is one object with many cells from a tileset: brush, eraser, fill, rectangle, multi-tile selection and picker. Tiles can be solid or passable; there can be any number of layers (background, ground, foreground); thousands of cells are drawn efficiently.
- From scripts: `GetTile`, `SetTile`, `IsSolid`, `WorldToCell`, `CellToWorld` — levels can be built and destroyed while the game runs.

### Scripts in 21 languages

The same game code can be written in JavaScript, TypeScript, Python, Lua, GDScript, C#, Java, C++, Blood, Rust, C, Kotlin, Swift, Go, Dart, PHP, Ruby, Haxe, Pascal, Visual Basic and 1C. Files live in `assets/scripts/`; the language is chosen by extension. There is no need to install Python, Java, Go or compilers: the engine parses these languages itself and runs them in its own runtime. Languages can be mixed in one scene, and scripts can see each other.

- Engine commands are identical in every language and Unity-like: `transform.Rotate`, `Input.GetKey`, `Time.deltaTime`, `Physics.Raycast`, `UI.Button`, `Tween.Move`, `MoveTo`, `Rpc`, `Network.*` and so on.
- Standard events: `Start`, `Update`, `FixedUpdate`, `LateUpdate`, `OnTriggerEnter/Stay/Exit`, `OnCollisionEnter/Stay/Exit`, `OnMouseDown`, `OnSpawn`, `OnDestroy`, `OnSave/OnLoad`, `OnMenuClick`, `OnHitboxEnter`, `OnDialog*`, `OnCutsceneEnd` and networking callbacks.
- Variables marked `export` (in each language's own syntax) become object fields in the inspector. Object-reference fields are filled by drag and drop; lists of objects are supported.
- A script error does not crash the game: the file, line, reason and a suggestion for a similar name are shown at the bottom. The remaining scripts keep running.
- Hot reload: save a script while the game is running (F5 in the editor) and it is reloaded, variable values are preserved and `Start` is not called again. If the file has an error, the old version keeps working.
- The JavaScript-compatible runtime supports closures, objects, arrays, strings, `Math`, `console`, `setTimeout/setInterval`, classes, `try/catch` and more. The engine's own language also has features such as classes and value destructuring.
- The editor has a command catalogue (`engine/commands.blood`) that drives error hints, documentation and the LSP. For Zed there is `blood-lsp.exe`: command and variable completions, object/asset names inside string literals, diagnostics and go-to-definition.
- Starter scripts are grouped by role: players (2D/3D/top-down, robot, runner, shooter, weapon, first-person and third-person cameras), enemies (Chaser, Guard, Follow, Shooter, PathWalker, etc.), items (coin, key, chest, bullet), doors/buttons/platforms (Door, Button, Patrol, Lift, Spring, Lava), menus and scenes (PauseMenu, SaveMenu, OpenScene, Finish, Talker, CutsceneZone, NetworkMenu, NetworkScore, NetworkByHand, ServerRules), movement and trails.
- Block scripts: put the logic together with the mouse, without code.
- Debugger: breakpoints, stepping line by line, values of variables.
- Behaviour trees for enemies: built with the mouse, and the running branch is highlighted.
- Ready commands for inventory, quests, achievements, high scores, minimap, timers and damage numbers.

### Game UI, dialogue and localization

- Low-level immediate-mode UI from scripts: text, rectangles, buttons, sliders, bars, images, input fields and toast messages; the full API is `UI.*`, `Menu.*`, `Dialog.*`.
- The "Interface" screen editor: a tree of parts (panel, label, image, button, bar, slider, checkbox, select, input field, row, column, grid, scroll view), anchoring to edges/centre, automatic layout, list repeats (inventory, shop), visibility conditions, button actions, settings binding (`Settings.musicVolume`, `Settings.fullscreen`, `Lang.current`, etc.), Steam Deck and phone previews, and gamepad navigation.
- Live values right inside text and bars: `{Player.coins}`, `{coins}`, `{Player.hp * 100 / 80}`, `{hp:1}`, `{time:time}`, and plural forms such as `{n|coin|coins}`.
- Ready-made screens in one click: main menu, pause, settings, bars, inventory, shop and end screen.
- Dialogues: a graph of "Speech", "Condition", "Action", "Random" and "End" blocks; portraits, voice-over, up to nine replies, conditions on replies and an in-editor "Try" button. A dialogue can draw its own window through `Dialog.DrawMyself`.
- Translations: a word table in `assets/words.json`/the editor, `#key` references in text, automatic OS language selection, CSV export/import for translators and plural forms. Chinese/Japanese/Korean need a custom font; Arabic and Hebrew are not supported yet.

### Audio and music

- WAV (16-bit), MP3 and OGG playback; a custom C mixer, minimp3 and stb_vorbis decoders; many simultaneous voices, volume, pitch and 3D panning by source position.
- Built-in sounds can be replaced by your own files with the names `jump`, `land`, `step`, `coin`, `key`, `door`, `hurt`, `stomp`, `spring`, `win`, `lose`, `click` and `music`.
- Scene acoustics: reverb, room size and muffling; presets for Room, Hall, Cave, Underwater and Behind a wall.
- Sound editor: microphone recording, cut/copy/paste/overlay/trim, 26 processors (volume, speed, pitch, echo, reverb, equalizer, compressor, chorus, robot, noise reduction, etc.) and ready chains for radio, telephone, monster and cave voices.
- Sound synthesis from scratch: ready-made buttons for coin, jump, shot, explosion, etc.; parameters for tone, jitter, noise, cuts and echo; a "slightly different" variation.
- Music: a tracker with tracks, a note grid, note lengths, 16 instruments and effects; a mood-based music generator; recording from a MIDI keyboard or computer keys, metronome, quantization, `.mid` import/export; baking finished music into a single sound in the game.
- A time line as in other DAWs: tracks go down, time goes right, clips can be moved, copied, stretched and split. A clip holds notes or a **function** such as `4sin(x) + 3sin(2.5x)` that makes the notes; keys and scales, chords through `;`, drums by conditions (`n % 4 == 0`), Euclidean rhythms, chaos, Fibonacci and more.
- The listening volume is one for all projects, and new tracks remember the volume of their instrument.
- Hosting of 64-bit VST3 and CLAP instruments and effects in the editor (plugin window, state saving, parameter knobs in the editor). Plugins do not ship with the game — audio is baked. VST2 and 32-bit plugins are not supported.

### Networking and co-op

- Host and dedicated-server modes (Windows/Linux). Connections use TCP (reliable, ordered messages) and UDP (fast messages); LAN game discovery; connect by IP; default port 7777. A dedicated server accepts up to 31 players by default; `server.json` defines its title, port, password, starting scene and tick rate.
- Ownership model: every object has an owner. Scripts and physics for shared objects run at the owner (usually the server/host); everyone else sees the synchronized state. Each computer controls its own player. A pushed shared crate temporarily changes owner to the player who pushed it. Late joiners receive the current state.
- Synchronization: position/rotation/scale, appearance, animations and script fields (including manually selected fields, even ones not marked `export`). Default rate is 20 times per second, with a 0.11 s interpolation delay. Per-object rules and rates can be set.
- RPCs: `Rpc` (everyone, including yourself), `RpcOthers`, `RpcServer`, `RpcOwner`, `RpcTo(player, ...)`; calling a function on another player's object automatically routes it to that object's owner. There are `isOwner`, `ownerId`, `OnPlayerReady`, `Network.Spawn/Destroy` and `Network.SetOwner/Sync`.
- Shared values: `Network.Set/Get` (score, wave, time) are sent to late joiners. Player join/leave/ready events, `OnMessage` and `Network.Info` are available.
- Engine rules can be toggled individually (`NetRules`): objects, players, spawn, push, calls, sounds, scene, leave, place, look, clips, fields, rate and delay. Everything can be disabled (`Network.Manual()`), leaving only transport: `Network.Send`, `Network.SendFast`, `Network.On` and `Network.time`.
- Host-side checks: `AllowJoin`, `AllowMove`, `AllowChange`, `AllowCall`, `AllowMessage`, `AllowSet`, `AllowSpawn`, `AllowDestroy`, `AllowOwner` and `AllowScene`. Returning `false` or raising an error denies the action. There is no automatic anti-cheat — checks are written in scripts.
- Dedicated server: console commands `status`, `say`, `kick`, `scene`, `restart`, `set` and `stop`; custom commands through `OnCommand`; `Network.isDedicated`; the same scripts run on the server. Network games are not saved; all players must have the same game version; if the host leaves, the game ends.
- Local co-op: up to four players, split screen (each camera gets a region of the window) and different input devices (WASD+mouse, arrow keys, gamepads). DLSS/FSR are disabled in split-screen mode.

### Saves, settings and localization

- A full game save stores transforms and velocities, what was destroyed or spawned, every script variable, lists, `Invoke` timers, weather/lighting and the current scene. Slots carry a name, note, scene, date, play time and screenshot. Auto-save (`Save.Auto(60)`) and manual saves (`Save.Game/Load/Has/Delete/List`) are available.
- "Game-wide values" set through `Save.Set/Get` survive scene changes and are stored in saves. `PlayerPrefs` holds cross-slot values such as records and settings.
- Player settings: resolution, fullscreen, vsync, FPS limit, mouse sensitivity, sound and music volume, quality, shadows, anti-aliasing, render scale, edge smoothing, upscaler and language. Only differences from the project defaults are written to `settings.json`.
- Localization: `#key` in text, `Lang.Get/Name/Next` and automatic OS language selection.

### Build targets

| Target | Output |
|---|---|
| Windows | `my_game` folder with the `.exe`, DLLs and assets |
| Linux and Steam Deck | a single `.tar.gz` with a native executable (Proton is not required) |
| Browser | `my_game_web` folder with the page and a zip for itch.io; WebAssembly + WebGL 2 |
| Android | a signed `.apk` (Android 7+), no Android Studio required |
| macOS | a zip with a native application for Intel and Apple Silicon |
| iPhone/iPad | an Xcode project (can only be built on a Mac); without a Mac you can use the PWA route through Safari |
| Server | `my_game_server` folder with `server.exe`/`server-linux` when multiplayer is enabled |

On Steam Deck the engine opens the game fullscreen at 1280×800, applies a separate quality preset and lets gamepad controls drive buttons and sliders. In a browser, saves and settings stay in the browser, and audio and mouse capture start after the first click or key press. Android has on-screen stick/buttons, and the Back button acts as Esc.

## Editor interface

The editor UI is available in English, Russian, German, Spanish, French, Portuguese, Ukrainian and Chinese; the language is chosen at the first start, and any text can be translated right in the editor. The theme is dark; script commands are in English (as in Unity). The editor is a separate `editor.exe` window that works with a project folder under `projects/<name>/`.

### 1. Start window: project list

This is the first window. On the left is the project list (most recent first) with "Open", "Folder", "Name" (rename) and "Delete" buttons (with a "Are you sure?" confirmation; the project is moved to `deleted_projects/` rather than erased). On the right is "New project":

- project name;
- "Empty 3D", "Empty 2D", "Block world" or "Sample with ready scenes";
- selection of starter scripts that will be copied into the project (a grid of checkboxes grouped by role);
- a "Multiplayer: yes/no" toggle;
- a "Create" button.

The sample project receives every starter script, 20 demo scenes, animations, effects, models, shaders and materials. A newly created project opens immediately.

### 2. Main project window

At the top is a menu bar: **File**, **Edit**, **Object**, **View**, **Project**, **Help**. Below it (unless disabled) is a toolbar: "Move", "Rotate", "Scale", "Brush", "Grid N", "Play F5", "Files", "Animation", "Find Ctrl+P". F9 hides or shows the toolbar, and F3 toggles the FPS counter.

The workspace is split into four areas:

| Area | Contents |
|---|---|
| **Left — object list** (F6) | Scene tree with hierarchy, search by name/tag/script/model/texture (Ctrl+F), an "eye" toggle (hide in the editor, H) and a "lock" toggle (prevent mouse selection, L). Multiple objects can be selected; objects can be dragged into inspector fields. |
| **Centre — scene view** | 3D viewport with a free-fly camera (hold the right mouse button and move with WASD), move/rotate/scale gizmos, a selection rectangle, grid, axes and selection outline. In 2D scenes the view is from the side or from above. |
| **Right — inspector** (F7) | Properties of the selected object, or scene settings when nothing is selected. The panel scrolls with the mouse wheel and sections can be collapsed. |
| **Bottom — drawers** | "Project files" (Ctrl+Space), "Animation" (F8), "Cutscenes", plus hints and editor messages. While a drawer is open, the scene behind it is not rendered. |

**With nothing selected**, the inspector shows scene settings: scene name and starting scene, 2D/3D type, 8 ready looks ("Clear day", "Sunset", "Night", "Fog", "Cinema", "Cartoon", "Horror", etc.), sky/skybox/clouds/stars, fog and shadows (4 shadow styles, softness, darkness, distance, color, AO), "room sound", ambient light, gravity, crisp pixels, post-processing (glow, exposure, contrast, saturation, vignette, sun rays, filmic look, tint) and the fullscreen shader.

**With an object selected**, the inspector shows: name; parent and a "Move out" button; position, rotation and scale (three numbers in 3D, axes in 2D); color and palette; texture, material, model, shader and its `uniform` fields; physics (Stands/Falls/Walks/Passes through) and tag; animation and trail; "Collision and hitboxes"; scripts and their exported fields; "Network" (owned/shared, owner, what to sync); camera parameters; light intensity, range and shadows; sound volume and range. With multiple objects selected, common properties change for all of them at once (the panel says "Changing all: N"), while names and positions stay individual.

### 3. Where the large windows live

Items in the "Project" menu open separate fullscreen or large editor windows; they are not code tabs and work on top of the scene:

| Window | Purpose |
|---|---|
| **Project settings** | Name, starting scene, icon, window size, fullscreen, FPS, sensitivity, language for new scripts, multiplayer, graphics (API, quality, anti-aliasing, upscalers, render scale), built-in Escape menu and font. |
| **Scripts** | Project script list; create, rename, copy and delete; choose the language for new scripts and the external program used to open them. |
| **Interface** | Visual editor for screens/menus/inventories: part tree, canvas, anchors, list repeats, conditions, actions, settings binding and Deck/phone previews. |
| **Dialogs** | Dialogue graph with "Speech", "Condition", "Action", "Random" and "End" blocks, portraits, voice-over and replies; a "Try" button. |
| **Cutscenes** | Timeline with camera keys and tracks for objects, sound, subtitles, effects, actions and dialogues; a "camera eyes" preview. |
| **Animation** (F8) | Clips, tracks, keys, length, looping and function calls; preview in the scene. |
| **Translations** | Word table by language, collecting strings from the game, finding empty entries and CSV import/export. |
| **Materials** | Material list, a rotating sample (sphere/cube/cylinder/cone), simple settings or the node editor, and built-in map/layer sets. |
| **Shaders** | List and creation of `.glsl` shaders; editing and error checking; uniform fields in the inspector. |
| **Sound and music** | Three tabs: sound editor, sound synthesis and music tracker with MIDI/VST3/CLAP. |
| **Versions (Git)** | Local project versions: per-file diffs, commits, reverting a file or the whole project, branches, merging and exchange through a folder or SSH. Requires Git to be installed. |
| **Network: what the engine does** | 12 toggles for automatic networking logic plus "Everything automatic" / "Everything manual" buttons. |
| **Build game** | Windows, Linux/Steam Deck, browser, Android, Mac, iPhone and server. |
| **Open project folder** | Opens Windows Explorer at the project folder. |

The "Help" menu opens local HTML pages from `engine/build/docs/` (36 topics: scripts, commands, objects, materials, sound, graphics, networking, builds, shaders and more). F1 opens "How to write scripts".

### 4. Working in the scene view

- Tools: **W** — move, **E** — rotate, **R** — scale; **B** — brush (tiles/terrain/copies). Gizmo handles are dragged with the mouse; an object has a centre handle and axis handles.
- Camera: right mouse button + movement — rotate; right button + WASD — fly. In 2D the right button pans the camera. Numpad 7 — top, Numpad 1 — front, Numpad 3 — side. Shift+1…Shift+5 store a view; 1…5 recall it.
- Grid: **G** toggles snapping; the grid step and rotation step are set in the "View" menu. Ctrl temporarily disables snapping. Arrow keys move the selection by one step, Shift+arrows by 10 steps, Page Up/Down move it vertically. **End** drops the selection onto the ground. **F** centres the camera on the selection.
- Selection: drag a box with the left mouse button; Ctrl adds to the selection; **Ctrl+A** selects all; **Esc** clears it. **Alt + dragging a handle** leaves the original in place and drags a copy. **Ctrl+D** duplicates next to the original, **Ctrl+C/V** copy and paste, **Del** deletes.
- Groups: **Ctrl+G** groups, **Ctrl+Shift+G** ungroups. **L** locks an object against mouse selection; **H** hides it in the editor (it remains in the game). "View → Show hidden and unlock everything" restores them.
- Objects can be **dragged from the list and from the "Files" panel into inspector fields** — for example, a player into a camera's `target` field or an image into the "Texture" field.
- **Ctrl+Shift+C / Ctrl+Shift+V** copy and paste appearance (color, texture, material, shader, trail) onto other objects.
- **Ctrl+P** opens the command palette: find a menu command, scene, object, script or prefab and run or open it from the keyboard. "Object → Arrange" aligns along an axis, spaces objects evenly, rotates them randomly, removes rotation and matches sizes; "Multiply in rows" and "Scatter copies" create many copies at once. "Save prefab to project" stores the selection in `assets/prefabs/`.

### 5. "Files" panel and asset import

The panel opens with **Ctrl+Space** or the "Files" button. On the left you choose a file kind (textures, models, scripts, shaders, sounds, animations, effects, prefabs) and a folder; on the right is the content with thumbnails that the editor renders itself for models, materials and scenes. Search covers every folder at once.

- Drag files or whole folders from Windows Explorer into the editor window: they are copied into the appropriate `assets/…` folder and, if dropped into the scene, appear as objects right away. A model is placed at the drop point, an image is applied to an object or becomes a sprite, a material is applied to the object under the mouse, a script is attached to an object, a sound creates an audio source and a prefab is instantiated.
- A file can also be dropped directly onto an inspector field ("Texture", "Model", "Material", "Script", "Sound").
- Renaming updates the name in every scene, material and prefab; "Where used" lists scenes and objects; deleting moves the file to `deleted_files/`, from where it can be restored.
- Supported formats: PNG/JPG/BMP/WEBP/GIF, OBJ (+MTL), GLB/GLTF, WAV/MP3/OGG, TTF/OTF, GLSL, JSON scenes/animations/effects and so on.

### 6. Running and debugging from the editor

**F5** runs the current scene directly in the editor, without rebuilding. While the game is running:

- **F6** — pause/resume, **F7** — advance one frame; **Esc** or **F5** — back to the editor (if a script does not capture Esc itself; in that case F5 still works).
- While paused, hover over an object to see its coordinates, script and variables.
- **F4** — show all hitboxes; **F3** — FPS and draw statistics; **F12** — save a screenshot into the project's `screenshots/` folder.
- A console for script output works in play mode, and saved script changes are picked up automatically (hot reload). Script errors are shown at the bottom with a line number and do not stop the game.
- "Launch another copy of the game" in the "Project" menu opens a separate `game.exe` of the same project, which is how multiplayer is tested on a single computer.

### 7. Undo, autosave and external programs

- Undo/redo (**Ctrl+Z / Ctrl+Y**) stores whole scenes, so it reverts moves, animation edits and changes made through panels.
- An unsaved scene is written automatically every 45 seconds and before launching the game; after an editor crash it opens with those changes.
- There is no built-in text code editor: scripts, shaders and other files are opened in an external program (configured in the "Scripts" window). If Zed is selected, the editor configures `blood-lsp.exe` and command/asset suggestions itself; the "Versions" window uses an external Git installation.

## How to run

### The engine itself

Take the archive for your system from the [releases page](https://github.com/asde2/blood/releases/latest). Nothing has to be installed, not even the Blood language. Projects are the same everywhere: a project folder can be moved from one system to another.

**Windows 10 and 11**

1. Unpack `BloodEngine-*-Windows.zip` into a folder where you may write (not `Program Files`).
2. Start `Blood Engine.exe`. If Windows shows a blue window, press **More info → Run anyway**: the program has no paid signature.

**macOS 13 and newer, Intel and Apple Silicon**

1. Unpack `BloodEngine-*-macOS.zip` on the Mac itself and drag `Blood Engine` to Applications.
2. Start it. The first time macOS refuses. Open **System Settings → Privacy & Security** and press **Open Anyway** at the bottom.
3. If it says that the program is damaged, type `xattr -cr ` with a space at the end in Terminal, drag `Blood Engine` there, press Enter and start it again.

Projects are in the folder `Blood Engine` in your home folder. Cmd works as Ctrl.

**Linux: Ubuntu 22.04 and newer, Fedora, Arch**

1. Unpack `BloodEngine-*-Linux.tar.gz` on Linux, not on Windows: Windows drops the mark that a file may be run.
2. Double-click the file `Blood Engine`, or in a terminal:

```sh
tar xf BloodEngine-*-Linux.tar.gz
cd "Blood Engine"
./"Blood Engine"
```

3. To have it in the menu of programs, run `./add-to-menu.sh` once.

**Steam Deck**

Switch to the desktop mode and do the same as on Linux. A mouse and a keyboard are handy for the editor. It has not been tested on a real Steam Deck yet.

**Phones and tablets**

The editor does not run on them, but the games made in it do, see below.

### A game made in the engine

In the editor: **Project → Build the game**. Every system can build for all the others. The finished folder has a note on what to do next.

| Where to play | How to start |
|---|---|
| Windows | Open the folder `my_game` and start the `.exe` |
| Linux | Unpack the `.tar.gz` there and start the file with the name of the game |
| Steam Deck | The same in the desktop mode, then **Add a Non-Steam Game** in Steam, and it appears in the game mode |
| Browser | Open `my_game_web/index.html`. To let others play, upload the `.zip` to itch.io as an HTML game |
| Android 7+ | Copy the `.apk` to the phone, open it and allow the installation |
| macOS | Unpack on the Mac, then **Privacy & Security → Open Anyway**, as with the engine |
| iPhone, iPad with a Mac | Open `Game.xcodeproj` in Xcode, choose your account and run |
| iPhone, iPad without a Mac | Put the browser build on a site with https, open it in Safari and press **Share → Add to Home Screen** |

### From the repository (Windows)

The repository already contains prebuilt Windows executables, so the engine can be run without rebuilding:

```text
engine/build/editor.exe   — the editor (run it from this folder)
engine/build/game.exe     — the player (used by builds and the second game window)
engine/build/server.exe   — the dedicated server
engine/build/engine.exe   — the small engine executable from the build
engine/build/blood-lsp.exe — the language server for Zed hints
engine/build/game-linux, engine/build/server-linux — the Linux player and server builds
engine/build/game-mac, engine/build/mac/ — the macOS player and its libraries
```

To run a copy downloaded from GitHub:

1. On the repository page, choose **Code → Download ZIP** (or clone the repository) and extract the whole archive.
2. Open the `engine/build` folder and run `editor.exe`.
3. In the start window, choose the "My Project" demo project and press "Open". It contains 20 demo scenes; the "Play F5" button runs the current one.

Do not copy `editor.exe` on its own: the rest of `engine/build` must stay next to it — the DLLs and the `assets`, `projects`, `levels` and `docs` folders. The Blood compiler is not needed to run the prebuilt game or editor.

The Blood 0.0.27 compiler is not in the repository. A full local distribution keeps it at `blood-0.0.27-windows-x86_64/bin/blood.exe`; it is only needed for rebuilding.

To rebuild the engine from source you need the Blood 0.0.27 toolchain and the usual Blood Windows requirements: Clang 16+, `lld-link`, MSVC C++ Build Tools and the Windows SDK. The prebuilt binaries in `engine/build/` are compiled for Windows x64. Packages are declared in `workspace.blood`; entry points are `game.main`, `editor.main`, `server.main` and `web.main`. Tests are run with `blood test` from the workspace root (386 test blocks are declared in the code; some replace the filesystem, time and network through `provide`).

The Git repository excludes only the Blood compiler (`blood-0.0.27-windows-x86_64/`) and `.pack` files. Prebuilt Windows executables, the Linux player/server builds and third-party SDKs are included: ANGLE lives in `gles/angle/` (DLLs, import libraries, `.def` files), Linux libraries in `gles/linux/`, and DLSS, FidelityFX, the Vulkan loader, `libEGL.dll`, `libGLESv2.dll` and `blood_upscale.dll` in `engine/build/`.

## Workspace layout

| Path | Contents |
|---|---|
| `engine/` | Engine core and game runtime: scenes, rendering, physics, audio, scripts, networking, UI, animation, effects, terrain, tiles, saves and builds. 157 `.blood` files. |
| `game/` | The program that plays a game: entry point `game.main`, all logic is in `engine/`. Build with `blood build game --release`. |
| `editor/` | Scene editor: project window, viewport, inspector, material/interface/dialogue/cutscene/audio/animation/build panels, Git and LSP integration. Entry point `editor.main`; 48 files. |
| `gles/` | Raw and typed OpenGL ES 3.2 and EGL 1.5 bindings, Win32/macOS/Linux windowing, context, shaders, textures, buffers, FBO/query/fence, upscaler; ANGLE and build headers. |
| `sound/` | C mixer and WAV/MP3/OGG decoders; playback of many 16-bit samples; Blood wrapper. |
| `net/` | C TCP/UDP transport and LAN game discovery; Blood wrapper. |
| `rack/` | MIDI input and VST3/CLAP plugin hosting (C), keyboard handling. |
| `lsp/` | Language server for game scripts (not for the Blood language): completions, diagnostics and go-to-definition. |
| `web/` | Browser player entry point and HTML/JS page shell (`web/page/`). |
| `server/` | Thin dedicated-server entry point; all logic is in `engine/serve.blood`. |
| `phone/` | Platform launcher templates: Android (Java/manifest/build), iPhone (Swift/Xcode) and the older macOS launcher (C). |
| `engine/build/` | Runtime working folder: prebuilt executables (Windows, Linux and the macOS player), SDK libraries for DLSS/FSR/ANGLE/Vulkan, assets, demo scenes, projects and documentation. |
| `engine/build/docs/` | 29 pages of built-in documentation in Russian; the editor translates them to English (`languages/en.help.txt`). |
| `engine/build/projects/Мой проект/` | Demo project: 15 scenes, 68 scripts, animations, cutscenes, dialogues, screens, effects, shaders, materials and models. |
| `blood-0.0.27-windows-x86_64/` | Blood 0.0.27 compiler and standard library; third-party toolchain, not part of the engine and not in the repository. |
| `workspace.blood`, `package.lock` | Workspace definition and pinned Blood dependencies. |

### How it fits together

- **One runtime for editor, game and server.** `engine`, `editor`, `server` and `web` are separate Blood packages, but the editor and the game share the `engine` code: scenes, rendering, physics, scripts, audio and saves behave identically. The compiled `game.exe` is `game.main`; the server is `server.main`; the web version is `web.main`.
- **Graphics.** `engine` works through `gles` (ANGLE/EGL + OpenGL ES). `renderer.blood` builds the object list, batches identical objects, draws the sun and lamps with shadow maps, then runs post-processing and upscaling. Shaders and materials are compiled/built on the fly; shader errors do not crash the program and are shown in the inspector.
- **Scripts.** Files in all supported languages are parsed into one common tree (`script.blood` and the per-language parsers) and executed by one interpreter (`script_run.blood`, `js_run.blood`). The command catalogue (`commands.blood`) powers hints, documentation and the LSP.
- **Physics.** Custom: SDF shapes, point sampling, a spatial grid, a contact solver and a capsule character controller. Navigation is computed against the current colliders, without baking.
- **Audio.** `sound/` provides the low-level mixer and decoders; `engine/audio.blood` handles in-game playback; `dsp.blood`/`synth.blood`/`song.blood` handle processing, synthesis and the tracker; `rack/` handles plugins and MIDI.
- **Networking.** `net/wire.c` provides non-blocking TCP/UDP sockets and LAN discovery; `engine/online.blood` implements ownership, synchronization, RPCs and messages; `net_rules.blood` holds the toggleable automatic rules; `serve.blood` is the dedicated server. Transport and game logic are separate, so two `Game` instances can be tested in one process.
- **Game builds.** `engine/platforms.blood`, `engine/phone.blood` and `engine/apple.blood` assemble the output folders: they copy `game.exe`/`server.exe`, libraries, assets and projects; for Linux they pack a tar.gz, for the browser a page and zip, for Android a signed APK, for Apple an Xcode project/archive.
- **Tests.** 386 `test` blocks cover scenes, physics, networking (8+5+…), rendering, scripts (24 parser/runtime tests), languages (12+18), the editor and more. Tests make heavy use of replaceable services (`provide { std.sys.MemFs }`, deterministic clocks/tasks), so they exercise logic without real files or sockets.

## Limitations and things to know

- Early stage: version 0.7, and the API and data formats may change. The Blood 0.0.27 compiler is pre-alpha; its cryptography/TLS warnings do not concern the game features, but they show the maturity of the wider ecosystem.
- There is no built-in code editor; "Versions (Git)" needs Git installed, and LSP hints require Zed and a running `blood-lsp.exe`.
- Physics is simplified: collision tests sample SDF shapes, so two crossing edges may interpenetrate slightly, and very fast bodies can tunnel; a walking character is always a capsule. This is not PhysX/Bullet and not a replacement for an industrial physics engine.
- Network games are not saved and do not have automatic anti-cheat; checks live on the host side through `Allow*`. There is no online play on the web or iPhone (local two-player is possible). Synchronization rate and delay are configurable.
- Platform limitations: Linux and macOS have no DLSS/FSR 4 (they use the engine's own upscaler); Android has no DLSS/FSR 4; Google Play requires an AAB while the engine produces only APKs; iPhone builds require a Mac (or a PWA via Safari); HDR panoramas are not read; VST2 and 32-bit plugins are unsupported; Arabic and Hebrew are unsupported.
- `engine/build/docs` contains detailed guides for every subsystem (Russian, shown in English when the editor is in English) — the most precise source of details.

## Licenses

The engine and the editor are under the [MIT license](LICENSE): use them, change them, make and sell games, only keep the copyright notice in copies of the engine. Games you make are yours. The Blood compiler is MIT-licensed. Third-party components (ANGLE, NVIDIA DLSS, AMD FidelityFX, the Vulkan loader, SMAA, minimp3, stb_vorbis, the VST3/CLAP headers, the Inter font and others) have their own licenses; DLSS/FSR notices are in `engine/build/DLSS и FSR.txt`, the Inter license is next to the fonts, and a summary of SDKs and libraries is in [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md). SDK libraries are included in the repository under their own licenses.
