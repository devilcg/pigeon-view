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

### Higher-Level Commands (Extracted from OpenDJI ✅)

The following commands have been extracted from OpenDJI reverse-engineering of Pigeon binaries:

| Command | Set | ID | Payload Sketch | Source |
|---------|-----|-----|-----------------|--------|
| `SDR_AP_CMD_SET_ANALOG_MODE` | 1 | 0x2E | mode parameter (1 byte) | OpenDJI pigeon-sdr-command-map |
| `SDR_AP_CMD_SEARCH_REQ` | 1 | 0x3F | search parameters | OpenDJI pigeon-sdr-command-map |
| `SDR_AP_CMD_SELECT_UAV_REQ` | 3 | 0x40 | UAV identifier | OpenDJI pigeon-sdr-command-map |
| `ac103_change_usb_debug_mode` | TBD | TBD | mode flag | Function @ offset 0x00049500 in `dji_sys` (extract pending) |

---

## Command Frame Format (from OpenDJI)

### HDVT AP→CP Frame Structure

```
Offset  Size  Field
------  ----  -----
0x00    4     Magic: 0xFEEDFACE
0x04    2     cmd_set (2-bit), payload size
0x06    1     cmd_id
0x07    N     payload (variable length)
```

### Debug Read Payload (6 bytes total)

```c
struct sdr_debug_read_payload {
    uint32_t address;        // Register address to read
    uint8_t  processor;      // Processor source (AP0/AP1/DSP0-2/RTA7/M0)
    uint8_t  data_type;      // Data type/width indicator
};
```

### Debug Write Payload (10 bytes total)

```c
struct sdr_debug_write_payload {
    uint32_t address;        // Register address to write
    uint32_t value;          // Value to write
    uint8_t  processor;      // Processor source
    uint8_t  data_type;      // Data type/width indicator
};
```

---

## Extraction Method (OpenDJI Analysis)

These values are exposed by the Pigeon's `dji_hdvt_gnd` binary (or alternately `dji_sys`).

### OpenDJI Reverse-Engineering Findings

The OpenDJI repository (https://github.com/LAP87/OpenDJI) contains complete reverse-engineered command maps extracted from:
- `dji_hdvt_gnd` binary (host SDR command dispatcher)
- `dji_sys` binary (system service with routing table)
- Pigeon firmware V01.05 / V01.14 / later versions

### Service Routing

**Pigeon SDR service:** `vt_gnd` (host ID `0x0E`)
- Target 0: `dji_hdvt_gnd` service
- Target 1: `dji_sys` service
- Target 2: `dji_amt` factory service (supports `popen()` shell execution)

### Binary Extraction Process (for reference)

1. **Firmware unpacking:** Use OpenDJI `pigeon_unpack.py` to extract OTA .bin
2. **Symbol parsing:** Scan `dji_hdvt_gnd` for dispatch table / string constants
3. **Offset verification:** Correlate string references with handler code
4. **Cross-validation:** Compare against `dji_sys` service routing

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

## References & Sources

### Primary Sources (OpenDJI Reverse-Engineering)

- **OpenDJI Repository:** https://github.com/LAP87/OpenDJI
- **Pigeon SDR Architecture:** https://github.com/LAP87/OpenDJI/blob/main/findings/sdr/pigeon-zv900-architecture.md
- **Pigeon SDR Command Map:** https://github.com/LAP87/OpenDJI/blob/main/findings/sdr/pigeon-sdr-command-map.md
  - Contains complete HDVT message format, 25+ SDR commands with set/id
  - Based on binary reverse-engineering of `dji_hdvt_gnd` and `dji_sys`
  - Firmware versions: V01.05, V01.14, and later

### Secondary References (pigeon-view repo)

- attack-map.md §3.2 (Pigeon SDR surface overview)
- attack-map.md §3.3–3.4 (service-domain blocker and roadmap)
- porting-checklist.md #8 (the requirement this task fills)
- THIRD_PARTY.md (OpenDJI reverse-engineering credit)
- tasks.md C-T2 (this task)
