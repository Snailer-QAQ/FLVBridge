"""Exercise the Windows importer entry point with generated media only.

Usage: py smoke_test.py path/to/FLVBridge/ImporterFLVBridge.prm
Requires a full FFmpeg CLI with libx264, libx265, libmp3lame and Enhanced FLV.
"""
from concurrent.futures import ThreadPoolExecutor
import ctypes as ct
from fractions import Fraction
import hashlib
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import zlib


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def fixture(path, fps, frames, codec, audio, channels, options, size):
    args = ["ffmpeg", "-v", "error", "-nostdin", "-f", "lavfi", "-i",
            f"testsrc2=size={size}:rate={fps}"]
    if audio:
        args.extend(["-f", "lavfi", "-i", "sine=frequency=545:sample_rate=44100",
                     "-c:a", audio, "-ac", str(channels)])
    duration = float(frames / Fraction(fps))
    args.extend(["-t", str(duration), "-c:v", codec, "-g", "45", "-threads", "3",
                 *options, "-f", "flv", str(path)])
    subprocess.run(args, check=True)


def exercise(entry, path, frames, channels, size):
    width, height = map(int, size.split("x"))
    filename = ct.create_unicode_buffer(str(path))
    op = ct.create_string_buffer(128)
    struct.pack_into("<Q", op, 12, ct.addressof(filename))
    handle = ct.c_void_p()
    info = ct.create_string_buffer(6000)
    host = ct.create_string_buffer(64)  # No suites. Request legacy BGRA output.
    original = hashlib.sha256(path.read_bytes()).digest()

    def call(selector, a, b):
        code = entry(selector, host, a, b)
        require(code == 0, f"{path.name} selector {selector} returned {code}")

    if frames == 0:
        require(entry(39, host, ct.byref(handle), op) == 2, "Invalid file accepted")
        return

    call(39, ct.byref(handle), op)
    token = handle.value
    try:
        call(37, op, info)
        call(81, op, info)
        require(struct.unpack_from("<ii", info, 2) == (width, height), "Dimensions")
        scale, step, count, nch = struct.unpack_from("<4i", info, 162)
        require((count, nch) == (frames, channels), f"Unexpected length/channels {count}, {nch}")
        require(struct.unpack_from("<Q", info, 198)[0] == token, "Private handle")
        frame = ct.create_string_buffer(width * height * 4)

        def image(index):
            request = ct.create_string_buffer(256)
            struct.pack_into("<ii", request, 4, width, height)
            struct.pack_into("<iQii", request, 44, width * 4, ct.addressof(frame),
                             len(frame), 0x61726762)
            struct.pack_into("<iiiiiQ", request, 72, scale, step, 0, count, index, token)
            call(5, handle, request)
            return zlib.crc32(frame)

        def video_test():
            last = image(count - 5)
            hashes = [image(i) for i in range(count)]
            require(last == hashes[count - 5], "Cold seek")
            require(len(set(hashes)) > 0.85 * count, "Repeated output")
            for index in [0, count // 2, 8, count - 20, 42, count - 1, 0]:
                require(hashes[index] == image(index), f"Incorrect seek at {index}")

        def audio_test():
            if not channels:
                return
            block = 4096
            planes = [(ct.c_float * block)() for _ in range(channels)]
            pointers = (ct.c_void_p * channels)(*(ct.addressof(p) for p in planes))
            samples = struct.unpack_from("<q", info, 186)[0]

            def read(position, selector=25):
                request = ct.create_string_buffer(64)
                struct.pack_into("<qIQQ", request, 0, position, block,
                                 ct.addressof(pointers), token)
                call(selector, handle, request)
                for channel in planes:
                    require(0.01 < max(map(abs, channel)) < 1, f"Audio at {position}")
                return list(planes[0])

            def compare(a, b):
                require(max(abs(x - y) for x, y in zip(a, b)) < 0.002, "Audio seek")

            first = read(44100)
            read(samples - 44100)
            compare(first, read(44100))
            call(29, handle, None)
            compare(read(0, 30), read(0))
            compare(read(0, 30), read(block))

        with ThreadPoolExecutor(max_workers=2) as pool:
            video = pool.submit(video_test)
            audio = pool.submit(audio_test)
            video.result()
            audio.result()
        call(8, ct.byref(handle), token)
        call(39, ct.byref(handle), op)
        require(handle.value == token, "Reopen")
        image(3)
    finally:
        call(9, ct.byref(handle), token)
    require(original == hashlib.sha256(path.read_bytes()).digest(), "Source file changed")


def main():
    module = ct.CDLL(str(Path(sys.argv[1]).resolve()))
    entry = module.xImportEntry
    entry.argtypes = [ct.c_int, ct.c_void_p, ct.c_void_p, ct.c_void_p]
    entry.restype = ct.c_int
    caps = ct.create_string_buffer(256)
    require(entry(0, None, caps, None) == 400, "Importer init")
    try:
        fmt = ct.create_string_buffer(1024)
        require(entry(14, None, None, fmt) == 0 and fmt[300:305] == b"flv\0\0", "FLV registration")
        fast = ["-preset", "veryfast"]
        cases = [
            ("中文 录制.FLV", "30000/1001", 360, "libx264", "aac", 2, fast),
            ("hd.flv", "30", 180, "libx264", "aac", 2, fast),
            ("hevc.flv", "24", 216, "libx265", "aac", 1,
             ["-preset", "ultrafast", "-x265-params", "pools=2:log-level=error"]),
            ("legacy.flv", "25", 200, "flv1", "libmp3lame", 2, []),
            ("silent.flv", "30", 210, "libx264", None, 0,
             ["-preset", "ultrafast", "-flvflags", "no_duration_filesize"]),
            ("long.flv", "10", 1960, "libx264", "aac", 2,
             ["-preset", "ultrafast", "-flvflags", "add_keyframe_index"]),
            ("live.flv", "60", 600, "libx264", "aac", 2, fast + ["-flvflags", "no_metadata"]),
        ]
        with tempfile.TemporaryDirectory() as folder:
            bad = Path(folder) / "invalid.flv"
            bad.write_bytes(b"not an FLV")
            exercise(entry, bad, 0, 0, "0x0")
            print("PASS invalid file rejection")
            for name, fps, frames, codec, audio, channels, options in cases:
                size = "1920x1080" if name == "hd.flv" else "320x180"
                path = Path(folder) / name
                fixture(path, fps, frames, codec, audio, channels, options, size)
                exercise(entry, path, frames, channels, size)
                print("PASS", name, flush=True)
    finally:
        entry(1, None, None, None)


if __name__ == "__main__":
    main()
