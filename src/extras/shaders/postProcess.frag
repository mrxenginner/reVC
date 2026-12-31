uniform sampler2D tex0;
uniform vec4 u_texelSize;	// xy: size of a texel, zw: last texel that is part of the picture
uniform vec4 u_picture;		// xy: texture coordinates -> 0.0-1.0, zw: texture coordinates -> grains
uniform vec4 u_amounts;		// x: sharpness, y: contrast, z: vignette, w: grain
uniform vec4 u_extras;		// xy: chromatic aberration, zw: changes the grain

FSIN vec4 v_color;
FSIN vec2 v_tex0;
FSIN float v_fog;

// Same coordinates as in Direct3D: 0.0 is at the top
#define TEX(uv) texture(tex0, vec2((uv).x, 1.0-(uv).y)).rgb
#define SAMPLE(uv) TEX(clamp(uv, u_texelSize.xy*0.5, u_texelSize.zw))

void
main(void)
{
	vec2 uv = v_tex0;
	vec2 fromCenter = uv*u_picture.xy - 0.5;
	float dist = dot(fromCenter, fromCenter)*2.0;	// 1.0 in the corners

	// Sharpen. Less where there's a lot of contrast already, so that edges don't get a halo
	vec3 center = TEX(uv);
	vec3 n = SAMPLE(uv - vec2(0.0, u_texelSize.y));
	vec3 s = SAMPLE(uv + vec2(0.0, u_texelSize.y));
	vec3 w = SAMPLE(uv - vec2(u_texelSize.x, 0.0));
	vec3 e = SAMPLE(uv + vec2(u_texelSize.x, 0.0));
	float lo = min(center.g, min(min(n.g, s.g), min(w.g, e.g)));
	float hi = max(center.g, max(max(n.g, s.g), max(w.g, e.g)));
	float weight = -sqrt(clamp(min(lo, 1.0 - hi)/max(hi, 0.004), 0.0, 1.0))*u_amounts.x;
	vec3 color = clamp(((n + s + w + e)*weight + center)/(4.0*weight + 1.0), 0.0, 1.0);

	// Red and blue move apart towards the corners
	vec2 shift = fromCenter*dist*u_extras.xy;
	color.r += SAMPLE(uv + shift).r - center.r;
	color.b += SAMPLE(uv - shift).b - center.b;

	color = (color - 0.5)*u_amounts.y + 0.5;
	color *= 1.0 - dist*dist*u_amounts.z;

	vec3 p = fract(floor(uv*u_picture.zw).xyx*0.1031 + u_extras.zwz);
	p += dot(p, p.yzx + 33.33);
	color += (fract((p.x + p.y)*p.z) - 0.5)*u_amounts.w;

	FRAGCOLOR(vec4(color, 1.0));
}
