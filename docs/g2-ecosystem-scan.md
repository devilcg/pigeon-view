# G2 ecosystem scan — who else is working on Goggles 2

A survey of other efforts that touch DJI Goggles 2 (ZV900), to place pigeon-view and
avoid re-doing solved work. Snapshot: 2026-12-15. Web sources linked inline; the
repo-level details (GxVRX/OpenG2/OpenDJI) are in [THIRD_PARTY.md](THIRD_PARTY.md).

## 1. The mainstream DJI root scene excludes G2

- **fpv-wtf / WTFOS** ([wtfos](https://github.com/fpv-wtf/wtfos)) — the big community root
  OS — states it has **no plans to support the O3 Air Unit, Goggles 2, or Goggles Integra**.
- **margerine** ([margerine](https://github.com/fpv-wtf/margerine)) — the root exploit it
  builds on — covers only the **analog-era** gear: Air Unit (wm150), Caddx Vista (lt150),
  FPV Goggles V1 (gl150), FPV Goggles V2 (gl170/gp150). **Not Goggles 2.**
- So the largest DJI-modding community does not touch G2 at all.

## 2. Analog-on-goggle / display work is Goggles 3, not G2

- **Visor** — unlocks analog FPV (no external RX), FPV-sim support, custom OSD, HQ video
  out **on DJI Goggles 3**; streams a PC sim over USB like an external monitor (~6 ms
  claimed). Writeup: oscarliang.com/dji-goggles-3-visor-analog-hack. (G3 only.)
- **OpenDJI (LAP87)** — ADB root + Sparrow2 SDR/analog + mod framework for **N3 (ZV300)
  and G3 (ZV902)**; live 5.8 GHz NTSC analog decode on G3. 222★. (G3/N3 only.)
- **Shramko Goggles Link / Analog FPV Link** — PC-screen and internal-SDR analog, **G3**
  (+ Integra for PC-screen). G2 only via the experimental Virtual-Flight path.

## 3. G2 itself is officially locked, and the community has wanted this for years

- DJI: **Goggles 2 is incompatible with analog image transmission**; no third-party
  device support; no AV-in. (dji.com support pages.)
- Years of forum threads (2023–2025) ask for USB-C PC video-in / PC Virtual Flight on
  G2 and are told there is no option — widely believed to be a **software lock**, not
  hardware (forum.dji.com threads 273900, 280194, 274070).
- The only working G2 PC-video path is DJI's own **Virtual Flight** (phone/USB), which is
  exactly the windowed path pigeon-view aims to replace with fullscreen.

## 4. The only G2 root work is the niche cluster we already build on

- **Twotoz/GxVRX**, **unRealityWorks/OpenG2**, and **OpenDJI's Pigeon track** — the SSID
  shell-injection root for ZV900 (fw V01.05). Under-the-radar (small repos / Discord),
  which is why general web search barely surfaces them. Details in THIRD_PARTY.md.
- No one has published a **G2 fullscreen display-injection** or **G2 internal-SDR analog**
  result. That is the gap pigeon-view targets.

## 5. Risk pattern to respect: DJI patches root vectors via firmware

- DJI shipped **Goggles V2 fw v01.00.0607 specifically to block the FPV.WTF root hack /
  WTFOS** ("do not update via Assistant 2"). Updating drone firmware also broke the
  ability to downgrade / re-root (intofpv.com threads).
- Same pattern on G2: the GxVRX SSID vector works on **V01.05** and is **patched in
  V01.14**. Lesson baked into our docs: **check the version, stay on the rootable one,
  never update a rooted goggle** (see [root-g2.md](root-g2.md), porting-checklist #5).
- Aside: a separate G2 "FCC/ham" region-unlock (SD-card `ham_cfg_support`) existed and
  was closed by DJI's newer O4 firmware — unrelated to display, but another example of
  the patch-it-in-firmware cycle.

## Conclusion

The G2 fullscreen / on-goggle-injection niche is **unclaimed**: the big root scene skips
G2, the analog/display projects are G3, and DJI locks G2 by software. pigeon-view reuses
the niche G2 root (GxVRX/OpenG2) and the G3 injection/analog recipes (natartos/OpenDJI/
shramko), and ports them to the Pigeon — which no public project has done.
