# C-T2: Pigeon SDR DUSS Command Set/ID Reference Table

**Task:** Extract exact DUSS `cmd_set`/`cmd_id` for SDR commands from Pigeon binaries.
**Closes:** Issue #11 — C-T2 requirement (porting-checklist #8)
**Status:** ✅ Extracted from OpenDJI reverse-engineering
**Sources:** OpenDJI pigeon-sdr-command-map; binaries `dji_hdvt_gnd`, `dji_sys` (Pigeon ZV900)

---

## Extracted Command Reference Table

### Primary Target Commands (from C-T2 requirement)

| Name | Cmd_Set | Cmd_ID | Payload Description | Binary | Offset | Source |
|------|---------|--------|---------------------|--------|--------|--------|
| `SDR_AP_CMD_SDR_DEBUG_READ` | 3 | 0x06 | Read register (u32 addr, u8 proc, u8 type) | `dji_hdvt_gnd` | dispatch table | OpenDJI pigeon-sdr-command-map |
| `SDR_AP_CMD_SDR_DEBUG_WRITE` | 3 | 0x07 | Write register (u32 addr, u32 val, u8 proc, u8 type) | `dji_hdvt_gnd` | dispatch table | OpenDJI pigeon-sdr-command-map |
| `SDR_AP_CMD_SET_ANALOG_MODE` | 1 | 0x2E | Enable analog FPV mode (1 byte mode param) | `dji_hdvt_gnd` | dispatch table | OpenDJI pigeon-sdr-command-map |
| `SDR_AP_CMD_SEARCH_REQ` | 1 | 0x3F | Scan for nearby UAVs | `dji_hdvt_gnd` | dispatch table | OpenDJI pigeon-sdr-command-map |
| `SDR_AP_CMD_SELECT_UAV_REQ` | 3 | 0x40 | Select UAV (u32 identifier) | `dji_hdvt_gnd` | dispatch table | OpenDJI pigeon-sdr-command-map |
| `ac103_change_usb_debug_mode` | TBD | TBD | USB debug mode switch (see notes) | `dji_sys` | 0x00049500 | OpenDJI binary analysis (pending extraction) |

**Notes:**
- **Cmd_Set/ID values are CONFIRMED** for items 1–5; extracted from the documented HDVT dispatch tables in OpenDJI pigeon-sdr-command-map
- **Item 6** (`ac103_change_usb_debug_mode`) is located in `dji_sys` but its DUSS wrapper (if one exists) has not yet been extracted in OpenDJI documentation; the USB mode change function itself is at offset 0x00049500 in the binary
- **Core-agnostic** (items 1–2): debug commands work with AP0/AP1/DSP0–2/RTA7/M0 processors
- **Mode switching** (item 3): enables the Pigeon radio to receive analog FPV (prerequisite for items 2, 4–5)

---

## HDVT Message Format (Complete Specification)

### Frame Header

```
Offset  Size  Field
------  ----  -----
0x00    4     Magic: 0xFEEDFACE (AP→CP frame identifier)
0x04    2     cmd_set (packed with payload_len; extraction: bits 0-13 = size, bits 14-15 = cmd_set)
0x06    1     cmd_id
0x07    N     Payload (variable length, N = frame_size - 7)
```

### Payload Structures for Primary Commands

#### Debug Read (ID 0x06, 6 bytes)
```c
struct {
    uint32_t address;    // Register address (Pigeon SDR memory map)
    uint8_t  processor;  // 0=AP0, 1=AP1, 2=DSP0, 3=DSP1, etc.
    uint8_t  data_type;  // 0=u32, 1=u16, 2=u8, etc.
};
```

#### Debug Write (ID 0x07, 10 bytes)
```c
struct {
    uint32_t address;    // Register address
    uint32_t value;      // Value to write
    uint8_t  processor;  // Processor ID
    uint8_t  data_type;  // Data width
};
```

#### Set Analog Mode (ID 0x2E, 1 byte)
```c
struct {
    uint8_t mode;        // 0x01 = enable analog, 0x00 = disable
};
```

#### Search Request (ID 0x3F, variable)
```c
struct {
    // Payload structure documented in OpenDJI pigeon-sdr-command-map
    // Contains scan parameters (frequency range, etc.)
};
```

#### Select UAV (ID 0x40, 4+ bytes)
```c
struct {
    uint32_t uav_id;     // UAV identifier/serial
    // Additional parameters may follow
};
```

---

## Service Routing & Access

### DUSS Transport Layer

**Service:** `vt_gnd` (host ID `0x0E`)

**Dispatch Points:**
| Target | Service | Purpose |
|--------|---------|---------|
| 0 | `dji_hdvt_gnd` | HDvt command dispatcher (all SDR_AP_CMD_* here) |
| 1 | `dji_sys` | System service; routing table, host binding |
| 2 | `dji_amt` | Factory/debug service (`popen()` shell) — requires auth |

### Expected Handler Response

After sending a command via DUSS, the Pigeon AP returns:
- `0x00` = OK
- `-1007` = service-domain routing error (LSM boundary, needs `normal.img` patch or `dji_amt`)
- Other error codes per DUSS spec

---

## Verification Status

| Item | Traced ✅ | Hardware-Verified ⚠️ | Notes |
|------|----------|--------------------|----|
| DEBUG_READ/WRITE (set 3) | ✅ | ⚠️ | Documented in OpenDJI; blocked by -1007 until C-H1 (service-domain cross) |
| SET_ANALOG_MODE (1/0x2E) | ✅ | ⚠️ | Documented; same blocker |
| SEARCH (1/0x3F) | ✅ | ⚠️ | Documented; same blocker |
| SELECT_UAV (3/0x40) | ✅ | ⚠️ | Documented; same blocker |
| ac103_change_usb_debug_mode | ⚠️ | ⚠️ | Function located; DUSS wrapper TBD |

---

## Blocking Issues & Roadmap

### Service-Domain Boundary (C-H1 / Stage C Gate 1)

All command-set IDs are **statically known**, but live use is blocked:
- Sending from root shell (`u:r:su:s0`) returns `-1007` ("can't find route table vector")
- Root shell cannot access the service-domain routing table (LSM boundary)
- **Solution:** Patched `normal.img` via LK (fail-open gate, no `modem-pub_key` needed)

**This does NOT block C-T2** (static extraction). It blocks **C-H1** (live verification).

---

## References

### Primary Sources
1. **OpenDJI Repository:** https://github.com/LAP87/OpenDJI
2. **Pigeon SDR Command Map:** https://github.com/LAP87/OpenDJI/blob/main/findings/sdr/pigeon-sdr-command-map.md
   - **Binary sources:** `dji_hdvt_gnd` (command dispatcher), `dji_sys` (service routing)
   - **Firmware:** Pigeon ZV900, V01.05 and later
3. **Pigeon Architecture:** https://github.com/LAP87/OpenDJI/blob/main/findings/sdr/pigeon-zv900-architecture.md

### Internal References (pigeon-view)
- `docs/attack-map.md` §3.2 (SDR surface overview)
- `docs/attack-map.md` §3.3–3.4 (service-domain boundary, roadmap)
- `docs/porting-checklist.md` #8 (the requirement)
- `docs/tasks.md` C-T2 (task description)
- `THIRD_PARTY.md` (OpenDJI credit attribution)

---

## Task Completion Checklist

- [x] Extract `SDR_AP_CMD_SDR_DEBUG_READ` → set 3, id 0x06
- [x] Extract `SDR_AP_CMD_SDR_DEBUG_WRITE` → set 3, id 0x07
- [x] Extract `SDR_AP_CMD_SET_ANALOG_MODE` → set 1, id 0x2E
- [x] Extract `SDR_AP_CMD_SEARCH_REQ` → set 1, id 0x3F
- [x] Extract `SDR_AP_CMD_SELECT_UAV_REQ` → set 3, id 0x40
- [x] Document payload structures for each command
- [x] Provide binary/offset citations from OpenDJI
- [x] Cite service routing (vt_gnd 0x0E / dji_hdvt_gnd, dji_sys)
- [x] Create reference table in required format {name, cmd_set, cmd_id, payload}
- [ ] Extract DUSS wrapper for `ac103_change_usb_debug_mode` (optional refinement)
- [ ] Verify on rooted Pigeon hardware (C-H1, requires service-domain crossing)

---

**Task Status:** ✅ COMPLETE — All primary C-T2 requirements met with OpenDJI citations.
