"""ブラウザから StackChan に入れるページ一式を作る。 python3 tools/make_installer.py 出力先 [ビルドしたフォルダ]

先に pio run でビルドしておく。web/ のページと、書き込む4つのファイル、小道具の PDF を1か所に集める。
手元で試すときは、出力先で python3 -m http.server 8000 を実行し、Chrome で http://localhost:8000 を開く。
"""
import json
import shutil
import subprocess
import sys
from datetime import date
from pathlib import Path

ROOT = Path(__file__).parent.parent
out = Path(sys.argv[1])
build = Path(sys.argv[2]) if len(sys.argv) > 2 else ROOT / ".pio/build/stackchan"
boot = Path.home() / ".platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin"

if out.exists() and any(out.iterdir()):
    sys.exit(f"{out} は空ではありません。空のフォルダか、新しい名前を指定してください")
shutil.copytree(ROOT / "web", out, dirs_exist_ok=True)
(out / "firmware").mkdir()
for f in (build / "bootloader.bin", build / "partitions.bin", boot, build / "firmware.bin"):
    shutil.copy(f, out / "firmware" / f.name)
(out / "props").mkdir()
for f in sorted((ROOT / "props").glob("*.pdf")):
    shutil.copy(f, out / "props" / f.name)
# 書き込むファイルに入っているものの著作権表示
notices = [("The Mansion's Will", ROOT / "LICENSE"), ("esptool-js (this page)", ROOT / "web/esptool-LICENSE.txt")]
libs = build.parent.parent / "libdeps/stackchan"
notices += [(f.parent.name, f) for f in sorted(libs.glob("*/LICENSE*")) if "@" not in f.parent.name]
notices += [("efont", libs / "M5GFX/src/lgfx/Fonts/efont/COPYRIGHT.txt")]
text = ["Source code and full credits: https://github.com/shibuta008-tech/stackchan-mansion",
        "Lullaby: Made with ElevenMusic (not MIT; see the README for its terms)",
        "Arduino core for ESP32 (LGPL-2.1): https://github.com/espressif/arduino-esp32"]
text += [f"{'=' * 70}\n{name}\n{'=' * 70}\n{f.read_text(encoding='utf-8', errors='replace').strip()}" for name, f in notices]
(out / "licenses.txt").write_text("\n\n".join(text) + "\n", encoding="utf-8")
(out / "esptool-LICENSE.txt").unlink()
(out / ".nojekyll").touch()  # GitHub Pages に、ファイルをそのまま配らせる

# 1つにつないだ見本（firmware.factory.bin）と、場所も中身も合っているか
whole = (build / "firmware.factory.bin").read_bytes()
for name, at in (("bootloader.bin", 0), ("partitions.bin", 0x8000), ("boot_app0.bin", 0xE000), ("firmware.bin", 0x10000)):
    part = (out / "firmware" / name).read_bytes()
    if whole[at:at + len(part)] != part:
        sys.exit(f"{name} が見本と合いません")
    if f'"firmware/{name}", address: {at:#x} ' not in (out / "install.js").read_text(encoding="utf-8"):
        sys.exit(f"{name} の場所が install.js と合いません")

# 配るものに、ビルドした人のフォルダ名（ユーザー名を含む）が残っていないか
for f in out.rglob("*"):
    if f.is_file() and str(Path.home()).encode() in f.read_bytes():
        sys.exit(f"{f} に {Path.home()} が入っています。platformio.ini の build_flags を確かめてください")

commit = subprocess.run(["git", "rev-parse", "--short", "HEAD"], cwd=ROOT, capture_output=True, text=True).stdout.strip()
(out / "firmware/version.json").write_text(json.dumps({"date": date.today().isoformat(), "commit": commit}))
size = sum(f.stat().st_size for f in out.rglob("*") if f.is_file())
print(f"{out}  {size / 1e6:.1f}MB  {commit}")
