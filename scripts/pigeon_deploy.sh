#!/usr/bin/env bash
# pigeon_deploy — install + start the display-injection receiver on a Goggles 2.
# Task B-T1. DRAFT, NOT RUN ON HARDWARE. It ports natartos's Goggles 3 install flow
# (shramko-goggles-link orchestrator/deploy_goggles3.py:999 `deploy()`) to the G2 host.
#
# Every step is cited to deploy_goggles3.py. Every place the G2 host may differ from
# G3 is marked ⚠️ and cross-referenced to docs/porting-checklist.md — those are the
# lines B-H1 must confirm before this is trusted. We do not guess G2 values.
#
# Assumes: adb connected to a ROOTED Goggles 2 (root via GxVRX / OpenG2 — task B-T6;
# deploy_goggles3.py:3 likewise "Assumes ADB root is already enabled").
# Bench only. Writes nothing to /system. Reversible (see pigeon_stop below).
set -u
ADB="${ADB:-adb}"
sh(){ $ADB shell "$@"; }
log(){ printf '%s\n' "$*"; }

# ---- constants (deploy_goggles3.py:55,70,71,879-885) ----
EP_PORT=42420
MODS="hook_overlay.so hook_menu.so mod_zuim_eyepiece.so"
BRIDGE_REMOTE=/vendor/natartos/apps/eyepiece/eyepiece_bridge
LOADER_REMOTE=/vendor/natartos/natartos_loader.so
INJECT_REMOTE=/vendor/natartos/inject.sh
OUR_DIRS="/vendor/natartos /vendor/natartos/mods /vendor/natartos/enabled /vendor/natartos/apps /vendor/natartos/apps/eyepiece"
# local build outputs to push (aarch64, from natartos; built per THIRD_PARTY.md)
DIST="${DIST:-./dist}"

pigeon_deploy() {
  log "[0/6] root check (deploy_goggles3.py:3 assumes root already)"
  sh id | grep -q 'uid=0' || { echo "FAIL: not root. Root the G2 first (B-T6)."; return 1; }

  # [1/6] SELinux permissive. deploy_goggles3.py uses a devmem write to selinux_state+1
  # (permissive_first/_selinux_address) because `setenforce` is DENIED on the G3 host.
  # ⚠️ G2 host may allow plain setenforce (rooted su:s0), or need its own selinux_state
  # physaddr. Try the simple path first; record which works (porting-checklist, new row).
  log "[1/6] SELinux permissive"
  sh 'setenforce 0 2>/dev/null; getenforce'    # ⚠️ if still Enforcing → devmem path (B-H1)

  # [2/6] remount /vendor rw + dirs (deploy_goggles3.py:1037-1053)
  log "[2/6] remount /vendor rw + dirs"
  sh "mount -o remount,rw /vendor"             # ⚠️ confirm /vendor is the right rw target on G2
  sh "mkdir -p $OUR_DIRS /data/local/tmp; chmod 755 $OUR_DIRS; chmod 777 /data/local/tmp"

  # [3/6] push loader + mods + bridge + inject (deploy_goggles3.py:1054-1058)
  # Upstream verifies each push by sha256 (push_verified); do the same before trusting.
  log "[3/6] push payload"
  $ADB push "$DIST/natartos_loader.so"     "$LOADER_REMOTE"
  for m in $MODS; do $ADB push "$DIST/$m"  "/vendor/natartos/mods/$m"; done
  $ADB push "$DIST/eyepiece_bridge"        "$BRIDGE_REMOTE"
  $ADB push "$DIST/inject.sh"              "$INJECT_REMOTE"
  sh "chmod 644 $LOADER_REMOTE /vendor/natartos/mods/*.so; chmod 755 $BRIDGE_REMOTE $INJECT_REMOTE"

  # [4/6] enable mods (deploy_goggles3.py:1059)
  log "[4/6] enable mods"
  sh "for m in $MODS; do touch /vendor/natartos/enabled/\$m; done; sync"
  sh "mount -o remount,ro /vendor"             # vendor_readonly (deploy_goggles3.py:1061)

  # [5/6] inject loader into dji_glasses (deploy_goggles3.py:1068-1083)
  # ⚠️ B-H1 #3: does the G2 host run `dji_glasses` and accept LD_PRELOAD the same way?
  log "[5/6] inject loader into dji_glasses"
  sh 'busybox pkill -9 eyepiece_bridge 2>/dev/null;
      rm -f /data/local/tmp/natartos_inject.log /data/local/tmp/fb_stop /data/local/tmp/fb_override;
      setsid sh /vendor/natartos/inject.sh </dev/null >/dev/null 2>&1 &'
  ok=0
  for _ in $(seq 12); do
    sleep 1
    if sh 'for P in $(pidof dji_glasses); do case "$(cat /proc/$P/environ 2>/dev/null)" in
             *LD_PRELOAD=*natartos_loader.so*) echo loader=$P;; esac; done' | grep -q loader=; then
      log "      dji_glasses up with loader"; ok=1; break
    fi
  done
  [ "$ok" = 1 ] || { echo "FAIL: dji_glasses did not come up with the loader (B-H1 #3)"; return 1; }

  # [6/6] start bridge + forward (deploy_goggles3.py:1085-1095)
  log "[6/6] start bridge + forward"
  sh "rm -f /data/local/tmp/eyepiece.lock /data/local/tmp/eyepiece.log;
      setsid sh -c \"exec $BRIDGE_REMOTE -l /data/local/tmp/eyepiece.log\" </dev/null >/dev/null 2>&1 &"
  sleep 3
  $ADB forward "tcp:$EP_PORT" "tcp:$EP_PORT"
  log "done. feed H.264 to 127.0.0.1:$EP_PORT (task B-T5). Stop with: pigeon_stop"
}

# Teardown (deploy_goggles3.py:1898 stop_receiver): end bridge, restore SELinux
# enforcing + /vendor ro. A natartos watchdog also restores on cable-pull.
pigeon_stop() {
  sh 'busybox pkill -9 eyepiece_bridge 2>/dev/null;
      echo 1 > /data/local/tmp/fb_stop;    # overlay cleanup -> stock UI
      mount -o remount,ro /vendor 2>/dev/null;
      setenforce 1 2>/dev/null; getenforce'  # ⚠️ mirror whatever [1/6] used
  $ADB forward --remove "tcp:$EP_PORT" 2>/dev/null
  log "stopped; goggle restored (verify: enforcing, /vendor ro, no eyepiece_bridge)"
}

case "${1:-deploy}" in
  deploy) pigeon_deploy;;
  stop)   pigeon_stop;;
  *) echo "usage: $0 [deploy|stop]  (DRAFT — see B-H1 before trusting)";;
esac
