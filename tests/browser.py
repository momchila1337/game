"""Exercise the single-file Web build without a server or network access."""
import os
from pathlib import Path
from playwright.sync_api import sync_playwright

url = Path("build/CinderRun.html").resolve().as_uri()
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=os.environ.get("CHROME_BIN"))
    errors = []
    for touch in [False, True]:
        page = browser.new_page(has_touch=touch, viewport={
            "width": 390 if touch else 1100, "height": 760,
        })
        page.on("pageerror", lambda e: errors.append(str(e)))
        page.goto(url)
        page.wait_for_function("window.Module && Module._mode && Module._mode()===0")
        assert page.evaluate("document.body.scrollWidth<=innerWidth")
        if touch:
            page.locator("#screen").tap()
        else:
            page.keyboard.down("Space")
        page.wait_for_function("Module._mode()===1")
        page.wait_for_timeout(100)
        if not touch:
            page.keyboard.up("Space")
            page.keyboard.press("KeyX")
            page.keyboard.press("KeyP")
        else:
            page.locator("#pulse").tap()
            page.locator("#pause").tap()
        page.wait_for_function("Module._mode()===2")
        page.wait_for_timeout(100)
        page.locator("#pause").click()
        page.wait_for_function("Module._mode()===1")
        page.evaluate("window.dispatchEvent(new Event('blur'))")
        page.wait_for_function("Module._mode()===2")
        page.keyboard.press("Enter")
        page.wait_for_function("Module._mode()===1")
        assert page.evaluate("""() => {
            const rgba = document.querySelector('canvas').getContext('2d')
                .getImageData(0,0,384,216).data;
            return new Set(new Uint32Array(rgba.buffer)).size > 100;
        }""")
        assert not errors, errors
        print("Touch" if touch else "Keyboard", "start, pause, focus loss and render OK")
        page.close()
    browser.close()
