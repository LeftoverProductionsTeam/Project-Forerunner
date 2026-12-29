# Settings (config.toml)

Most settings are in the game's menus. Everything else is in one file,
`config.toml`. The game writes it the first time it starts. Every setting is
in it, commented out at its default, with a line or two about what it does.

## Halo 3 and ODST lighting

In **Play → Select Game**, set **H3 + ODST Bloom** to Original, Half or
Off to control the glow around bright lights. **H3 + ODST Exposure**
defaults to Auto, which adapts to changes in scene brightness. Choose
Level for the map's baked exposure. Both choices apply on the next Ark
launch and are shared between these two titles. Fixed camera effects can
still dictate exposure. Restore Original and Auto for the default look.

## Trading with campaign allies

Turn on **Settings → Gameplay → Ally Weapon Swap** before playing.
It defaults to off. Enable it on every co-op PC for matching prompts.
Face a nearby armed ally on foot and hold **Action**. The host approves
the swap. Both weapons keep their ammunition. Empty weapons, flags and
incompatible inventories prevent a trade. An ally can use a similar
weapon pose if the map lacks an exact match. This option applies to
campaign play and excludes Extraction.

## Local campaign boarding

In your player profile, open **Gameplay → Vehicle Hijack**. The default is
Off (`vehicle_hijack = false` under `[game]`). In a local CE campaign,
approach a hostile Ghost, Warthog driver or gunner, or low or hovering
Banshee and hold **Action** when prompted. Approach passing vehicles
from the side. On a Scorpion, press **Melee** repeatedly to strike the
hatch or **Jump** to get off. Allies and passengers keep their seats.
This option does not apply to network games, Extraction or Stubbs.

## PC OpenXR

In the Forerunner menu, choose **Virtual Reality**. Save each page before
leaving it. Restart after changing Headset or Eye Resolution. With an active
OpenXR headset the game selects Vulkan for VR. The desktop renderer stays
in Display. Use `--vr` to request VR for one launch.

- **Virtual Reality** controls eye resolution, HUD width, aim, dominant hand,
  stick assignment, turning, snap angle and physical crouch.
- **Hands → Controller Fit** adjusts each physical controller's gun pitch,
  yaw and roll from −45° to +45°. Start at zero, hold the gun naturally
  and adjust one axis at a time. Positive pitch raises the muzzle, positive
  yaw turns it right and positive roll tilts the sights right. The changes
  follow the physical hand when you switch hands. They leave your bare
  hand, pointer, grenade throw and movement direction alone.
- **Smooth Turn Speed** scales smooth stick turns in tracked weapon aim
  from 25% to 200% (default 100%). **3DOF Smoothing** and **3DOF Scope Size**
  apply to Hand 3DOF aim. Inherit uses the usual unzoomed smoothing and
  scope size. Turn on Zoom Window in Buttons to see the scope inset.
- **Hands and Interaction** contains pickup and support grips, holsters,
  world interaction, manual reload, motion melee, grip reach, shoulder fit,
  vibration and the voice button. Select Controller aim for tracking.
- **Keep Saved** preserves the exact value in the file. For custom fit,
  `vr.shoulders` uses outward, up and forward distances from the headset
  in metres. The default is `"0.19, -0.20, -0.07"`. Vibration uses
  `vr.haptics` from 0 to 1 and leaves desktop controller rumble alone.
- The voice button requires push-to-talk in Audio. Assigning a grip to
  voice reserves it for talking. Choose a stick click to free both grips.

## Editing the file

To change a setting:

1. Close the game.
2. Open `config.toml` in a text editor.
3. Find the setting and remove the `#` in front of it.
4. Change the value and save the file.
5. Start the game.

A line that starts with `#` does nothing. Words need quotes
(`menus = "xbox"`, not `menus = xbox`), and true and false are lowercase.

If a change seems to do nothing, look in `logs/debug.txt` for lines that
start with `config.toml` or `settings:`. They name the line the game
skipped and why. On Windows, check that the file isn't really called
`config.toml.txt`.

| Platform | config.toml is |
| --- | --- |
| Windows | next to `forerunner.exe` and its compatibility copy `halo.exe` |
| Mac | `~/Library/Application Support/ChupathingyCE/config.toml` |
| Linux | next to the `halo` executable |
| Android | in the game's data folder, `/sdcard/Android/data/dev.horrible.chupathingyce/files` |

A few people look for most:

| Setting | What it does |
| --- | --- |
| `display.mode` | `"fullscreen"`, `"borderless"` or `"windowed"`. F11 switches between a window and the whole screen. When it is set, `display.fullscreen` is ignored; when it is empty, `display.fullscreen = true` is borderless and `false` a window. |
| `display.window_scale` | The window's size, as a multiple of 640x480. |
| `display.refresh_rate` | Fullscreen's refresh rate in Hz, the nearest the display has. 0 (the default) keeps the display's own. It only works on Windows and X11. Wayland, gamescope and the Mac keep their own rate. config.toml only for now. |
| `display.vsync`, `display.max_fps` | Vertical sync, and a frame rate cap with V-Sync off (0 for twice the display's refresh rate, -1 for none). On the Steam Deck in Game Mode (under gamescope), a cap at the display's refresh rate or a whole fraction of it (60 at 60 Hz, or 30) keeps the frames in step with the display, so they don't judder. Everywhere else a cap with V-Sync off works as before. |
| `display.vrr` | For a variable refresh display (G-SYNC, FreeSync): `"on"` shows the frames with V-Sync and holds them 3 a second under the refresh rate (117 at 120 Hz, or `display.max_fps` where that is lower), so each frame shows as soon as it is ready, with no tearing and no V-Sync lag. `"auto"` turns it on only where the system says VRR is active (gamescope, or a Linux desktop whose display has it on); on Windows and the Mac it stays off, so choose `"on"` there. `"off"` (the default) changes nothing. VARIABLE REFRESH in the display settings. Based on work by goatbutt and the OpenH1 team. Desktop only. |
| `display.renderer` | What draws the game: `"gl"` (OpenGL, the default), `"bgfx"` (Vulkan, or Metal on a Mac) or, on Windows, `"d3d11"` (Direct3D 11). The RENDERER row in the display settings changes it after a restart. See [Renderers](#renderers). On Android it's `"gl"` (OpenGL ES, the default) or `"vulkan"` to test: see [Graphics](../port/android/README.md#graphics-opengl-es-and-vulkan). |
| `display.gamma` | **Brightness** in Display or Video Settings → Lighting adjusts the desktop picture and HUD from 0.5 to 2.0 in steps of 0.1. The original setting is 1.0. Higher values lighten shadows. Changes apply immediately on OpenGL, D3D11 and Vulkan. The headset and authored lightmaps are unchanged. For a temporary launch override, use `HALO_GAMMA`. |
| `display.light_effects` | Light from shots, muzzle flashes and glowing things, blocked by walls: `"auto"` (the default), `"high"`, `"low"` or `"off"` (the Xbox's own lighting). LIGHT EFFECTS in the display settings. Based on chestahh's dynamic lighting in GulchCE. Desktop only. |
| `display.prepare_shaders` | In **Video Settings → Frame Rate → Prepare Shaders**, choose On (default) to prepare known shaders during loading. On desktop Vulkan this includes recorded pipelines for selected maps when HDR and OpenXR are off. Loading can wait up to five seconds. New draws may still hitch. Off (`false`) creates shaders on demand. Restart after a change. |
| `display.medals` | `true` shows your medals in the kill feed as you earn them. Off by default, as Halo shows none. Your service record counts them either way. |
| `display.interpolation` | `false` keeps the game's own 30 frames a second; Video Setup's Frame Rate at 30 (Xbox) sets it. |
| `display.direct_camera` | Instant aim: the view turns the frame the mouse, stick or touch moves it. On by default; config.toml only. |
| `display.menus` | `"chupathingy"` (the default: the Xbox's look with Halo PC's settings, profiles and more), `"xbox"` (as close to the console as can be) or `"gearbox"` (Halo PC's menus with their Server Browser; `"pc"` still works). |
| `display.theme` | The colors of the Delta Guide and the setup screen: `"blue"` (Halo Blue, the default), `"red"` (Chupathingy Red) or `"green"` (Dashboard Green). Change it in the setup screen's Display tab or in the Delta Guide's SETTINGS, where it shows at once. |
| `display.high_res_text` | `true` draws the game's text (menus and HUD) with sharp fonts at your resolution; `false` uses the maps' original bitmap fonts. The Server Browser and the moderation overlays use the system's fonts either way. For a blocky look overall, also set `display.resolution_scaling = "original"`. |
| `display.title_font` | The font of the menus' titles: `"classic"` (the default, looks like Halo's own titles), `"cyborg"` (the same font as the menu text) or `"halo"` (the screens' titles in Halo's own lettering, made from your own `ui.map`; nothing is saved or shared). A change shows at once. The consoles have `"classic"` only. |
| `display.high_res_font`, `display.high_res_font_large` | Your own font file for the sharp text and Online Games, in place of the built-in fonts: put it in `data/fonts` beside `maps` and give its name (`high_res_font = "MyFont.ttf"`), or a full path. `_large` sets one for the large text only. Empty uses the built-in fonts; a file that can't be read is noted in `logs/debug.txt` and the built-in font is used. The font is yours: Chupathingy ships none but its own free ones, and never sends yours anywhere. |
| `display.field_of_view` | How wide the first-person view is, in degrees: 70 (the Xbox's) by default, 50 to 120. |
| `display.doors_block_light` | `true` (the default) stops a light behind a closed door from lighting your side of it, such as a plasma bolt in the next room. `false` lets it through, as on the Xbox. Drawing only. Video Setup, Advanced: Doors Block Light. |
| `display.far_clip_distance` | How far the world is drawn: 1024 (the Xbox's) by default, up to 10000, for large maps that cut off in the distance. Drawing only. |
| `display.match_timer` | A multiplayer game's clock: `"off"` (the default), `"remaining"` (the time left, or the time played when there is no time limit) or `"elapsed"` (the time played). An older `true` still works as `"remaining"`. |
| `display.match_timer_position` | Where the clock goes: `"top"` (the default) or `"bottom_right"`, like later Halo games. |
| `display.player_names` | Names over players' heads: `"all"`, `"allies"`, `"enemies"` or `"none"` (the default, as on the Xbox). Only where the host allows them (`network.allow_player_names`). |
| `display.simple_colors` | **FFA Opponents Red** draws other players in red in free-for-all matches. Off by default. Team and co-op colors stay unchanged. |
| `display.death_camera` | **Death Camera** uses the original 15-second switch with "xbox" (Default). Choose "body" to prevent automatic cycling. Set Follow Camera to Off to stay on your body. Choose Co-op Eyes (`coop_eyes`) to look through a living ally’s eyes after the initial body view in network co-op. Jump cycles allies. Seated allies keep the external camera. The view follows the ally’s aim and zoom. On foot, you see their weapon when the map provides first-person animations and the weapon is unzoomed. |
| `display.follow_camera` | After you die, watch a living player's view: `"off"` (the default, as on the Xbox), `"long_waits"` (only during a long respawn wait) or `"always"`. LB and RB, or Q and E, switch players. Only where the host allows it (`network.allow_follow_camera`). |
| `display.xbox_loading_picture` | `true` (the default) shows the Xbox's own loading picture, `xbox_loading.tga` in your maps folder, and Chupathingy's when that file isn't there. `false` always shows Chupathingy's. Not on consoles. |
| `game.unlock_all_levels` | `true` gives new profiles every campaign level. By default a new profile starts at The Pillar of Autumn, as on the Xbox. Profiles made by earlier versions had every level open; `profile_reset_campaign` in the console starts one over. |
| `audio.volume`, `audio.music_volume`, `audio.effects_volume` | Volumes, from 0.0 to 1.0. |
| `audio.device` | The output the sound plays on, by name (Audio Setup lists them); `"default"` follows the system's default output. |
| `audio.channels` | `"auto"` follows your output (5.1 on a 6-channel device, 7.1 on 8, else stereo); `"stereo"`, `"5.1"` or `"7.1"` set it. Desktop only; read at start. |
| `audio.hrtf` | Headphone 3D sound: 3D sounds through the Xbox's own HRTF, as measured on an Xbox (a sound behind or above you is told from one ahead). `"on"` (the default), `"off"` (for speakers, if it sounds odd), or `"auto"` (on when the output's name says headphones). Stereo output only. |
| `audio.voice_chat` | Voice chat: `"off"` (the default), `"push_to_talk"` (hold V, or the D-pad right) or `"open_mic"`. The microphone opens only when you first talk. Voice goes through the game's host and is never recorded. |
| `audio.voice_channel` | The channel you talk on: `"party"`, `"team"` (the default), `"proximity"` (players near you, who hear you from where you stand) or `"everyone"` (only where the host allows it). B, or the D-pad left, switches it. |
| `audio.voice_volume`, `audio.voice_volume_party`, `_team`, `_proximity`, `_everyone` | Voices' volume, and each channel's, from 0.0 to 2.0. A channel at 0 is off: the host sends you none of it. |
| `audio.voice_input_device`, `audio.voice_open_mic_level`, `audio.voice_positional` | The microphone (empty for the system's), how loud you must be for open mic to send, and whether proximity voices use the game's 3D sound (else a plain pan and fade). |
| `display.voice_speakers` | Show who is talking in voice chat, small, at the top right (on by default). Your own channel shows there while you talk either way. |
| `audio.doppler` | Moving sounds shift in pitch as on the Xbox (on by default). |
| `audio.reverb` | Sounds echo to match the place you are in, as the Xbox's reverb did (on by default; off on the slowest consoles). |
| `input.mouse_sensitivity`, `input.invert_mouse` | Mouse aim. |
| `input.keyboard_prompts` | Button prompts follow the device you used last: keys after the keyboard or mouse, as Halo PC did, and buttons after a controller. This setting is no longer in the menus; `false` keeps the controller's buttons everywhere. |
| `controls.*` | Every key: `controls.jump = "Space"`, or two at once, such as `"F, Mouse 4"`. |
| `controls.delta`, `controls.delta_button` | The key that opens the Delta Guide: `"F3"` (on a Mac, F3 or the backslash key). OPEN KEY in the Delta Guide's SETTINGS. A controller's Guide button opens it too, unless Steam or the Xbox Game Bar takes that button. |
| `controls.push_to_talk`, `controls.voice_channel` | Hold `"V"` to talk in voice chat, and press `"B"` to switch the voice channel. |
| `controls.screenshot` | The screenshot key: `"F9"` by default, and Print Screen always works too. Screenshots go to `screenshots/` beside `maps/`, named after the map and the time. Desktop only. |
| `controls.capture_buttons` | `true` lets a controller take screenshots and clips too: its Share button, or Back and the right stick together, takes a screenshot, and Back and the left stick saves a clip. Off by default. |
| `clips.enabled`, `clips.seconds`, `controls.clip` | `clips.enabled = true` keeps the last `clips.seconds` (30 by default, 5 to 120) of the game, picture and sound, in memory, and `controls.clip` (`"F10"`) saves them as an MP4 in `clips/` beside `maps/`. Off by default; when off it costs nothing. Read at start. Desktop only. |
| `network.online` | **Launcher → Settings → Network → Internet Play** or **Settings → Network Setup → Internet Play**. On by default. Off pauses automatic internet requests, public listings and invitations. System Link, Direct IP, local services, and manually requested updates, game data imports and log submissions remain available. Existing matches stay connected. |
| `network.browser_url` | The game list Online Games shows (stats.chupathingy.org). |
| `network.copy_to_clipboard` | `false` (the default) leaves the clipboard alone; `true` puts the invite link of a game you host on it. The link is also in the log and under INVITE LINK in the Gearbox menus' Server Settings. |
| `network.host_public` | Whether games you host are listed for everyone (true) or only joinable by invite (false). |
| `network.keep_parties_together` | In team games you host, put a party's players on one team when the teams stay even. On by default. |
| `delta.follow_leader` | When your party's leader goes to a game: `"ask"` (the default) gives you a few seconds to stay and then follows, but in a game you stay unless you press join; `"always"` follows when the seconds run out, in a game too; `"never"` doesn't offer it. Also FOLLOW LEADER in the Delta Guide's PARTY. |
| `network.item_respawn` | **Game Setup → Host Rules → Item Respawn** or **Server Setup → Host Options**. Map Default (0) keeps each pad's timing. Choose a preset from 5 to 600 seconds, or set 1–600 in config.toml. This sets the host's check interval on the match clock. Occupied pads, disabled weapons and Extraction pools retain their existing rules. |
| `network.allow_player_names`, `network.allow_follow_camera` | In games you host, let players turn on names above heads and the follow camera. Both off by default, as on the Xbox. |
| `network.late_join_hold` | In games you host, players who join a game in progress watch through the follow camera until the next game starts. Off by default: they spawn at once, as Halo does. |
| `network.voice`, `network.voice_team`, `_proximity`, `_everyone`, `_party`, `_lobby`, `network.voice_range`, `network.voice_kbps` | Voice chat in games you host: relayed at all (on), the channels players may talk on (team, proximity and party on, everyone off), everyone heard in the lobby (on), how near is near (15 world units) and the quality (24 kbps). Higher quality uses more of your upload. |
| `network.team_change` | Team changes in team games you host: `"off"` (the default: players keep their team, as on the Xbox), `"balanced"` (a change is allowed while no team ends up more than `network.team_change_margin` players ahead, 1 by default) or `"allow"`. |
| `network.hit_line_of_sight` | `true` (the default): in games you host, a hit through a wall is refused. The shot or the explosion needs a clear line to its target. Turn it off if good hits are refused. |
| `network.late_join_wait` | `5` (the default): in games you host, how many seconds a machine that joins a game in progress waits after its first player is in, so the players on its other controllers can join too (split screen). Use 0 to 30. The wait ends when all reported local players are in, or at four if unknown. `0` skips the wait. |
| `network.pregame_load_timeout` | `90` (the default): in games you host, how many seconds after the lobby's countdown ends the game waits for a player whose map hasn't loaded. Then that player is dropped and the game starts without them, so one stuck machine can't hold the lobby. `0` waits for ever. |
| `network.lobby_timeout` | Host only. Drop a silent guest after the map is ready and before play starts. The default is 30 seconds. Set `network.lobby_timeout` to 0 to disable, or 1 to 3600 seconds. Active map transfers and the separate map loading timeout are unaffected. |
| `network.map_share`, `network.map_share_upload` | `false` (the default): your game doesn't hand out its map. `true`: a player who joins without your Custom Edition map and asks gets it from you, the map file alone, over TCP port 5153, at most `network.map_share_upload` KB a second (`1024`; a game you host from the menus sends 256 unless you set it). A dedicated server's game and a game you host from the menus alike. Our [C] servers turn it on after the map bot's first invite test. Refer to "Map sharing" in [port/linux/README.md](../port/linux/README.md#map-sharing). |
| `network.map_downloads` | A missing Custom Edition map from the community map repositories when you join: `"ask"` (the default), `"always"` or `"never"`. MAP DOWNLOADS in the network settings. See [docs/maps.md](maps.md). |
| `network.map_downloads_from_host`, `network.map_downloads_from_host_limit` | `"off"` (the default): a missing Custom Edition map never comes from the game's host. `"ask"` asks each time, `"always"` doesn't. Maps from hosts come straight from them, not from us, and we haven't checked them. Turn this on only if you're OK with that. The host comes after HaloNet and Chupathingy maps. The file waits in `maps_quarantine` until it passes quick checks and the blacklist. The limit is the largest map taken from a host, in MB (`512`, 16 to 768). No map comes from a host until the blacklist is loaded. Refer to "From the host" in [docs/maps.md](maps.md). Desktop and Android. |
| `network.host_cheats` | `false` (the default): while others are in a public internet game you host, your console can't change the game (no cheats, objects or game speed; kick, ban and display commands still work) and cheats set earlier are turned off. `true` allows them, and Online Games shows "Host cheats on" for your game. LAN, private and password games always allow them. |
| `network.host_console_objects` | How many objects your console and cheats can make in each network game you host (`cheat_all_vehicles`, `object_create` and the like). Past it they're refused. 32 by default, 8 while an original Xbox is in the game; `0` means no limit. Objects the map's own scripts make don't count. |
| `network.max_machines_per_address` | In games you host, the most machines that may join from one internet address (1 to 16). `0`, the default, means no limit. A machine past it is told there are too many players from its address. Players on your local network are never limited. Dedicated servers have their own setting, 8 by default. |
| `network.tunnel_port` | The UDP port for games you host, to forward on your router: 2302 by default (the next free one up to 2306 if 2302 is taken). A PC client tries your chosen port when joining or hosting. If the bind fails, it tries a temporary port and logs the actual port. This does not change the saved setting or router forwarding. Dedicated servers keep their configured endpoint. `0` picks a new port each run, as versions before 0.8.1b did. |
| `network.public_address` | A host setting, empty by default. For a host whose players come in through a relay or tunnel: the address they reach it at, as `host` or `host:port` (the port defaults to `network.tunnel_port`). Games you host advertise it in place of the address STUN finds. Joining someone else's game works as usual. |
| `network.announce` | The OpenCE network version your hosted games announce. `"latest"` (the default) follows the newest the signed table proves, so OpenCE's newest players see your games. A number pins it. |
| `update.auto` | Whether the game looks for updates when it starts. |
| `update.channel` | Which builds the game updates to: `"release"` (the default), `"testing"` or `"nightly"`. See [Update channels](install.md#update-channels). |
| `update.offer_64bit` | 32-bit Windows build: whether to offer the 64-bit build on 64-bit Windows. "Keep 32-bit" turns it off. |
| `paths.data`, `paths.saves` | Where the maps and the saves are, if not the usual place. |
| `paths.logs`, `paths.cache` | Where the logs and the cache go, if not the usual place ([Where your files go](install.md#where-your-files-go)). |

Settings you leave at their default follow each new version's default, so
leaving the file alone is always safe. When a new version changes a default
you were using, the game asks you once whether to take the new one or keep
yours. Every setting can also be given as an
environment variable for one run (the file lists each one's name), which
overrides the file.

Every setting, with its environment variable and default, is in [port/linux/README.md](../port/linux/README.md#settings).

<a id="a-new-renderer-to-test"></a>

## Renderers

OpenGL draws the game by default. The 64-bit Windows, Mac and Linux builds
also have bgfx, a newer renderer we're testing. It uses Metal on a Mac and
Vulkan on Windows and Linux. On Windows you can also try Direct3D 11.

To switch:

1. Open the display settings (in the game, or on the setup screen's
   DISPLAY tab).
2. Pick OPENGL, VULKAN, METAL or DIRECT3D 11 on the RENDERER row.
3. Restart the game.

Or set `renderer` under `[display]` in `config.toml` to `"gl"`, `"bgfx"`
or `"d3d11"`. For one run only, start the game with the environment
variable `HALO_RENDERER=bgfx`. On Windows and Linux, `renderer = "vulkan"`
and `HALO_RENDERER=vulkan` select the same Vulkan backend.

For Windows x64, Play → Select Game → Ark Renderer sets the first renderer
to try for **compatibility games**. Ark Default keeps the title's own
choice. The other choices are Vulkan, Direct3D 11, Direct3D 12, OpenGL
and OpenGL (bgfx). Press the Default button to reset. The choice applies
on the next launch or join, including direct missions and offline ODST
Firefight. It works with settings sharing off. Disc setup is separate.

An explicit `HALO_RENDERER` at launch takes priority. Forerunner translates
`vulkan` to `bgfx` for Ark on Windows. The companion can fall back if a
driver fails. Check `renderer=` and `bgfx:` in the title's `debug.txt` to
confirm which backend drew the game. In Halo 3 or ODST, the frame pass
can disable MSAA to read depth. Try FXAA or SMAA with settings sharing
enabled if you need smoothing in that case.

If bgfx or Direct3D 11 can't start, the game uses OpenGL and says so in
`logs/debug.txt`. The line `renderer=` in `debug.txt` says what drew the
game, and the line starting `bgfx:` names the backend and the graphics card.

Some Vulkan drivers start but run badly on older computers, so the game
skips them and uses OpenGL. Right now that's nouveau's Vulkan (NVK) on a
GeForce older than the 20 series, NVIDIA drivers older than 470, Mesa's
Vulkan for Intel Ivy Bridge, Haswell and Bay Trail graphics, and software
Vulkan. `debug.txt` has a `bgfx: Vulkan GPU` line for each card with the
reason. To try Vulkan anyway, set `vulkan_blocklist = false` under
`[display]`.

If the game shows a blank screen or closes right away on bgfx, go back to
OpenGL. See [Help](help.md#blank-screen-or-a-crash-at-start).

What we know is different from OpenGL:

- FXAA, SMAA and supersampling are OpenGL only. With bgfx they become MSAA 2x.
- The Halo PC ammo and health meters look different.
- The first-person weapon is a little brighter.
- The **RENDERER** row in the display settings switches it after a restart.
- The 32-bit builds, Android, FreeBSD and the consoles don't have it. Android has a Vulkan renderer of its own to test.

Tell us how it runs. Post in the Discord with your system and graphics card,
and what looks wrong or slow next to OpenGL. Send your logs too: see
[Help](help.md#send-your-logs). The line starting `bgfx:` in `debug.txt`
names the backend and the graphics card. Screenshots of the same spot with
each renderer help a lot.
