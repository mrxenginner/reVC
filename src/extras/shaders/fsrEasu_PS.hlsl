// FidelityFX Super Resolution 1.0, EASU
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

uniform float4 texelSize : register(c10);	// xy: size of a texel, zw: size of the texture

sampler2D tex : register(s0);

#define SAMPLE(x, y) tex2D(tex, (fp + float2(x, y))*texelSize.xy).rgb

float
luma(float3 c)
{
	return c.g + 0.5*(c.r + c.b);
}

// Adds direction and strength of the edge around pixel c, which has a above, b left, d right and e below
void
edge(inout float2 dir, inout float len, float w, float a, float b, float c, float d, float e)
{
	float2 diff = float2(d - b, e - a);
	float2 most = max(abs(float2(d, e) - c), abs(c - float2(b, a)));
	float2 l = saturate(abs(diff)/max(most, 1.0/32768.0));
	dir += diff*w;
	len += dot(l, l)*w;
}

// Adds a pixel with its weight in a Lanczos-like kernel, that's stretched along the edge
void
tap(inout float4 sum, float2 off, float2 dir, float2 len2, float lob, float clp, float3 color)
{
	float2 v = float2(dot(off, dir), dot(off, float2(-dir.y, dir.x)))*len2;
	float d2 = min(dot(v, v), clp);
	float wB = 0.4*d2 - 1.0;
	float wA = lob*d2 - 1.0;
	float w = (25.0/16.0*wB*wB - 9.0/16.0)*wA*wA;
	sum += float4(color, 1.0)*w;
}

// Edge-adaptive upsampling. Takes 12 pixels around the position, of the smaller picture:
//    b c
//  e f g h
//  i j k l
//    n o
float4
main(PS_INPUT In) : COLOR
{
	float2 uv = In.texcoord0.xy;
	float2 pp = uv*texelSize.zw - 0.5;
	float2 fp = floor(pp);
	float2 f = pp - fp;
	fp += 0.5;

	float3 b = SAMPLE(0.0, -1.0);
	float3 c = SAMPLE(1.0, -1.0);
	float3 e = SAMPLE(-1.0, 0.0);
	float3 ff = SAMPLE(0.0, 0.0);
	float3 g = SAMPLE(1.0, 0.0);
	float3 h = SAMPLE(2.0, 0.0);
	float3 i = SAMPLE(-1.0, 1.0);
	float3 j = SAMPLE(0.0, 1.0);
	float3 k = SAMPLE(1.0, 1.0);
	float3 l = SAMPLE(2.0, 1.0);
	float3 n = SAMPLE(0.0, 2.0);
	float3 o = SAMPLE(1.0, 2.0);

	float bL = luma(b), cL = luma(c), eL = luma(e), fL = luma(ff), gL = luma(g), hL = luma(h);
	float iL = luma(i), jL = luma(j), kL = luma(k), lL = luma(l), nL = luma(n), oL = luma(o);

	float2 dir = float2(0.0, 0.0);
	float len = 0.0;
	edge(dir, len, (1.0-f.x)*(1.0-f.y), bL, eL, fL, gL, jL);
	edge(dir, len, f.x*(1.0-f.y), cL, fL, gL, hL, kL);
	edge(dir, len, (1.0-f.x)*f.y, fL, iL, jL, kL, nL);
	edge(dir, len, f.x*f.y, gL, jL, kL, lL, oL);

	float dirSq = dot(dir, dir);
	dir = dirSq < 1.0/32768.0 ? float2(1.0, 0.0) : dir/sqrt(max(dirSq, 1.0/32768.0));
	len = 0.25*len*len;
	float stretch = 1.0/max(abs(dir.x), abs(dir.y));
	float2 len2 = float2(1.0 + (stretch - 1.0)*len, 1.0 - 0.5*len);
	float lob = 0.5 - 0.29*len;
	float clp = 1.0/lob;

	float4 sum = float4(0.0, 0.0, 0.0, 0.0);
	tap(sum, float2( 0.0, -1.0) - f, dir, len2, lob, clp, b);
	tap(sum, float2( 1.0, -1.0) - f, dir, len2, lob, clp, c);
	tap(sum, float2(-1.0,  0.0) - f, dir, len2, lob, clp, e);
	tap(sum, float2( 0.0,  0.0) - f, dir, len2, lob, clp, ff);
	tap(sum, float2( 1.0,  0.0) - f, dir, len2, lob, clp, g);
	tap(sum, float2( 2.0,  0.0) - f, dir, len2, lob, clp, h);
	tap(sum, float2(-1.0,  1.0) - f, dir, len2, lob, clp, i);
	tap(sum, float2( 0.0,  1.0) - f, dir, len2, lob, clp, j);
	tap(sum, float2( 1.0,  1.0) - f, dir, len2, lob, clp, k);
	tap(sum, float2( 2.0,  1.0) - f, dir, len2, lob, clp, l);
	tap(sum, float2( 0.0,  2.0) - f, dir, len2, lob, clp, n);
	tap(sum, float2( 1.0,  2.0) - f, dir, len2, lob, clp, o);

	// The nearest pixels limit the result, against halos
	float3 lo = min(min(ff, g), min(j, k));
	float3 hi = max(max(ff, g), max(j, k));
	return float4(clamp(sum.rgb/sum.a, lo, hi), 1.0);
}
