// can be above 1.0
struct PS_INPUT
{
	float4 position		: POSITION;
	float3 texcoord0	: TEXCOORD0;
	float4 color		: COLOR0;
};

uniform float4 texelSize : register(c10);	// xy: size of a texel, zw: last texel that is part of the picture

sampler2D tex : register(s0);

#define SPAN_MAX 8.0
#define REDUCE_MUL (1.0/32.0)
#define REDUCE_MIN (1.0/128.0)

float3
sample(float2 uv)
{
	return tex2D(tex, clamp(uv, texelSize.xy*0.5, texelSize.zw)).rgb;
}

// The small variant of FXAA: finds the direction of an edge from the brightness
// of the diagonal neighbours, and blurs along it
float4
main(PS_INPUT In) : COLOR
{
	const float3 toLuma = float3(0.299, 0.587, 0.114);
	float2 uv = In.texcoord0.xy;

	float lumaNW = dot(sample(uv + float2(-1.0, -1.0)*texelSize.xy), toLuma);
	float lumaNE = dot(sample(uv + float2( 1.0, -1.0)*texelSize.xy), toLuma);
	float lumaSW = dot(sample(uv + float2(-1.0,  1.0)*texelSize.xy), toLuma);
	float lumaSE = dot(sample(uv + float2( 1.0,  1.0)*texelSize.xy), toLuma);
	float lumaM = dot(tex2D(tex, uv).rgb, toLuma);
	float lumaMin = min(lumaM, min(min(lumaNW, lumaNE), min(lumaSW, lumaSE)));
	float lumaMax = max(lumaM, max(max(lumaNW, lumaNE), max(lumaSW, lumaSE)));

	float2 dir;
	dir.x = (lumaSW + lumaSE) - (lumaNW + lumaNE);
	dir.y = (lumaNW + lumaSW) - (lumaNE + lumaSE);
	float reduce = max((lumaNW + lumaNE + lumaSW + lumaSE)*REDUCE_MUL, REDUCE_MIN);
	dir /= min(abs(dir.x), abs(dir.y)) + reduce;
	dir = clamp(dir, -SPAN_MAX, SPAN_MAX)*texelSize.xy;

	float3 inner = 0.5*(sample(uv - dir/6.0) + sample(uv + dir/6.0));
	float3 outer = 0.5*inner + 0.25*(sample(uv - dir*0.5) + sample(uv + dir*0.5));
	float luma = dot(outer, toLuma);

	return float4(luma < lumaMin || luma > lumaMax ? inner : outer, 1.0);
}
