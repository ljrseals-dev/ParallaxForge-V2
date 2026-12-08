shader_type canvas_item;
// One material per layer on a full-screen ColorRect/Sprite2D; set texture_repeat = Enabled.
uniform vec2 camera_position_px;
uniform float parallax_factor : hint_range(0.0, 2.0) = 0.5;
uniform vec2 tile_size_px = vec2(1024.0, 512.0);
uniform vec2 drift_px_per_sec = vec2(0.0);
uniform bool pixel_snap = false;
uniform float atmos_density : hint_range(0.0, 5.0) = 1.0;
uniform float atmos_strength : hint_range(0.0, 1.0) = 1.0;
uniform float atmos_horizon : hint_range(0.0, 1.0) = 0.55;
uniform float atmos_falloff : hint_range(0.02, 1.0) = 0.35;
uniform vec3 atmos_color : source_color = vec3(0.62, 0.72, 0.92);
uniform float ground_fog_strength : hint_range(0.0, 1.0) = 0.0;
uniform float ground_fog_level : hint_range(0.0, 1.0) = 0.7;
uniform vec3 ground_fog_color : source_color = vec3(0.85, 0.88, 0.92);
uniform float vignette_strength : hint_range(0.0, 1.0) = 0.0;
uniform float vignette_radius : hint_range(0.1, 1.5) = 0.8;

vec3 to_linear(vec3 c) { return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(vec3(0.04045), c)); }
vec3 to_srgb(vec3 c) { return mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, step(vec3(0.0031308), c)); }

void fragment() {
	vec2 offset = -parallax_factor * camera_position_px + drift_px_per_sec * TIME;
	if (pixel_snap) offset = floor(offset);
	// MINUS offset: content must move by +offset on screen (opposite to the camera).
	vec2 tile_uv = mod(FRAGCOORD.xy - offset, tile_size_px) / tile_size_px;
	vec4 tex = texture(TEXTURE, tile_uv);
	vec3 color = to_linear(tex.rgb);
	float excess = max(1.0 / max(parallax_factor, 1e-4) - 1.0, 0.0);
	float env = exp(-pow((SCREEN_UV.y - atmos_horizon) / atmos_falloff, 2.0));
	float k = clamp((1.0 - exp(-atmos_density * excess)) * env * atmos_strength, 0.0, 1.0);
	color = mix(color, to_linear(atmos_color), k);
	float ground = smoothstep(ground_fog_level - 0.15, ground_fog_level + 0.15, SCREEN_UV.y);
	color = mix(color, to_linear(ground_fog_color), ground * ground_fog_strength);
	color *= 1.0 - vignette_strength * smoothstep(vignette_radius * 0.6, vignette_radius, length(SCREEN_UV - 0.5));
	COLOR = vec4(to_srgb(color), tex.a);
}
