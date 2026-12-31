// FidelityFX Super Resolution 1.0, RCAS
// Copyright (c) 2021 Advanced Micro Devices, Inc. All rights reserved.
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the 'Software'), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
// THE SOFTWARE IS PROVIDED 'AS IS', WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// THE SOFTWARE.
// can be above 1.0
struct PS_INPUT
{
	float4 position		: POSITION;
	float3 texcoord0	: TEXCOORD0;
	float4 color		: COLOR0;
};

uniform float4 texelSize : register(c10);	// xy: size of a texel, zw: last texel that is part of the picture
uniform float4 picture : register(c11);	// x: strength

sampler2D tex : register(s0);

#define TEXEL(off) tex2D(tex, clamp(uv + (off)*texelSize.xy, texelSize.xy*0.5, texelSize.zw)).rgb
#ifdef D3D11
#define SAMPLE(off) min(TEXEL(off), 1.0)
#else
#define SAMPLE(off) TEXEL(off)
#endif

// Sharpening that adapts to the contrast around the pixel
float4
main(PS_INPUT In) : COLOR
{
	float2 uv = In.texcoord0.xy;

	float3 b = SAMPLE(float2(0.0, -1.0));
	float3 d = SAMPLE(float2(-1.0, 0.0));
	float3 e = SAMPLE(float2(0.0, 0.0));
	float3 f = SAMPLE(float2(1.0, 0.0));
	float3 h = SAMPLE(float2(0.0, 1.0));

	float3 mn = min(min(b, d), min(f, h));
	float3 mx = max(max(b, d), max(f, h));
	// As much as possible without going below 0 or above 1
	float3 hitMin = min(mn, e)/max(4.0*mx, 1.0/32768.0);
	float3 hitMax = (1.0 - max(mx, e))/min(4.0*mn - 4.0, -1.0/32768.0);
	float3 lobes = max(-hitMin, hitMax);
	float lobe = clamp(max(lobes.r, max(lobes.g, lobes.b)), -0.1875, 0.0)*picture.x;
	float3 color = (lobe*(b + d + f + h) + e)/(4.0*lobe + 1.0);
#ifdef D3D11
	// What's brighter than white with HDR stays that much brighter
	color = saturate(color) + max(TEXEL(float2(0.0, 0.0)) - 1.0, 0.0);
#endif
	return float4(color, 1.0);
}
