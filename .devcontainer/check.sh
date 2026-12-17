#!/usr/bin/env bash
# Check the browser endpoint, launch the actual game, then interact via X11.
set -euo pipefail
cd "$(dirname "$0")/.."
make
curl -fsS --retry 12 --retry-delay 2 --retry-connrefused \
    --max-time 8 http://127.0.0.1:6080/vnc.html -o /tmp/cinder-vnc.html
grep -qi 'novnc' /tmp/cinder-vnc.html
echo "noVNC client available on port 6080"

./build/cinder &
pid=$!
trap 'kill "$pid" 2>/dev/null || true' EXIT
window=$(timeout 20 xdotool search --sync --onlyvisible --name '^Cinder Run' | head -n 1)
timeout 10 xdotool windowfocus --sync "$window"
export CINDER_WINDOW="$window"
/usr/bin/python3 - <<'PY'
import os
import subprocess
import time
from PIL import ImageGrab

window = os.environ['CINDER_WINDOW']
print('Visible SDL window', window, 'on display', os.environ['DISPLAY'])

# The play button is amber at (50,150) on the 384 x 216 title screen.
def button_visible():
    geometry = subprocess.check_output(['xdotool', 'getwindowgeometry', '--shell', window], text=True)
    bounds = dict(line.split('=', 1) for line in geometry.splitlines())
    x, y, w, h = (int(bounds[k]) for k in ('X', 'Y', 'WIDTH', 'HEIGHT'))
    image = ImageGrab.grab(xdisplay=os.environ['DISPLAY'])
    r,g,b = image.getpixel((x + 50*w//384, y + 146*h//216))[:3]
    return r > 210 and 125 < g < 215 and b < 140

def wait_for_button(expected):
    for _ in range(50):
        if button_visible() == expected:
            return
        time.sleep(.1)
    raise RuntimeError('Unexpected title screen state')

wait_for_button(True)
subprocess.run(['xdotool', 'key', '--delay', '120', 'space'], check=True)
wait_for_button(False)
print('Space switched the game from title screen to flight')
PY
kill -0 "$pid"
