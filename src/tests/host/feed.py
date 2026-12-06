# Feed commands to the kacchiOS shell, waiting for the prompt between commands.
# Usage: python3 feed.py "cmd1" "cmd2" ...   ("@sleep 1.5" pauses)
import subprocess, sys, time, os, select
cmds = sys.argv[1:]
p = subprocess.Popen([os.path.join(os.path.dirname(os.path.abspath(__file__)), "build", "kacchi_host")], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
buf = b""
def wait_prompt(timeout=60):
    global buf
    end = time.time() + timeout
    while time.time() < end:
        r,_,_ = select.select([p.stdout],[],[],0.2)
        if r:
            d = os.read(p.stdout.fileno(), 4096)
            if not d: return False
            buf += d; sys.stdout.write(d.decode(errors="replace")); sys.stdout.flush()
            if b"kacchiOS>" in buf: buf=b""; time.sleep(0.05); return True
    print("\n[feed] TIMEOUT waiting for prompt"); return False
ok = wait_prompt()
for c in cmds:
    if c.startswith("@sleep"):
        time.sleep(float(c.split()[1])); continue
    p.stdin.write((c+"\r").encode()); p.stdin.flush()
    if not wait_prompt(): break
time.sleep(0.5)
p.kill()
try:
    rest = p.stdout.read()
    sys.stdout.write(rest.decode(errors="replace"))
except Exception: pass
