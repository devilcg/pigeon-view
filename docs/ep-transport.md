# EP transport — H.264 to the goggle (Task B-T5)

How the phone/PC sends H.264 to the on-goggle receiver (`eyepiece_bridge` →
`pv_decode` → `pv_plane`).

## Framing (traced)

The receiver reads length-prefixed Annex-B access units over TCP:

```
[u32le length][Annex-B AU bytes]   repeated
```

- `length` is a little-endian uint32: the byte count of the AU that follows.
- The AU is raw Annex-B (start codes `00 00 01` / `00 00 00 01` included).

Source: OpenDJI's PC-display tunnel documents exactly `[u32le len][Annex-B AU]`
(display-compositor-and-ui.md §3). natartos's `eyepiece_bridge` is the receiver
that consumes this stream.

## Port

- `eyepiece_bridge` listens on **EP_PORT = 42420** (shramko deploy_goggles3.py:55);
  `pigeon_deploy` does `adb forward tcp:42420`.
- OpenDJI's separate PC-display variant used TCP 5572 — same framing, different port.

We use **42420** to match the eyepiece receiver we deploy.

## Sender

`scripts/ep_send.py` is a reference sender: it splits an Annex-B `.h264` file into
units and writes each as `[u32le len][unit]` to a TCP socket. The real sender lives
in goggles2-android-bridge (it already produces this H.264); this script is for
bring-up and for the round-trip test.

```sh
# feed a file to the forwarded receiver
python3 scripts/ep_send.py --host 127.0.0.1 --port 42420 clip.h264
# verify the framing round-trips byte-exact (no goggle needed)
python3 scripts/ep_send.py --selftest
```

## Verification

`--selftest` runs a loopback server + client and asserts that every unit sent is
received byte-exact after de-framing. This is the B-T5 acceptance test and runs on
any host (no goggle).

## Note on the Android sender (goggles2-android-bridge)

The app already encodes H.264 (MediaCodec). The change is only to add this framing
and a TCP client to the forwarded port — the encoded bytes are unchanged. Keep the
same `[u32le len][AU]` layout so the on-goggle receiver needs no change.
