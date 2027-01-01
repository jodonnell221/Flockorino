import base64, io, json, os, pathlib, socket, subprocess, time
import psutil, pyautogui

pyautogui.FAILSAFE = False
data = pathlib.Path(os.environ["APPDATA"]) / "Flockorino"
(data / "Settings").mkdir(parents=True)
(data / "Settings/window-layout.json").write_text(json.dumps({"windows": [{
    "type": "main", "x": 0, "y": 0, "width": 1000, "height": 700, "tabs": [{
        "selected": True, "splits2": {"type": "split", "data": {
            "type": "twitch", "name": "adapt"}}}]}]}))

def shot(name):
    image = pyautogui.screenshot()
    buffer = io.BytesIO()
    image.convert("RGB").save(buffer, "JPEG", quality=70)
    text = base64.b64encode(buffer.getvalue()).decode()
    for i in range(0, len(text), 4000):
        print(f"SHOT {name} {text[i:i + 4000]}")
    return image.convert("RGB")

def arrows(image):
    """Centres of the collapsed arrows, which are drawn in the link colour."""
    px = image.load()
    todo = {(x, y) for x in range(image.width) for y in range(90, image.height)
            if all(abs(a - b) < 8 for a, b in zip(px[x, y], (242, 156, 65)))}
    found = []
    while todo:
        stack, blob = [todo.pop()], []
        while stack:
            x, y = stack.pop()
            blob.append((x, y))
            for n in ((x+1, y), (x-1, y), (x, y+1), (x, y-1)):
                if n in todo:
                    todo.remove(n)
                    stack.append(n)
        w = max(x for x, _ in blob) - min(x for x, _ in blob) + 1
        h = max(y for _, y in blob) - min(y for _, y in blob) + 1
        if 4 <= w <= 14 and 6 <= h <= 16 and h > w and len(blob) > 20:
            found.append((sum(x for x, _ in blob) // len(blob), sum(y for _, y in blob) // len(blob)))
    return sorted(found, key=lambda p: p[1])

app = subprocess.Popen([r"C:\check\app\Chatterino2\Flockorino.exe"])
remote, children = set(), set()
def watch(seconds):
    for _ in range(seconds * 4):
        try:
            p = psutil.Process(app.pid)
            for q in [p, *p.children(recursive=True)]:
                if q.pid != app.pid: children.add(q.name())
                for c in q.net_connections():
                    if c.raddr: remote.add((c.raddr.ip, c.raddr.port))
        except psutil.Error: pass
        time.sleep(0.25)

watch(40)
image = shot("start")
found = arrows(image)
print("ARROWS", found)
if found:
    pyautogui.click(*found[-1]); watch(15); shot("open")
print("ALIVE", app.poll() is None, "exit", app.poll())
print("CHILDREN", sorted(children))
dns = subprocess.run(["powershell", "-c", "Get-DnsClientCache | ForEach-Object { $_.Entry + ' ' + $_.Data }"],
                     capture_output=True, text=True).stdout
names = {}
for line in dns.splitlines():
    parts = line.split()
    if len(parts) == 2: names.setdefault(parts[1], set()).add(parts[0])
for ip, port in sorted(remote): print("REMOTE", ip, port, sorted(names.get(ip, [])))
for entry in sorted({l.split()[0] for l in dns.splitlines() if l.split()}): print("DNS", entry)
run = subprocess.run(["reg", "query", r"HKCU\Software\Microsoft\Windows\CurrentVersion\Run"], capture_output=True, text=True)
print("AUTOSTART", run.stdout)
app.terminate()
