"""Minimal TI COFF2 (C6000) reader: sections + symbols."""
import struct, sys
class Coff:
    def __init__(s, path):
        d = s.d = open(path, 'rb').read()
        (s.ver, s.nscn, s.ts, s.symptr, s.nsyms, s.opthdr, s.flags, s.target) = struct.unpack_from('<HHIIIHHH', d, 0)
        off = 22 + s.opthdr
        s.strtab_off = s.symptr + s.nsyms * 18
        s.sections = []
        for i in range(s.nscn):
            raw = d[off:off+48]
            name = s._name(raw[0:8])
            paddr, vaddr, size, scnptr, relptr, lnnoptr, nreloc, nlnno, flags, rsvd, page = struct.unpack_from('<IIIIIIIIIHH', raw, 8)
            s.sections.append(dict(name=name, paddr=paddr, vaddr=vaddr, size=size, scnptr=scnptr, flags=flags, nreloc=nreloc, page=page))
            off += 48
    def _name(s, raw):
        if raw[:4] == b'\0\0\0\0':
            o = struct.unpack_from('<I', raw, 4)[0]
            e = s.d.index(b'\0', s.strtab_off + o)
            return s.d[s.strtab_off + o:e].decode('latin1')
        return raw.split(b'\0')[0].decode('latin1')
    def symbols(s):
        i = 0
        while i < s.nsyms:
            raw = s.d[s.symptr + i*18: s.symptr + i*18 + 18]
            name = s._name(raw[0:8])
            val, scn, typ, sclass, naux = struct.unpack_from('<IhHBB', raw, 8)
            yield dict(name=name, value=val, scn=scn, type=typ, sclass=sclass)
            i += 1 + naux
    def section_data(s, name):
        for sc in s.sections:
            if sc['name'] == name:
                return s.d[sc['scnptr']:sc['scnptr']+sc['size']]
if __name__ == '__main__':
    c = Coff(sys.argv[1])
    print('ver %#x nscn %d ts %d nsyms %d opthdr %d flags %#x target %#x' % (c.ver, c.nscn, c.ts, c.nsyms, c.opthdr, c.flags, c.target))
    for sc in c.sections:
        print('  %-28s vaddr %08x size %8x off %8x flags %08x' % (sc['name'], sc['vaddr'], sc['size'], sc['scnptr'], sc['flags']))
