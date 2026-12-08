# ParallaxForge V2

Offline C++23 chatbot that paints parallax backgrounds in 2D (seven planes) and
3D (ray-marched). No network, no third-party libraries, no model weights.

![Sunset, 2D](gallery/sunset.png)

| 3D | Night |
|---|---|
| ![3D](gallery/sunset3d.png) | ![Night](gallery/night.png) |

## Run
```bash
./scripts/offline.sh            # Linux/macOS: build, test, chat
./scripts/offline.sh gallery    # render every mood
```
Windows: `powershell -ExecutionPolicy Bypass -File scripts\build.ps1`

## Chat
```
> stormy night without the knight
> render storm.png
> another variation
> render3d valley.png
> camera 120 0
> model math
> formulas
```
The chatbot matches keywords. It is not a language model, so it understands
moods (sunset, dawn, night, winter, storm), castle/ruins, knight, and
"new/another" for fresh terrain.

## Command line
```bash
./build/pf-chat --mood winter --size 3840x2160 --render winter.png
./build/pf-chat --animate frames --frames 90 --size 960x540
ffmpeg -framerate 30 -i frames/frame_%04d.png -pix_fmt yuv420p pan.mp4
```

## Layout
`src/` engine and chatbot · `godot/` canvas shader and controller (not yet run
in Godot) · `docs/FORMULA_REFERENCE.md` math, including two corrections ·
`prompts/` build prompt.

PNG output is uncompressed, so files are large. MIT license.
