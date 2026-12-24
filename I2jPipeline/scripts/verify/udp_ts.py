#!/usr/bin/env python3
"""udp_ts.py -- loopback-only UDP transport-stream helper for the card-free tests.

  udp_ts.py recv <addr> <port> <out.ts> <seconds>
      receive datagrams sent to <addr>:<port> for <seconds>, append to out.ts
  udp_ts.py send <in.ts> <addr> <port> <mbps> <seconds>
      send in.ts to <addr>:<port> in 1316-byte datagrams (7 TS packets, as
      the pipeline's own UDP sink and UdpMcTester do) at <mbps>, looping the
      file, for <seconds>
  udp_ts.py summary <file.ts>
      structural summary of a TS for comparing two captures whose bytes differ
      (timestamps, timing): PAT/PMT, stream types and PIDs, PES stream ids,
      PCR PID and cadence, MPEG-2 video sequence header, AC-3 sync info,
      continuity errors, and each PID's share of the packets.

<addr> is 127.0.0.1 (unicast loopback) or an administratively scoped
multicast group 239.0.0.0/8 -- anything else is refused.

NETWORK SAFETY: nothing this program sends can leave the machine.  Unicast
goes to 127.0.0.1 only.  Multicast is sent with IP_MULTICAST_IF = 127.0.0.1
(the loopback interface), IP_MULTICAST_TTL = 0 (host-local scope) and
IP_MULTICAST_LOOP = 1, and groups are joined on the loopback interface only
(IP_ADD_MEMBERSHIP with interface 127.0.0.1), so no IGMP report or datagram
goes to the LAN.  This is how the 3D Crew fed the pipeline on a unit too:
UdpMcTester's stream.bat sends to 235.110.110.111 with if-ip 127.0.0.1.
"""
import collections
import socket
import sys
import time

LOOPBACK = "127.0.0.1"
TS = 188


def check_addr(addr):
    if addr == LOOPBACK:
        return False
    o = [int(x) for x in addr.split(".")]
    if len(o) == 4 and o[0] == 239 and all(0 <= x <= 255 for x in o):
        return True
    sys.exit("udp_ts.py: refusing address %s (only 127.0.0.1 or 239.x.x.x on loopback)" % addr)


def recv(addr, port, out, seconds):
    mc = check_addr(addr)
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 4 << 20)
    if mc:
        s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        # bind the loopback address, never 0.0.0.0: a wildcard bind is an
        # inbound listener on every interface, which makes Windows Defender
        # Firewall show a "Windows Security Alert" on the user's desktop (a
        # system dialog: hiddesk cannot hide it).  Windows delivers the
        # group's datagrams to a socket bound to the joining interface.
        s.bind((LOOPBACK, port))
        s.setsockopt(socket.IPPROTO_IP, socket.IP_ADD_MEMBERSHIP,
                     socket.inet_aton(addr) + socket.inet_aton(LOOPBACK))
    else:
        s.bind((LOOPBACK, port))
    s.settimeout(0.2)
    end = time.time() + seconds
    n = 0
    with open(out, "ab") as f:
        while time.time() < end:
            try:
                d = s.recv(65536)
            except socket.timeout:
                continue
            f.write(d)
            n += 1
    s.close()
    print("recv: %d datagrams" % n)


def send(path, addr, port, mbps, seconds):
    mc = check_addr(addr)
    data = open(path, "rb").read()
    data = data[:len(data) - len(data) % TS]
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    if mc:
        s.setsockopt(socket.IPPROTO_IP, socket.IP_MULTICAST_IF, socket.inet_aton(LOOPBACK))
        s.setsockopt(socket.IPPROTO_IP, socket.IP_MULTICAST_TTL, 0)
        s.setsockopt(socket.IPPROTO_IP, socket.IP_MULTICAST_LOOP, 1)
    s.setsockopt(socket.IPPROTO_IP, socket.IP_TTL, 1)
    dst = (addr, port)
    dg = 7 * TS
    per = dg * 8 / (mbps * 1e6)          # seconds per datagram
    t0 = time.perf_counter()
    end = t0 + seconds
    i = off = 0
    while True:
        due = t0 + i * per
        now = time.perf_counter()
        if now >= end:
            break
        if due > now:
            time.sleep(min(due - now, 0.01))
            continue
        if off + dg > len(data):
            off = 0
        s.sendto(data[off:off + dg], dst)
        off += dg
        i += 1
    s.close()
    print("send: %d datagrams" % i)


def summary(path):
    d = open(path, "rb").read()
    # resynchronise on 0x47 every 188 bytes
    start = 0
    while start < TS and not all(start + k * TS < len(d) and d[start + k * TS] == 0x47 for k in range(5)):
        start += 1
    pk = [d[i:i + TS] for i in range(start, len(d) - TS + 1, TS) if d[i] == 0x47]
    out = []
    w = out.append
    if not pk:
        w("ts: no packets")
        return out
    cnt = collections.Counter()
    cc_last, cc_err = {}, collections.Counter()
    sections = {}
    pcr = collections.defaultdict(list)
    pes_ids = collections.defaultdict(set)
    first_payload = {}
    for i, p in enumerate(pk):
        pid = ((p[1] & 0x1F) << 8) | p[2]
        pusi = p[1] & 0x40
        afc = (p[3] >> 4) & 3
        cc = p[3] & 15
        cnt[pid] += 1
        if pid != 0x1FFF and afc & 1:
            if pid in cc_last and cc != (cc_last[pid] + 1) & 15 and cc != cc_last[pid]:
                cc_err[pid] += 1
            cc_last[pid] = cc
        pos = 4
        if afc & 2:
            alen = p[4]
            if alen and p[5] & 0x10 and alen >= 7:
                b = p[6:12]
                base = (b[0] << 25) | (b[1] << 17) | (b[2] << 9) | (b[3] << 1) | (b[4] >> 7)
                ext = ((b[4] & 1) << 8) | b[5]
                pcr[pid].append((i, base * 300 + ext))
            pos = 5 + alen
        if not afc & 1 or pos >= TS:
            continue
        pl = p[pos:]
        if pusi:
            if pid in (0,) or pid in sections.get("pmt_pids", ()):
                ptr = pl[0]
                sec = pl[1 + ptr:]
                sections.setdefault(pid, bytes(sec))
                if pid == 0 and sec and sec[0] == 0:
                    slen = ((sec[1] & 15) << 8) | sec[2]
                    progs = {}
                    for k in range(8, 3 + slen - 4, 4):
                        pn = (sec[k] << 8) | sec[k + 1]
                        progs[pn] = ((sec[k + 2] & 0x1F) << 8) | sec[k + 3]
                    sections["pat"] = progs
                    sections["pmt_pids"] = set(v for n, v in progs.items() if n)
            elif pl[:3] == b"\x00\x00\x01":
                pes_ids[pid].add(pl[3])
                if pid not in first_payload:
                    first_payload[pid] = bytes(pl)
    total = len(pk)
    w("ts: packets>0 %s, pids %d" % ("yes" if total else "no", len(cnt)))
    pat = sections.get("pat", {})
    w("PAT: " + ", ".join("pgm %d -> pmt %d" % (n, v) for n, v in sorted(pat.items())))
    roles = {0: "PAT", 0x1FFF: "null"}
    for n, pmt_pid in sorted(pat.items()):
        if not n:
            continue
        roles[pmt_pid] = "PMT %d" % n
        sec = sections.get(pmt_pid)
        if not sec or sec[0] != 2:
            w("PMT %d (pid %d): not seen" % (n, pmt_pid))
            continue
        slen = ((sec[1] & 15) << 8) | sec[2]
        pcr_pid = ((sec[8] & 0x1F) << 8) | sec[9]
        pil = ((sec[10] & 15) << 8) | sec[11]
        w("PMT %d (pid %d): pcr pid %d, program descriptors %s" % (
            n, pmt_pid, pcr_pid, descr_tags(sec[12:12 + pil])))
        k = 12 + pil
        while k < 3 + slen - 4:
            st = sec[k]
            epid = ((sec[k + 1] & 0x1F) << 8) | sec[k + 2]
            eil = ((sec[k + 3] & 15) << 8) | sec[k + 4]
            w("  stream type 0x%02x pid %d descriptors %s" % (st, epid, descr_tags(sec[k + 5:k + 5 + eil])))
            roles.setdefault(epid, "es type 0x%02x" % st)
            k += 5 + eil
    # coarse shares: video vs null stuffing depends on the run's timing
    # (the same original gives 65 % or 75 % video when re-encoding a TS input)
    w("PIDs (share of packets: <1%, 1-10%, 10-50%, >50%):")
    for pid in sorted(cnt):
        f = 100.0 * cnt[pid] / total
        share = "<1%" if f < 1 else "1-10%" if f < 10 else "10-50%" if f < 50 else ">50%"
        w("  pid %d (%s): %s%s%s" % (
            pid, roles.get(pid, "other"), share,
            ", PES ids " + ",".join("0x%02x" % x for x in sorted(pes_ids[pid])) if pes_ids.get(pid) else "",
            # up to 3 continuity errors per PID are not reported: with a TS
            # input both builds sometimes show 1-3 (INFERRED: the output starts on the
            # bars source and switches to the input), depending on timing
            ", CC errors >3" if cc_err[pid] > 3 else ""))
    for pid in sorted(pcr):
        v = pcr[pid]
        if len(v) < 3:
            w("PCR pid %d: %d samples" % (pid, len(v)))
            continue
        gaps = sorted((b[1] - a[1]) / 27000.0 for a, b in zip(v, v[1:]) if b[1] > a[1])
        med = gaps[len(gaps) // 2] if gaps else 0
        # bitrate from PCR: packets between PCRs * 188 * 8 / time
        rates = sorted((b[0] - a[0]) * TS * 8 / ((b[1] - a[1]) / 27e6)
                       for a, b in zip(v, v[1:]) if b[1] > a[1])
        rate = rates[len(rates) // 2] if rates else 0
        w("PCR pid %d: interval median %d ms (5 ms steps), max <= 100 ms: %s, TS rate ~%.1f Mbps" % (
            pid, 5 * round(med / 5), "yes" if gaps and gaps[-1] <= 100 else "no", round(rate / 1e6, 1)))
    for pid in sorted(first_payload):
        pl = first_payload[pid]
        sid = pl[3]
        hl = pl[8] if len(pl) > 8 else 0
        es = pl[9 + hl:]
        if 0xE0 <= sid <= 0xEF:
            k = es.find(b"\x00\x00\x01\xb3")
            if k >= 0 and k + 8 <= len(es):
                h = es[k + 4:k + 8]
                wd = (h[0] << 4) | (h[1] >> 4)
                ht = ((h[1] & 15) << 8) | h[2]
                w("video pid %d: MPEG-2 sequence %dx%d aspect %d frame-rate code %d" % (
                    pid, wd, ht, h[3] >> 4, h[3] & 15))
            elif es.find(b"\x00\x00\x00\x01") >= 0 or es.find(b"\x00\x00\x01\x09") >= 0:
                w("video pid %d: H.264 start codes" % pid)
            else:
                w("video pid %d: first PES without sequence header" % pid)
        elif sid == 0xBD or 0xC0 <= sid <= 0xDF:
            k = es.find(b"\x0b\x77")
            if k >= 0 and k + 6 <= len(es):
                fscod = es[k + 4] >> 6
                frm = es[k + 4] & 0x3F
                w("audio pid %d: AC-3 fscod %d frmsizecod %d" % (pid, fscod, frm))
            elif sid >= 0xC0 and es[:1] == b"\xff":
                w("audio pid %d: MPEG audio" % pid)
            else:
                w("audio pid %d: stream id 0x%02x" % (pid, sid))
    return out


def descr_tags(b):
    tags = []
    k = 0
    while k + 2 <= len(b):
        tags.append("0x%02x" % b[k])
        k += 2 + b[k + 1]
    return "[" + ",".join(tags) + "]"


def main(a):
    if len(a) == 5 and a[0] == "recv":
        recv(a[1], int(a[2]), a[3], float(a[4]))
    elif len(a) == 6 and a[0] == "send":
        send(a[1], a[2], int(a[3]), float(a[4]), float(a[5]))
    elif len(a) == 2 and a[0] == "summary":
        print("\n".join(summary(a[1])))
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main(sys.argv[1:])
