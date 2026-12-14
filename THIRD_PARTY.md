# Third-party work this project stands on

We use, port, and credit open community work. Nothing here is invented: each row is a
real repository or research source we traced. Commits are pinned where known.

## Root (Goggles 2 / ZV900)

| Source | Author | License | What we use | Pin |
|---|---|---|---|---|
| [GxVRX](https://github.com/Twotoz/GxVRX) | Twotoz | read-only | **G2 root**: browser WebUSB, DUML SSID shell injection (module `0x1b`, SSID write `07/08`, payload `'\ntouch /data/enable_uvc\n'`, marker `/data/enable_uvc` persists root ADB across reboot). fw **V01.05** (`10.00.70.96`); V01.14 patched. | — |
| [OpenG2](https://github.com/unRealityWorks/OpenG2) | unRealityWorks | — | G2 root on V01.05 **carried to V01.14 via official update**; boot chain `start_dji_system.sh` → `test_usb_property.sh 1` → `sys.usb.config=uvc,bulk,adb` → PID `0x0021`. | — |

## Display injection (Goggles 3 — the method we port to G2)

| Source | Author | License | What we use | Pin |
|---|---|---|---|---|
| [natartos](https://github.com/grom-labs/natartos) | grom-labs | AGPL-3.0 | `natartos_loader.so` (`LD_PRELOAD` into `dji_glasses`, `dlopen` mods, `natartos_mod_init(dlsym)`, health signal) and `hook_overlay.so` (**GOT-patches `duss_hal_display_push_frame` in `libdisp_eng.so`**, scans `/proc/self/maps` for the 1920×1080 dmabufs, injects via `fb_shared`/`fb_override`). | `f51ba1d` |
| Eyepiece (natartos PR #5) | zuim | AGPL-3.0 | `eyepiece_bridge` — receiver: H.264 over TCP → `vc8000d` → display, + the EP protocol. | PR #5 @ `f51ba1d` |
| [toolya](https://github.com/grom-labs/toolya) | grom-labs | AGPL-3.0 | G3 session ADB-root reference (DUML `0x1b`, `07/60..65`) — *not* the G2 vector, kept for comparison. | `62ad6ab` |
| [dji-goggles3-display-unit](https://github.com/ggurov/dji-goggles3-display-unit) | ggurov | — | LK modem load chain; the **fail-open partition gate** when `modem-pub_key` is not flashed (relevant to Stage C). | — |

## Internal-SDR analog (Goggles 3 — the Stage C reference)

| Source | Author | License | What we use | Pin |
|---|---|---|---|---|
| [shramko-analog-fpv-link](https://github.com/AndriiShramko/shramko-analog-fpv-link) | Andrii Shramko | AGPL-3.0 | The working **G3 internal-SDR analog** recipe (goggle's own radio receives, ~90% live coverage, v0.3.0-alpha): `s2_ap_hook.c` AP hook + dump engine + demod + display. We contribute the demod core; Stage C ports this to the Pigeon die. | v0.3.0-alpha |

## Virtual Flight path (our current Stage A, for reference)

| Source | Author | License | What we use | Pin |
|---|---|---|---|---|
| [goggles-bridge](https://github.com/Ammaar-Alam/goggles-bridge) | Ammaar-Alam | GPL-3.0 | PC/phone screen into Integra / Goggles 2 Virtual Flight over USB (the windowed path). | `f153064` |
| [goggle-3-liveview](https://github.com/knpuma/goggle-3-liveview) | knpuma | MIT | LiveView UDP session (OTG/RNDIS) reference. | `3edac3b` |
| [dji-goggles3-pc-display](https://github.com/suhocki/dji-goggles3-pc-display) | suhocki | MIT | H.264 encoder-settings reference. | — |
| [dji_protocol](https://github.com/samuelsadok/dji_protocol) | samuelsadok | — | DUML protocol documentation. | — |

## Research source

Pigeon/ZV900 SDR architecture, the SDR command surface (`SDR_AP_CMD_SET_ANALOG_MODE`,
debug read/write set 3 / id `0x06`·`0x07`), the display plane-6 takeover recipe, and
the service-domain boundary analysis are traced from the **OpenDJI** reverse-engineering
findings. Credit per their terms; no OpenDJI code is bundled here.

## Our own work

- [aerorush-demod](https://github.com/devilcg/aerorush-demod) — our clean-room analog FM/NTSC software demodulator (shared by B and C).
- [goggles2-android-bridge](https://github.com/devilcg/goggles2-android-bridge) / [fpvDROID fork](https://github.com/devilcg/fpvDROID) — our receive + H.264 chain.
