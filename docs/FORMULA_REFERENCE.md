# Complete V2 Mathematical Reference

Pinhole projection for camera-relative P' and positive depth d=-P'_z:
\[
x=f_{px}P'_x/d,\ y=f_{px}P'_y/d,\quad
f_{px}=(H/2)/\tan(FOV_y/2)
\]
Translation-only:
\[
\Delta x=-f_{px}\Delta C_x/d,\quad\Delta y=-f_{px}\Delta C_y/d
\]
Independent axis factors:
\[
p_x=d_{ref}/d_x,\quad p_y=d_{ref}/d_y,\quad
o=(-p_xc_x,-p_yc_y)
\]
Seven planes: L0 (0,0), L1 (.05,.02), L2 (.12,.04), L3 (.25,.08),
L4 (.45,.15), L5 (1,1), L6 (1.45,1.30).
Logarithmic artistic depth map:
\[
p_{log}(d)=1/[1+k\ln(1+d/d_{ref})]
\]
Normalized log remap:
\[
p_{log,n}(p)=\ln(1+\kappa p)/\ln(1+\kappa)
\]
Positive periodic wrap:
\[
W(o,T)=o-T\lfloor o/T\rfloor,\quad 0\le W<T
\]
Pixel snap: \(o_s=round(qo)/q\).
Beer-Lambert relative haze:
\[
k=1-e^{-\rho(1/p-1)},\quad
g(v)=e^{-((v-y_h)/s)^2},\quad k_{eff}=clamp(kga,0,1)
\]
sRGB decoding threshold .04045; encoding threshold .0031308. Blend only
in linear light. Depth field:
\[
p(u,v)=p_{far}+(p_{near}-p_{far})D(u,v)
\]
Volumetric slices:
\[
t_i=i/(N-1),\ p_i=p[1+(t_i-\tfrac12)s],\
w_i=max(.05,1-2|t_i-.5|),\ \hat w_i=w_i/\sum_jw_j
\]
POM marches UV by ray/N and depth by 1/N until z >= 1-H(uv).
Camera smoother: \(c_{n+1}=c_n+(c_t-c_n)(1-\lambda)\).
Update cadence: update iff frame mod interval = 0.

## L6 coordinate contract
480×270 virtual sprite space; p_x=1.45,p_y=1.30; tile 2048×270 or
3072×270 (default); repeat X and anchor Y; pixel_snap enabled; atmosphere
and ground fog disabled. At 96 px/s camera speed, wraps are 14.7s and 22.1s.

## Scroll direction (correction to the source notes)
With `offset = -p*camera`, content at layer coordinate u is drawn at screen
`u + offset`, so a sampler must read `u = W(screen - offset, T)`. Sampling
`screen + offset` (as in the source shader) scrolls layers *with* the camera.

## Wrap precision (correction)
Wrap each layer by its own tile period in double precision. A shared pre-wrap
at 1,000,000 is not seamless for 1024 or 3072 px tiles.

## Physical haze and lens terms
\[ L=L_{obj}e^{-\sigma d}+L_{in}(1-e^{-\sigma d}) \]
\[ CoC=A|p-p_f|/p,\quad blur=\min(|p\,v\,s|,b_{max}) \]
\[ vig=1-a\,smoothstep(0.6r,r,\lVert uv-0.5\rVert) \]

## Where each formula runs
| Formula | Used by |
|---|---|
| offset, wrap, pixel snap | 2D renderer, Godot shader |
| p-based haze, horizon envelope | 2D mountains, Godot shader |
| Beer-Lambert, focal length | 3D renderer |
| sRGB / linear, vignette | both renderers, shader |
| log depth | chatbot `logscale` |
| depth map, POM, volumetric weights, smoothing, update gate, CoC, motion blur | library API and tests only |
