#!/usr/bin/env python3
"""EP transport reference sender + round-trip self-test (Task B-T5).

Framing (see docs/ep-transport.md): [u32le length][Annex-B unit], repeated.
Traced from OpenDJI's PC-display tunnel ([u32le len][Annex-B AU]); the receiver is
natartos eyepiece_bridge on EP_PORT 42420.

Usage:
  python3 ep_send.py --host 127.0.0.1 --port 42420 clip.h264   # send a file
  python3 ep_send.py --selftest                                # loopback round-trip
"""
import argparse
import socket
import struct
import sys
import threading

EP_PORT = 42420


def split_annexb(data: bytes):
    """Split an Annex-B stream into units at start codes (00 00 01 / 00 00 00 01).
    Each returned unit begins with its start code, so concatenation is identity."""
    starts = []
    i, n = 0, len(data)
    while i < n - 2:
        if data[i] == 0 and data[i + 1] == 0:
            if data[i + 2] == 1:
                starts.append(i); i += 3; continue
            if i < n - 3 and data[i + 2] == 0 and data[i + 3] == 1:
                starts.append(i); i += 4; continue
        i += 1
    if not starts:
        return [data] if data else []
    units = []
    for k, s in enumerate(starts):
        e = starts[k + 1] if k + 1 < len(starts) else n
        units.append(data[s:e])
    return units


def frame(unit: bytes) -> bytes:
    return struct.pack('<I', len(unit)) + unit


def deframe_stream(recv_bytes):
    """Generator: yield each unit from a callable recv_bytes(n)->bytes (exact n)."""
    while True:
        hdr = recv_bytes(4)
        if not hdr:
            return
        (length,) = struct.unpack('<I', hdr)
        yield recv_bytes(length)


def send_file(host, port, path):
    with open(path, 'rb') as f:
        data = f.read()
    units = split_annexb(data)
    with socket.create_connection((host, port)) as s:
        for u in units:
            s.sendall(frame(u))
    print(f'sent {len(units)} unit(s), {len(data)} bytes to {host}:{port}')


def _recv_exact(sock):
    def r(n):
        buf = b''
        while len(buf) < n:
            chunk = sock.recv(n - len(buf))
            if not chunk:
                return buf if buf else b''
            buf += chunk
        return buf
    return r


def selftest():
    # Synthetic Annex-B: three NALs of different sizes.
    sc = b'\x00\x00\x00\x01'
    units_in = [sc + b'\x67' + b'A' * 10,      # SPS-ish
                sc + b'\x68' + b'B' * 4,        # PPS-ish
                b'\x00\x00\x01' + b'\x65' + b'C' * 777]  # IDR-ish (3-byte sc)
    stream = b''.join(units_in)
    assert split_annexb(stream) == units_in, 'split/concat is not identity'

    received = []
    srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    srv.bind(('127.0.0.1', 0))
    port = srv.getsockname()[1]
    srv.listen(1)

    def server():
        conn, _ = srv.accept()
        for u in deframe_stream(_recv_exact(conn)):
            received.append(u)
        conn.close()

    t = threading.Thread(target=server)
    t.start()
    with socket.create_connection(('127.0.0.1', port)) as c:
        for u in units_in:
            c.sendall(frame(u))
    t.join(timeout=5)
    srv.close()

    if received != units_in:
        print(f'FAIL: round-trip mismatch ({len(received)} units back)')
        return 1
    print(f'ok: {len(received)} units round-tripped byte-exact; '
          f'reassembled stream identical: {b"".join(received) == stream}')
    print('all checks passed')
    return 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('file', nargs='?')
    ap.add_argument('--host', default='127.0.0.1')
    ap.add_argument('--port', type=int, default=EP_PORT)
    ap.add_argument('--selftest', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    if not a.file:
        ap.error('give an .h264 file or --selftest')
    send_file(a.host, a.port, a.file)
    return 0


if __name__ == '__main__':
    sys.exit(main())
