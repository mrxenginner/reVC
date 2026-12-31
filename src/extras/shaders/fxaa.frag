uniform sampler2D tex0;
uniform vec4 u_texelSize;	// xy: size of a texel, zw: last texel that is part of the picture

FSIN vec4 v_color;
FSIN vec2 v_tex0;
FSIN float v_fog;

// Same coordinates as in Direct3D: 0.0 is at the top
#define TEX(uv) texture(tex0, vec2((uv).x, 1.0-(uv).y)).rgb
#define SAMPLE(uv) TEX(clamp(uv, u_texelSize.xy*0.5, u_texelSize.zw))

#define SPAN_MAX 8.0
#define REDUCE_MUL (1.0/32.0)
#define REDUCE_MIN (1.0/128.0)

// The small variant of FXAA: finds the direction of an edge from the brightness
// of the diagonal neighbours, and blurs along it
void
main(void)
{
	vec3 toLuma = vec3(0.299, 0.587, 0.114);
	vec2 uv = v_tex0;

	float lumaNW = dot(SAMPLE(uv + vec2(-1.0, -1.0)*u_texelSize.xy), toLuma);
	float lumaNE = dot(SAMPLE(uv + vec2( 1.0, -1.0)*u_texelSize.xy), toLuma);
	float lumaSW = dot(SAMPLE(uv + vec2(-1.0,  1.0)*u_texelSize.xy), toLuma);
	float lumaSE = dot(SAMPLE(uv + vec2( 1.0,  1.0)*u_texelSize.xy), toLuma);
	float lumaM = dot(TEX(uv), toLuma);
	float lumaMin = min(lumaM, min(min(lumaNW, lumaNE), min(lumaSW, lumaSE)));
	float lumaMax = max(lumaM, max(max(lumaNW, lumaNE), max(lumaSW, lumaSE)));

	vec2 dir;
	dir.x = (lumaSW + lumaSE) - (lumaNW + lumaNE);
	dir.y = (lumaNW + lumaSW) - (lumaNE + lumaSE);
	float reduce = max((lumaNW + lumaNE + lumaSW + lumaSE)*REDUCE_MUL, REDUCE_MIN);
	dir /= min(abs(dir.x), abs(dir.y)) + reduce;
	dir = clamp(dir, vec2(-SPAN_MAX, -SPAN_MAX), vec2(SPAN_MAX, SPAN_MAX))*u_texelSize.xy;

	vec3 inner = 0.5*(SAMPLE(uv - dir/6.0) + SAMPLE(uv + dir/6.0));
	vec3 outer = 0.5*inner + 0.25*(SAMPLE(uv - dir*0.5) + SAMPLE(uv + dir*0.5));
	float luma = dot(outer, toLuma);

	vec4 color;
	color.rgb = luma < lumaMin || luma > lumaMax ? inner : outer;
	color.a = 1.0;
	FRAGCOLOR(color);
}
