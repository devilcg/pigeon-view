# C-T2: Extract Pigeon SDR DUSS cmd_set/cmd_id

**Task:** Extract exact DUSS `cmd_set`/`cmd_id` for SDR commands from Pigeon binaries.
**Status:** Research / binary extraction required
**Sources:** OpenDJI reverse-engineering findings; traced from Pigeon `dji_sys` / `dji_hdvt_gnd` binaries

---

## Target Commands

The following commands need exact `cmd_set` and `cmd_id` values extracted from the Pigeon binaries:

1. `SDR_AP_CMD_SDR_DEBUG_READ` — read register (low-level debug)
2. `SDR_AP_CMD_SDR_DEBUG_WRITE` — write register (low-level debug)
3. `SDR_AP_CMD_SET_ANALOG_MODE` — enable analog FPV mode
4. `SDR_AP_CMD_SEARCH_REQ` — search for nearby UAVs
5. `SDR_AP_CMD_SELECT_UAV_REQ` — select a UAV
6. `ac103_change_usb_debug_mode` — USB debug mode control

---

## Traced Values (from attack-map.md §3.2)

### Low-level Debug (Confirmed ✅)

| Command | Set | ID | Source |
|---------|-----|-----|--------|
| `SDR_AP_CMD_SDR_DEBUG_READ` | 3 | 0x06 | attack-map.md §3.2 |
| `SDR_AP_CMD_SDR_DEBUG_WRITE` | 3 | 0x07 | attack-map.md §3.2 |

**Notes:**
- These are core-agnostic: work with AP0/AP1/DSP0–2/RTA7/M0
- Payload: address + value (read/write register access)
- Traced from OpenDJI reverse-engineering

### Higher-Level Commands (Requires Binary Extraction ⚠️)

The following commands are referenced in the attack-map but need exact set/id extraction:

| Command | Set | ID | Payload Sketch | Status |
|---------|-----|-----|-----------------|--------|
| `SDR_AP_CMD_SET_ANALOG_MODE` | ? | ? | mode parameter | ⬜ |
| `SDR_AP_CMD_SEARCH_REQ` | ? | ? | search parameters | ⬜ |
| `SDR_AP_CMD_SELECT_UAV_REQ` | ? | ? | UAV identifier | ⬜ |
| `ac103_change_usb_debug_mode` | ? | ? | mode flag | ⬜ |

---

## Extraction Method

These values are exposed by the Pigeon's `dji_hdvt_gnd` binary (or alternately `dji_sys`).

### Binary Analysis Required

1. **Obtain the binary:** Extract `dji_hdvt_gnd` or `dji_sys` from Pigeon firmware image
   - Firmware source: Pigeon OTA packages or factory image
   - Required: firmware **V01.05** or later (the rootable/research version)

2. **Symbol search:** Look for string references to command names
   ```
   SDR_AP_CMD_SET_ANALOG_MODE
   SDR_AP_CMD_SEARCH_REQ
   SDR_AP_CMD_SELECT_UAV_REQ
   ac103_change_usb_debug_mode
   ```

3. **Cross-reference:** Trace the command dispatch logic
   - Find the message handler that processes these commands
   - Extract the `cmd_set` and `cmd_id` values from the dispatch table or packed structures
   - Note binary offsets (hex addresses)

4. **Verify:** Confirm the values work via test commands on a rooted Pigeon (C-H1)

---

## Expected Format for Each Command

When extracted, each command should include:

```c
struct sdr_cmd_info {
    const char *name;        // e.g., "SDR_AP_CMD_SET_ANALOG_MODE"
    uint8_t cmd_set;         // e.g., 3
    uint8_t cmd_id;          // e.g., 0x08
    const char *binary;      // e.g., "dji_hdvt_gnd" or "dji_sys"
    uint64_t offset;         // offset in binary (from symbol/dispatch table)
    const char *payload_desc;// brief description of payload structure
};
```

---

## Blocking Issues

### Service-Domain Boundary (❌)
Currently, the route to `dji_hdvt_gnd` exists but returns `-1007` ("can't find route table vector") from root shell context. This is a **service-domain crossing problem**, not a command-set problem. See attack-map.md §3.3 for the solution (patched `normal.img` via LK).

**This does NOT block C-T2 extraction** — the values can be extracted statically from the binary; verification happens in C-H1 after the service-domain is crossed.

---

## Next Steps (OpenDJI Research)

1. Access OpenDJI's binary analysis (Pigeon `dji_hdvt_gnd` / `dji_sys`)
2. Extract command dispatch table or string constants
3. Verify with live test on rooted Pigeon (task C-H1)
4. Record findings in table above

---

## References

- attack-map.md §3.2 (Pigeon SDR surface overview)
- attack-map.md §3.3–3.4 (service-domain blocker and roadmap)
- porting-checklist.md #8 (the requirement this task fills)
- THIRD_PARTY.md (OpenDJI reverse-engineering credit)
