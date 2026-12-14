#!/usr/bin/env bash
# pigeon-view bench check — answers the Stage-B unknowns on a ROOTED Goggles 2.
#
# Read-only probes run automatically. The display test (test_disp) only CHANGES the
# screen, so it is PRINTED for you to run by hand while watching the goggle (reversible:
# `adb shell stop dji_glasses && adb shell start dji_glasses`, or power-cycle).
#
# Requires: adb connected to a rooted Goggles 2 (see docs/porting-checklist.md #5).
# Bench only — never a goggle in flight. Writes nothing to the goggle.
#
# STATUS: UNTESTED — not yet run on hardware. Fill results into
# docs/porting-checklist.md as you go.
set -u
ADB="${ADB:-adb}"
say(){ printf '\n========== %s ==========\n' "$1"; }

say "0. device + root (checklist #5)"
$ADB get-state >/dev/null 2>&1 || { echo "FAIL: no adb device. Root the goggle first."; exit 1; }
echo -n "id: ";    $ADB shell id 2>/dev/null                 # expect uid=0(root)
echo -n "model: "; $ADB shell getprop ro.product.model 2>/dev/null
$ADB shell getprop 2>/dev/null | grep -iE 'version.(incremental|release)|build.(id|version)' | head

say "1. display symbols — which .so exports them? (checklist #1)"
# Exported names live as plain ASCII in .dynstr, so grep -a finds them.
for sym in duss_hal_display_push_frame duss_hal_display_aquire_plane dfb_alloc_buffer \
           plane_scale_set plane_crop_set; do
  printf '  %-34s ' "$sym:"
  hit=$($ADB shell "grep -lae '$sym' /system/lib*/*.so /vendor/lib*/*.so 2>/dev/null" 2>/dev/null | tr -d '\r' | paste -sd' ' -)
  echo "${hit:-NOT FOUND}"
done

say "2. test_disp present? (checklist #4)"
$ADB shell 'ls -l /system/bin/test_disp /vendor/bin/test_disp 2>/dev/null' 2>/dev/null \
  | tr -d '\r' || echo "  test_disp NOT FOUND in /system/bin or /vendor/bin"

say "3. LD_PRELOAD target: does dji_glasses run, and does it map 1920x1080x4 (8,294,400 B) dmabufs? (checklist #2,#3)"
tmp="$(mktemp)"
$ADB shell 'pid=$(pidof dji_glasses); echo "pid=$pid"; [ -n "$pid" ] && cat /proc/$pid/maps' 2>/dev/null | tr -d '\r' > "$tmp"
head -1 "$tmp"
echo "  ~8MB regions (candidate scanout dmabufs):"
found=0
while read -r line; do
  case "$line" in
    [0-9a-f]*-[0-9a-f]*\ *)
      range=${line%% *}; start=0x${range%%-*}; end=0x${range##*-}
      sz=$(( end - start )) 2>/dev/null || continue
      if [ "$sz" -ge 8290000 ] && [ "$sz" -le 8300000 ]; then
        echo "    size=$sz  $line"; found=$((found+1))
      fi;;
  esac
done < "$tmp"
[ "$found" = 0 ] && echo "    none found (dji_glasses not running, or different buffer size)"
rm -f "$tmp"

say "4. display config (expect 1920x1080, lcdc, GRAP0)"
$ADB shell 'cat /system/etc/gui/zv90x_gui_disp.json 2>/dev/null' 2>/dev/null | tr -d '\r' | head -40 \
  || echo "  config not found at that path"

say "MANUAL — the make-or-break fullscreen proof (Stage B Step 2). Watch the goggle."
cat <<'EOF'
  # Reversible. Restore with: adb shell stop dji_glasses && adb shell start dji_glasses
  # 1) make any 640x360 raw NV12/RGB test frame as canvas.raw, then:
  adb push canvas.raw /data/local/tmp/canvas.raw
  adb shell test_disp scale    6 1 0   0   1280 720
  adb shell test_disp planecrop 6 1 320 180 1280 720
  adb shell test_disp pushframe /data/local/tmp/canvas.raw 6 13 640 360
  # PASS = the frame fills the lenses (scaled up), not sitting in a corner.
EOF
echo
echo "Done. Record each result in docs/porting-checklist.md (result column + date)."
