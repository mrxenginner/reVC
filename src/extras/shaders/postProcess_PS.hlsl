// can be above 1.0
struct PS_INPUT
{
	float4 position		: POSITION;
	float3 texcoord0	: TEXCOORD0;
	float4 color		: COLOR0;
};

uniform float4 texelSize : register(c10);	// xy: size of a texel, zw: last texel that is part of the picture
uniform float4 picture : register(c11);		// xy: texture coordinates -> 0.0-1.0, zw: texture coordinates -> grains
uniform float4 amounts : register(c12);		// x: sharpness, y: contrast, z: vignette, w: grain
uniform float4 extras : register(c13);		// xy: chromatic aberration, zw: changes the grain

sampler2D tex : register(s0);

float3
sample(float2 uv)
{
	float3 color = tex2D(tex, clamp(uv, texelSize.xy*0.5, texelSize.zw)).rgb;
#ifdef D3D11
	color = min(color, 1.0);
#endif
	return color;
}

float4
main(PS_INPUT In) : COLOR
{
	float2 uv = In.texcoord0.xy;
	float2 fromCenter = uv*picture.xy - 0.5;
	float dist = dot(fromCenter, fromCenter)*2.0;	// 1.0 in the corners

	// Sharpen. Less where there's a lot of contrast already, so that edges don't get a halo
	float3 center = tex2D(tex, uv).rgb;
#ifdef D3D11
	// What's brighter than white with HDR stays that much brighter
	float3 light = max(center - 1.0, 0.0);
	center -= light;
#endif
	float3 n = sample(uv - float2(0.0, texelSize.y));
	float3 s = sample(uv + float2(0.0, texelSize.y));
	float3 w = sample(uv - float2(texelSize.x, 0.0));
	float3 e = sample(uv + float2(texelSize.x, 0.0));
	float lo = min(center.g, min(min(n.g, s.g), min(w.g, e.g)));
	float hi = max(center.g, max(max(n.g, s.g), max(w.g, e.g)));
	float weight = -sqrt(saturate(min(lo, 1.0 - hi)/max(hi, 0.004)))*amounts.x;
	float3 color = saturate(((n + s + w + e)*weight + center)/(4.0*weight + 1.0));

	// Red and blue move apart towards the corners
	float2 shift = fromCenter*dist*extras.xy;
	color.r += sample(uv + shift).r - center.r;
	color.b += sample(uv - shift).b - center.b;

	color = (color - 0.5)*amounts.y + 0.5;
	color *= 1.0 - dist*dist*amounts.z;

	float3 p = frac(floor(uv*picture.zw).xyx*0.1031 + extras.zwz);
	p += dot(p, p.yzx + 33.33);
	color += (frac((p.x + p.y)*p.z) - 0.5)*amounts.w;

#ifdef D3D11
	color = saturate(color) + light*(1.0 - dist*dist*amounts.z);
#endif

	return float4(color, 1.0);
}
