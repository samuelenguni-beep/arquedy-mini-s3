"""Run offline C++17 tests with MSVC or g++ without reading Private.h."""
import shutil
import subprocess
import tempfile
from pathlib import Path

here = Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as tmp:
    work = Path(tmp)
    for f in (here.parent / "ArquedyMini").glob("*.h"):
        if f.name != "Private.h":
            shutil.copy(f, work)
    cfg = work / "Config.h"
    src = cfg.read_text(encoding="utf-8")
    for feature in ("BLE", "WEB", "LED"):
        src = src.replace("ARQ_" + feature + " 1", "ARQ_" + feature + " 0")
    cfg.write_text(src, encoding="utf-8")
    for f in here.iterdir():
        if f.suffix in (".h", ".cpp"):
            shutil.copy(f, work)
    portal = (work / "Portal.h").read_text(encoding="utf-8")
    net = work / "net.cpp"
    source = net.read_text(encoding="utf-8")
    source = source.replace("// PORTAL_GLOBALS", portal[portal.index("WebServer http"):portal.index("unsigned failures")])
    source = source.replace("// PORTAL_TICK", portal[portal.index("void networkTick"):portal.index("void panelAction")])
    net.write_text(source, encoding="utf-8")
    phone = (work / "Phone.h").read_text(encoding="utf-8")
    radio = work / "radio.cpp"
    source = radio.read_text(encoding="utf-8")
    source = source.replace("// PHONE_EVENTS", phone[phone.index("static std::atomic<bool> inMenu"):phone.index("inline bool protecting")])
    source = source.replace("// PHONE_ADVERTISE", phone[phone.index("inline bool announce()"):phone.index("static NimBLECharacteristic *media")])
    radio.write_text(source, encoding="utf-8")
    online = (work / "Online.h").read_text(encoding="utf-8")
    https = work / "https.cpp"
    source = https.read_text(encoding="utf-8")
    source = source.replace("// ONLINE_REPORT", online[online.index("struct Report {"):online.index("Report pendingReport")])
    source = source.replace("// ONLINE_ERROR", online[online.index("struct OpenError {"):online.index("#if ESP_IDF_VERSION")])
    https.write_text(source, encoding="utf-8")
    sync = work / "AgendaSync.h"
    source = sync.read_text(encoding="utf-8")
    sync.write_text(source[:source.index("bool exchange()")] + source[source.index("void accept("):], encoding="utf-8")
    shutil.copy(work / "MockBoard.h", work / "BoardS3.h")
    for name in ("https", "radio", "power", "check", "net", "feeds", "touch", "agenda", "surface", "sync", "persona"):
        if shutil.which("cl"):
            cmd = ["cl", "/nologo", "/EHsc", "/std:c++17", "/I.", name + ".cpp"]
        else:
            cmd = ["g++", "-std=c++17", "-I.", name + ".cpp", "-o", name + ".exe"]
        subprocess.run(cmd, cwd=work, check=True)
        subprocess.run([str(work / (name + ".exe"))], cwd=work, check=True)
