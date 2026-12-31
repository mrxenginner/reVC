// Only for D3D11: fits the picture of the game into what the screen can show with HDR
// can be above 1.0
struct PS_INPUT
{
	float4 position		: POSITION;
	float3 texcoord0	: TEXCOORD0;
	float4 color		: COLOR0;
};

uniform float4 params : register(c10);	// x: highest brightness of the screen, y: brightness of the game / brightness of the HUD
					// both are for linear colours, and x is for white of the game = 1.0

sampler2D tex : register(s0);

// Same as before up to white, and gets closer to the highest brightness after that
float3
compress(float3 c)
{
	float range = max(params.x - 1.0, 0.001);
	return c <= 1.0 ? c : 1.0 + range*(1.0 - exp((1.0 - c)/range));
}

float4
main(PS_INPUT In) : COLOR
{
	float3 color = pow(max(tex2D(tex, In.texcoord0.xy).rgb, 0.0), 2.2);

	// Every channel by itself turns bright light white, like an ordinary screen does,
	// and all of them together keep the colour. Something in between looks like fire.
	float brightest = max(max(color.r, color.g), max(color.b, 0.0001));
	float3 same = color*compress(brightest.xxx)/brightest;
	color = lerp(compress(color), same, 0.5);

	return float4(pow(color*params.y, 1.0/2.2), 1.0);
}
