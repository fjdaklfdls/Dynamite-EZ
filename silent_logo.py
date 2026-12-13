"""Disable the startup movie audio in Dynamite iOS 1.0.2 (59). Python 3.8+."""
import argparse
import hashlib
import struct
import zipfile
from pathlib import Path

SOURCE = "2c2686dbc7b205298360bf71f8826168905b71f1c4c6c6cd81db0c142a92bd69"
BASE = "Payload/dynamite.app/Data/sharedassets0."
VIDEO, ASSET = BASE + "resource", BASE + "assets"
EXPECTED = {
    VIDEO: "15fca1c35511d53f0622a7a0b8e9b8b055ba6f24802110035c02d7304a3ac4df",
    ASSET: "a633c5847199910d3315a414b4ac3f41aad3d961ff4cf676e74005dee11bfb50",
}


def patch(src, dst):
    with src.open("rb") as f:
        if hashlib.sha256(f.read()).hexdigest() != SOURCE:
            raise ValueError("Expected the original Dynamite_filesharing.ipa (build 59).")
        f.seek(0)
        with zipfile.ZipFile(f) as original:
            # In this exact MP4 the second trak is audio. Mark it as unused
            # without shifting the video samples or changing their timestamps.
            movie = bytearray(original.read(VIDEO))
            movie[3824:3828] = b"free"

            # The logo is the final Unity object. Empty its three audio arrays,
            # then update the serialized object size and total file length.
            data = bytearray(original.read(ASSET))
            start = data.index(b"Assets/Resources/Video/logo.mp4") - 12
            entry = data.index(struct.pack("<QI", start - 4096, 166), 0, 4096)
            data[start + 88:start + 116] = bytes(12)
            struct.pack_into("<I", data, entry + 8, 150)
            struct.pack_into(">Q", data, 24, len(data))

            changes = {VIDEO: movie, ASSET: data}
            for name, content in changes.items():
                if hashlib.sha256(content).hexdigest() != EXPECTED[name]:
                    raise ValueError("Patch verification failed.")
            with dst.open("xb") as out:
                try:
                    with zipfile.ZipFile(out, "w") as patched:
                        for item in original.infolist():
                            name = item.filename
                            payload = changes[name] if name in changes else original.read(item)
                            patched.writestr(item, payload)
                    out.close()
                    with zipfile.ZipFile(dst) as check:
                        if check.testzip() is not None:
                            raise ValueError("Output CRC check failed.")
                except BaseException:
                    out.close()
                    dst.unlink()
                    raise


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("ipa", type=Path, help="Original IPA from the Game_executable release")
    args = cli.parse_args()
    output = args.ipa.with_name(args.ipa.stem + "-SilentLogo.ipa")
    try:
        patch(args.ipa, output)
    except (OSError, ValueError, zipfile.BadZipFile) as exc:
        cli.error(str(exc))
    print("Created", output)
    print("Re-sign before installing. Keep the original IPA and back up your data.")
