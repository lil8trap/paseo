"""Build a portable, network-independent viewer from C++20 and the WebGL shell."""
from pathlib import Path
import os
import subprocess
import base64

root = Path(__file__).resolve().parent.parent
os.chdir(root)
out = Path("build/web")
out.mkdir(exist_ok=True, parents=True)
zig = os.environ.get("ZIG", "zig")
common = ["-target", "wasm32-wasi", "-O3"]
objs = []
for source in ["avatars", "plaza", "bridge"]:
    obj = str(out / (source + ".o"))
    subprocess.run([zig, "c++", *common, "-std=c++20", "-fno-exceptions", "-fno-rtti",
                    "-c", f"src/{source}.cpp", "-o", obj], check=True)
    objs.append(obj)
wasm = out / "paseo.wasm"
subprocess.run([zig, "cc", *common, "-mexec-model=reactor", "-Wl,--strip-all",
                *objs, "-o", str(wasm)], check=True)
def data(p):
    return base64.b64encode(Path(p).read_bytes()).decode("ascii")
page = Path("viewer/index.html").read_text()
for part in ["style.css","mesh.js","renderer.js","player.js"]:
    page = page.replace("/*" + part + "*/", Path("viewer",part).read_text())
page = page.replace("{{BINARY}}", data(wasm)).replace("{{FONT}}",data("viewer/dm-sans.woff2"))
page = page.replace("{{LICENSE}}",Path("viewer/DM-Sans-OFL.txt").read_text())
Path("Paseo.html").write_text(page)
print(f"Wrote Paseo.html ({len(page)//1024} KiB)")
