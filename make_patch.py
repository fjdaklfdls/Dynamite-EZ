"""Generate an offline browser patch from a verified base and local EZ build.

The archive layout is fixed by the exact source hash. Untouched local ZIP records
come from the player's IPA. Only the five changed members need decompression.
No JavaScript ZIP parser, compression dependency or network request is needed.
"""
import argparse
import base64
import copy
import hashlib
import io
import json
import os
import plistlib
import struct
import zipfile
from pathlib import Path

from silent_logo import SOURCE, VIDEO, ASSET, EXPECTED
from score_policy import protect_scores

here = Path(__file__).resolve().parent
app = "Payload/dynamite.app/"
plugin = app + "Frameworks/ChartLab.dylib"
unity = app + "Frameworks/UnityFramework.framework/UnityFramework"
exe = app + "dynamite"
info = app + "Info.plist"
changes = {unity, exe, info, VIDEO, ASSET}

def sha(data):
    return hashlib.sha256(data).hexdigest()

def encode(data):
    return base64.b64encode(data).decode("ascii")

def delta(name, old, new):
    # Offsets in these small edits are relative to the original decompressed file.
    if name == info:
        before, after = plistlib.loads(old), plistlib.loads(new)
        before.update(CADisableMinimumFrameDuration=True, CADisableMinimumFrameDurationOnPhone=True,
                      CFBundleDisplayName="Dynamite EZ", CFBundleName="Dynamite EZ",
                      CFBundleIdentifier="com.tunergames.dynamite.practice",
                      MinimumOSVersion="14.0", UIFileSharingEnabled=True)
        assert before == after and len(new) < 8192
        return [[0, len(old), encode(new)]]
    if name in EXPECTED:
        assert sha(new) == EXPECTED[name]
    if name == unity:
        assert protect_scores(old) == new
    if name == exe:
        assert len(new) == len(old) and b"@rpath/ChartLab.dylib\0" in new
    # Only the logo object shrinks. End its replacement before the suffix.
    if name == ASSET:
        p = old.index(b"Assets/Resources/Video/logo.mp4") - 12 + 88
        assert new[p+12:] == old[p+28:] and new[p:p+12] == bytes(12)
        edits = [[p, 28, encode(bytes(12))]]
        old, new = old[:p], new[:p]
    else:
        edits = []
    assert len(old) == len(new)
    # Skip identical blocks without constructing a full binary diff.
    ranges = []
    for pos in range(0, len(old), 4096):
        if old[pos:pos+4096] == new[pos:pos+4096]:
            continue
        for i in range(pos, min(len(old), pos+4096)):
            if old[i] == new[i]:
                continue
            if ranges and ranges[-1][1] == i:
                ranges[-1][1] = i+1
            else:
                ranges.append([i, i+1])
    assert sum(b-a for a, b in ranges) < 1024
    return [[a, b-a, encode(new[a:b])] for a, b in ranges] + edits

def manifest(source, built):
    if sha(source) != SOURCE:
        raise ValueError("Expected Dynamite_filesharing.ipa, build 59")
    instructions = []
    output = io.BytesIO()
    with zipfile.ZipFile(io.BytesIO(source)) as base, zipfile.ZipFile(built) as ez, \
            zipfile.ZipFile(output, "w") as dst:
        assert base.namelist() + [plugin] == ez.namelist()
        assert len(base.namelist()) == len(set(base.namelist()))
        assert not ez.testzip() and not base.testzip()
        for f in base.infolist():
            offset = f.header_offset
            header_len = 30 + sum(struct.unpack_from("<HH", source, offset+26))
            assert not f.flag_bits
            if f.filename not in changes:
                assert (f.CRC, f.file_size) == (ez.getinfo(f.filename).CRC, ez.getinfo(f.filename).file_size)
                size = header_len + f.compress_size
                target = copy.copy(f)
                target.header_offset = output.tell()
                output.write(source[offset:offset+size])
                dst.start_dir = output.tell()
                dst.filelist.append(target)
                dst.NameToInfo[target.filename] = target
                instructions.append([offset, size])
            else:
                assert f.compress_type == 8
                old = base.read(f)
                new = ez.read(f.filename)
                start = output.tell()
                dst.writestr(copy.copy(f), new, compress_type=zipfile.ZIP_STORED)
                h = output.getvalue()[start:output.tell()-len(new)]
                assert 30 <= len(h) <= 1024
                instructions.append([offset+header_len, f.compress_size, encode(h), delta(f.filename, old, new)])
        tail = output.tell()
        code = ez.read(plugin)
        assert code == (here / "ChartLab.dylib").read_bytes()
        assert not any(s in code for s in (b"RPScreenRecorder", b"testPulse:", b"LabQA-", b"EZTake-"))
        item = zipfile.ZipInfo(plugin, (2026, 1, 1, 0, 0, 0))
        item.create_system = 3
        item.external_attr = 0o100755 << 16
        dst.writestr(item, code, compress_type=zipfile.ZIP_DEFLATED)
    result = output.getvalue()
    appendix = result[tail:]
    assert len(appendix) < len(code) + 65536
    with zipfile.ZipFile(output) as patched, zipfile.ZipFile(built) as ez:
        assert patched.namelist() == ez.namelist() and not patched.testzip()
        for path in ez.namelist():
            assert patched.read(path) == ez.read(path), path
    return dict(source=SOURCE, length=len(source), target=sha(result), resultSize=len(result),
                records=instructions, tail=encode(appendix))

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="Unmodified Dynamite_filesharing.ipa")
    parser.add_argument("destination", type=Path, help="Output folder for the offline HTML")
    args = parser.parse_args()
    if not __debug__:
        raise RuntimeError("Run with assertions enabled")
    plan = manifest(args.source.read_bytes(), here / "build.ipa")
    args.destination.mkdir(exist_ok=True, parents=True)
    template = (here / "patcher.html").read_text("utf8")
    assert template.count("/*PATCH_DATA*/null") == 1
    page = template.replace("/*PATCH_DATA*/null", json.dumps(plan, separators=(",", ":")))
    out = args.destination / "Dynamite-EZ.html"
    out.write_text(page, encoding="utf-8", newline="\n")
    print("Offline HTML", sha(out.read_bytes()))
    print("Player IPA", plan["target"], plan["resultSize"], "bytes")

if __name__ == "__main__":
    main()
