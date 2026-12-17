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

# Window managers can report the origin of the frame or the client area.
# Count the large amber start button across the screen instead of sampling
# one pixel relative to a potentially offset window title bar.
def wait_for_button(expected):
    for attempt in range(50):
        image = ImageGrab.grab(xdisplay=os.environ['DISPLAY']).convert('RGB')
        colors = image.getcolors(maxcolors=image.width * image.height)
        amber = sum(count for count, (r, g, b) in colors
                    if r > 240 and 167 <= g <= 191 and 60 <= b <= 86)
        if attempt % 10 == 0:
            print('Screen', image.size, 'amber pixels', amber, flush=True)
        if (amber > 6000) == expected:
            return
        time.sleep(.1)
    raise RuntimeError('Title screen check failed, expected button: ' + str(expected))

wait_for_button(True)
subprocess.run(['xdotool', 'windowfocus', window, 'key', '--delay', '120', 'space'], check=True)
wait_for_button(False)
print('Space switched the game from title screen to flight')
PY
kill -0 "$pid"
