"""Check Pocket APA's Wi-Fi face and exercise the live mock with SDL's dummy driver."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile


def pixels(path):
    header = b"P6\n480 480\n255\n"
    image = path.read_bytes()
    assert image.startswith(header) and len(image) == len(header) + 480 * 480 * 3, path
    return image[len(header):]


def color_at(image, x, y):
    offset = (480 * y + x) * 3
    return tuple(image[offset:offset + 3])


def strip(image):
    # Compare the footer's 0x111b20 fill at the display's native precision.
    # SDL expands RGB565 to RGB24 when it writes the host screenshot.
    red, green, blue = color_at(image, 190, 440)
    return (red >> 3, green >> 2, blue >> 3) == (2, 6, 4)


def main():
    binary, scenes = map(Path, sys.argv[1:])
    env = dict(os.environ, MUSE_SIM_BOARD="mosaico", SDL_VIDEODRIVER="dummy",
               POCKET_APA_SIM_PROVIDER="mock")
    env.pop("POCKET_APA_SIM_STOCK", None)
    ready = (scenes / "01-ready.txt").read_text()
    reply = (scenes / "04-reply.txt").read_text()

    with tempfile.TemporaryDirectory() as name:
        directory = Path(name)

        def render(scene, *, live=False, stock=False, provider="mock"):
            script, target = directory / "scenario.txt", directory / "image.ppm"
            script.write_text(scene)
            run_env = {**env, "POCKET_APA_LIVE_MOCK": str(int(live)), "POCKET_APA_SIM_PROVIDER": provider}
            if stock:
                run_env["POCKET_APA_SIM_STOCK"] = "1"
            subprocess.run([binary, "--headless", "--scenario", script, "--run-ms", "250",
                            "--screenshot", target], check=True, stdout=subprocess.DEVNULL, env=run_env)
            return pixels(target)

        for path in sorted(scenes.glob("[0-9][0-9]-*.txt")):
            image = pixels(path.with_suffix(".ppm"))
            original = render(path.read_text(), stock=True)
            assert strip(image) and not strip(original), (
                path.name, color_at(image, 190, 440), color_at(original, 190, 440))
            # The stock footer contains page dots and the live lower edge can
            # contain progress or transcript pixels. Every one must survive.
            for y in range(432, 480):
                for x in range(480):
                    before = color_at(original, x, y)
                    if before != (0, 0, 0):
                        assert color_at(image, x, y) == before, (path.name, x, y)

        for setting in ("paired=false", "page=settings", "link=confirm", "options=Yes|No", "image=336699"):
            image = render(f"{ready}{setting}\nadvance=1500\n")
            assert not strip(image), setting
        reading = reply + "speaker=false\nadvance=1200\n"
        assert not strip(render(reading)), "full reading page"
        muse_ready = render(ready, provider="muse")
        mock_ready = pixels(scenes / "01-ready.ppm")
        assert strip(muse_ready) and any(
            color_at(muse_ready, x, y) != color_at(mock_ready, x, y)
            for y in range(438, 461) for x in range(60, 210)
        ), "Muse call hint differs from the mock hold hint"
        call = ready + "call=true\nface=speaking\nadvance=1200\n"
        assert not strip(render(call, provider="muse")), "live call owns its caption area"

        # The same function receives scripted mode changes and Space-key edges.
        press = ready + "face=listening\nadvance=1000\n"
        release = press + "face=thinking\nadvance=1000\n"
        playback = render(release, live=True)
        assert strip(playback), "mock reply"
        assert color_at(playback, 50, 451) == color_at(pixels(scenes / "04-reply.ppm"), 50, 451)
        done = render(release + "advance=3000\n", live=True)
        assert strip(done), "mock returned to idle"
        assert color_at(done, 50, 451) == color_at(pixels(scenes / "01-ready.ppm"), 50, 451)
    print("Mosaico transcript, controls, protected views and live mock playback passed.")


if __name__ == "__main__":
    main()
