# ParallaxForge V2 Master Build Prompt

Build an offline C++23 chatbot that renders dramatic 2D and 3D parallax
backgrounds with no network, no third-party libraries and no model weights.
docs/FORMULA_REFERENCE.md is the source of truth for the math.

## Art direction
Golden-hour fantasy valley: ruined citadel on a crag, waterfalls, snow peaks,
layered mist, a river that mirrors the sky, a caped knight on a promontory,
framed by an old oak, a broken arch and a brazier.
Moods: sunset, dawn, night, winter, storm.

## Seven planes (480x270 virtual space), p_x/p_y
L0 sky (0,0) · L1 clouds (.05,.02) · L2 far peaks (.12,.04) · L3 ridges (.25,.08)
L4 citadel (.45,.15) · L5 gameplay (1,1) · L6 frame (1.45,1.30), no haze.

## Rules
- Sample at W(screen - offset, T); every layer tiles horizontally.
- Blend in linear light; supersample 2D.
- 3D: ray-march real geometry so parallax comes from perspective.
- Deterministic for a given seed. Test scroll direction and determinism.
- Chat is rule-based; never describe it as a neural model.
