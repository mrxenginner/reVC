// Only for D3D11: draws a picture as it is
// can be above 1.0
struct PS_INPUT
{
	float4 position		: POSITION;
	float3 texcoord0	: TEXCOORD0;
	float4 color		: COLOR0;
};

sampler2D tex : register(s0);

float4
main(PS_INPUT In) : COLOR
{
	return float4(tex2D(tex, In.texcoord0.xy).rgb, 1.0);
}
