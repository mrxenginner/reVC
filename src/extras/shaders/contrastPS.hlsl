// can be above 1.0
struct PS_INPUT
{
	float4 position		: POSITION;
	float3 texcoord0	: TEXCOORD0;
	float4 color		: COLOR0;
};

uniform float3 contrastMult : register(c10);
uniform float3 contrastAdd : register(c11);

sampler2D tex : register(s0);

float4
main(PS_INPUT In) : COLOR
{
	float4 dst = tex2D(tex, In.texcoord0.xy);

#ifdef D3D11
	// What's brighter than white with HDR stays that much brighter
	float3 light = max(dst.rgb - 1.0, 0.0);
	dst.rgb = saturate((dst.rgb - light)*contrastMult + contrastAdd) + light;
#else
	dst.rgb = dst.rgb*contrastMult + contrastAdd;
#endif
	dst.a = 1.0;
	return dst;
}
