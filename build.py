"""Build with VS2022 x64 and the shared SDK produced by build-ffmpeg.sh.
Usage: py build.py <extracted-ffmpeg-root> <build-directory>
"""
import argparse
import os
import shutil
from pathlib import Path
import subprocess

src = Path(__file__).resolve().parent
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("ffmpeg", type=Path)
parser.add_argument("destination", type=Path)
args = parser.parse_args()
ff, build = args.ffmpeg.resolve(), args.destination.resolve()
license_file = ff.parent / "COPYING.LGPLv2.1"
if not license_file.is_file():
    license_file = ff / "LICENSE.txt"
if not license_file.is_file():
    parser.error("FFmpeg license missing. Use the flv-sdk directory built from source.")
plugin = build / "FLVBridge"
runtime = plugin / "(Runtime)"
runtime.mkdir(parents=True, exist_ok=True)
where = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/Installer/vswhere.exe"
vs = subprocess.check_output([where, "-latest", "-products", "*", "-requires",
                              "Microsoft.VisualStudio.Component.VC.Tools.x86.x64",
                              "-property", "installationPath"], text=True).strip()
setup = Path(vs) / "Common7/Tools/VsDevCmd.bat"
env = os.environ.copy()
settings = subprocess.check_output(
    f'cmd.exe /d /c call "{setup}" -no_logo -arch=x64 -host_arch=x64 >nul && set',
    text=True, errors="replace")
for line in settings.splitlines():
    name, sep, value = line.partition("=")
    if sep and name:
        env[name.upper()] = value

def run(tool, *args):
    program = shutil.which(tool, path=env["PATH"])
    if not program:
        raise FileNotFoundError(tool)
    subprocess.run([program,*args], cwd=build, env=env, check=True)

run("rc.exe", "/nologo", "/fo", "Importer.res", src / "Importer.rc")
options = ["/nologo", "/std:c++17", "/EHsc", "/O2", "/MT", "/utf-8", "/W4", "/LD"]
run("cl.exe", *options, src / "Importer.cpp", "Importer.res",
    "/link", "/OUT:" + str(plugin / "ImporterFLVBridge.prm"), "/IMPLIB:Importer.lib")
libs = ["avformat", "avcodec", "avutil", "swscale", "swresample"]

def import_library(name):
    for directory in ("lib", "bin"):
        path = ff / directory / (name + ".lib")
        if path.is_file():
            return path
    raise FileNotFoundError(f"Missing import library for {name} under {ff}")

run("cl.exe", *options, "/external:I" + str(ff / "include"), "/external:W0", src / "Engine.cpp",
    "/link", "/OUT:" + str(runtime / "FLVBridgeEngine.dll"), "/IMPLIB:Engine.lib",
    *[import_library(name) for name in libs])
for lib in libs:
    dll, = (ff / "bin").glob(lib+"-*.dll")
    shutil.copyfile(dll, runtime / dll.name)
shutil.copyfile(license_file, runtime / "FFmpeg-LICENSE.txt")
for name in ("LICENSE", "THIRD_PARTY.md"):
    shutil.copyfile(src / name, plugin / name)
