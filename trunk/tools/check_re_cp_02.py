#!/usr/bin/env python3
"""Check RE-CP-02 partitions, optional device Factory and a built Padavan image."""
import argparse
import hashlib
import json
import lzma
from pathlib import Path
import re
import struct
import subprocess
import tempfile
import zlib

ROOT = Path(__file__).resolve().parents[1]


def partition_check(board=True, kernel_size=0x2b8070):
    header = ROOT / 'linux-3.4.x/drivers/mtd/ralink/ralink-flash-map.h'
    code = r'''
#include <stdint.h>
#include <stdio.h>
struct mtd_partition { const char *name; uint64_t size, offset; unsigned mask_flags; };
#define MTD_WRITEABLE 0x400
#define MTDPART_OFS_APPEND ((uint64_t)-1)
#define CONFIG_RT2880_FLASH_16M 1
#define CONFIG_RT2880_ROOTFS_IN_FLASH 1
#define CONFIG_ROOTFS_IN_FLASH_NO_PADDING 1
#define CONFIG_MTD_STORE_PART_SIZ 0x80000
%s
#include "%s"
int main(void) {
    unsigned i;
    uint64_t end = 0;
    recalc_partitions(0x1000000, %d);
    for (i = 0; i < sizeof(rt2880_partitions)/sizeof(rt2880_partitions[0]); ++i) {
        struct mtd_partition *p = &rt2880_partitions[i];
        if (p->offset == MTDPART_OFS_APPEND) p->offset = end;
        end = p->offset + p->size;
        printf("%%s %%llx %%llx %%x\n", p->name,
               (unsigned long long)p->offset, (unsigned long long)p->size, p->mask_flags);
    }
    return 0;
}
''' % ('#define CONFIG_MTD_JDCLOUD_RE_CP_02_LAYOUT 1' if board else '', header, kernel_size)
    with tempfile.TemporaryDirectory(prefix='re-cp-02-map-') as tmp:
        src, exe = Path(tmp)/'map.c', Path(tmp)/'map'
        src.write_text(code)
        subprocess.run(['gcc', '-std=gnu89', '-Wall', '-Werror', str(src), '-o', str(exe)], check=True)
        lines = subprocess.check_output([str(exe)], text=True).splitlines()
    parts = {p[0]: tuple(int(v, 16) for v in p[1:]) for p in map(str.split, lines)}
    expected = ({'Bootloader': (0, 0x40000), 'U-Boot_env': (0x40000, 0x10000),
                 'Factory': (0x50000, 0x40000), 'Config': (0xf70000, 0x10000),
                 'Storage': (0xf80000, 0x80000), 'Firmware_Stub': (0x90000, 0xee0000)}
                if board else {'Bootloader': (0, 0x30000), 'Config': (0x30000, 0x10000),
                               'Factory': (0x40000, 0x10000), 'Firmware_Stub': (0x50000, 0xf30000)})
    for name, value in expected.items():
        assert parts[name][:2] == value, (name, parts[name], value)
    if board:
        for name in ('Bootloader', 'U-Boot_env', 'Factory'):
            assert parts[name][2] & 0x400, name + ' must be read-only'
        ranges = sorted((o, o+s, n) for n, (o, s, _) in parts.items() if n != 'Firmware_Stub')
        for left, right in zip(ranges, ranges[1:]):
            assert left[1] <= right[0], (left, right)
        assert ranges[-1][1] == 0x1000000
    return {k: {'offset': hex(v[0]), 'size': hex(v[1]), 'read_only': bool(v[2])} for k,v in parts.items()}


def factory_check(path):
    data = path.read_bytes()
    assert len(data) == 0x40000, 'expected complete 256 KiB Factory'
    assert data[:2] == b'\x15\x79', 'not an MT7915 EEPROM at Factory+0'
    macs = {}
    for name, offset in [('wifi_2g', 4), ('wifi_5g', 10), ('lan', 0x3fff4), ('wan', 0x3fffa)]:
        mac = data[offset:offset+6]
        assert not mac[0] & 1 and mac != bytes(6), (name, 'invalid MAC')
        macs[name] = mac.hex(':')
    assert len(set(macs.values())) == 4, 'expected distinct LAN/WAN and radio MACs'
    assert data[0x190] >> 6 == 2 and data[0x191] >> 6 == 1, 'unexpected DBDC bands'
    assert data[0x190] & 7 == 2 and (data[0x190] >> 3) & 7 == 2
    assert data[0x193] & 3 == 2 and (data[0x193] >> 4) & 3 == 2
    references = {}
    eeprom_dir = ROOT/'proprietary/rt_wifi/rtpci/7.3.0.1/mt7915/embedded/include/eeprom'
    for path in sorted(eeprom_dir.glob('mt7915_e2p_*.h')):
        text = path.read_text()
        array = text[text.index('{'):text.index('}')]
        ref = bytes(int(x,16) for x in re.findall(r'0x([\da-fA-F]{2})\b', array))
        assert len(ref) == 0xe00
        references[path.stem] = {'wifi_conf_190_197_matches': data[0x190:0x198] == ref[0x190:0x198],
                                'different_bytes_in_eeprom': sum(a != b for a,b in zip(data[:0xe00], ref))}
    return {'size': len(data), 'sha256': hashlib.sha256(data).hexdigest(), 'macs': macs,
            'chip_id': '0x7915', 'bands': ['2.4 GHz 2x2', '5 GHz 2x2'],
            'wifi_conf_190_197': data[0x190:0x198].hex(' '), 'precal_flag_062': hex(data[0x62]),
            'reference_comparison': references,
            'rf_policy': 'Use original Factory bytes; no generic EEPROM fallback or Factory writes. '
                         'Reference similarity is not a PCB/FEM hardware measurement.'}


def firmware_check(path):
    data = path.read_bytes()
    assert 64 < len(data) <= 0xee0000, 'firmware overlaps Config/Storage'
    h = struct.unpack_from('>7I4B', data)
    assert h[0] == 0x27051956 and h[7:11] == (5,5,2,3)
    assert h[3] == len(data)-64
    header = bytearray(data[:64]); header[4:8] = bytes(4)
    assert zlib.crc32(header) == h[1], 'header CRC'
    assert zlib.crc32(data[64:]) == h[6], 'data CRC'
    assert data[36:59].split(b'\0')[0] == b'RE-CP-02', 'product ID'
    kernel_size = struct.unpack_from('>I', data, 60)[0]
    assert 64 < kernel_size < len(data)
    assert data[kernel_size:kernel_size+4] == b'hsqs', 'SquashFS boundary'
    kernel = lzma.LZMADecompressor(format=lzma.FORMAT_ALONE).decompress(data[64:kernel_size])
    assert h[4] == 0x80001000 and h[4] <= h[5] < h[4]+len(kernel)
    return {'size': len(data), 'sha256': hashlib.sha256(data).hexdigest(),
            'crc32': '%08x' % zlib.crc32(data), 'header_data_crc': 'PASS',
            'kernel_decompression': 'PASS', 'kernel_partition_size': hex(kernel_size),
            'load': hex(h[4]), 'entry': hex(h[5]), 'firmware_offset': '0x90000',
            'maximum_size': '0xee0000', 'hardware_validated': False}


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--factory', type=Path)
    ap.add_argument('--firmware', type=Path)
    ap.add_argument('--output', type=Path)
    args = ap.parse_args()
    firmware = firmware_check(args.firmware) if args.firmware else None
    kernel_size = int(firmware['kernel_partition_size'], 16) if firmware else 0x2b8070
    result = {'partitions': partition_check(kernel_size=kernel_size),
              'generic_nor_regression': partition_check(False, kernel_size)}
    if args.factory:
        result['factory'] = factory_check(args.factory)
    if firmware:
        result['firmware'] = firmware
    output = json.dumps(result, ensure_ascii=False, indent=2)+'\n'
    if args.output:
        args.output.write_text(output)
    print(output)
