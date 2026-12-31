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
uniform sampler2D tex0;
uniform vec4 u_texelSize;	// xy: size of a texel, zw: size of the texture

FSIN vec4 v_color;
FSIN vec2 v_tex0;
FSIN float v_fog;

// Works the same with the picture upside down, so the coordinates don't have to be flipped for the rest
#define SAMPLE(x, y) texture(tex0, (fp + vec2(x, y))*u_texelSize.xy).rgb

float
luma(vec3 c)
{
	return c.g + 0.5*(c.r + c.b);
}

// Adds direction and strength of the edge around pixel c, which has a above, b left, d right and e below
void
edge(inout vec2 dir, inout float len, float w, float a, float b, float c, float d, float e)
{
	vec2 diff = vec2(d - b, e - a);
	vec2 most = max(abs(vec2(d, e) - c), abs(c - vec2(b, a)));
	vec2 l = clamp(abs(diff)/max(most, 1.0/32768.0), 0.0, 1.0);
	dir += diff*w;
	len += dot(l, l)*w;
}

// Adds a pixel with its weight in a Lanczos-like kernel, that's stretched along the edge
void
tap(inout vec4 sum, vec2 off, vec2 dir, vec2 len2, float lob, float clp, vec3 color)
{
	vec2 v = vec2(dot(off, dir), dot(off, vec2(-dir.y, dir.x)))*len2;
	float d2 = min(dot(v, v), clp);
	float wB = 0.4*d2 - 1.0;
	float wA = lob*d2 - 1.0;
	float w = (25.0/16.0*wB*wB - 9.0/16.0)*wA*wA;
	sum += vec4(color, 1.0)*w;
}

// Edge-adaptive upsampling. Takes 12 pixels around the position, of the smaller picture:
//    b c
//  e f g h
//  i j k l
//    n o
void
main(void)
{
	vec2 uv = vec2(v_tex0.x, 1.0-v_tex0.y);
	vec2 pp = uv*u_texelSize.zw - 0.5;
	vec2 fp = floor(pp);
	vec2 f = pp - fp;
	fp += 0.5;

	vec3 b = SAMPLE(0.0, -1.0);
	vec3 c = SAMPLE(1.0, -1.0);
	vec3 e = SAMPLE(-1.0, 0.0);
	vec3 ff = SAMPLE(0.0, 0.0);
	vec3 g = SAMPLE(1.0, 0.0);
	vec3 h = SAMPLE(2.0, 0.0);
	vec3 i = SAMPLE(-1.0, 1.0);
	vec3 j = SAMPLE(0.0, 1.0);
	vec3 k = SAMPLE(1.0, 1.0);
	vec3 l = SAMPLE(2.0, 1.0);
	vec3 n = SAMPLE(0.0, 2.0);
	vec3 o = SAMPLE(1.0, 2.0);

	float bL = luma(b), cL = luma(c), eL = luma(e), fL = luma(ff), gL = luma(g), hL = luma(h);
	float iL = luma(i), jL = luma(j), kL = luma(k), lL = luma(l), nL = luma(n), oL = luma(o);

	vec2 dir = vec2(0.0, 0.0);
	float len = 0.0;
	edge(dir, len, (1.0-f.x)*(1.0-f.y), bL, eL, fL, gL, jL);
	edge(dir, len, f.x*(1.0-f.y), cL, fL, gL, hL, kL);
	edge(dir, len, (1.0-f.x)*f.y, fL, iL, jL, kL, nL);
	edge(dir, len, f.x*f.y, gL, jL, kL, lL, oL);

	float dirSq = dot(dir, dir);
	dir = dirSq < 1.0/32768.0 ? vec2(1.0, 0.0) : dir/sqrt(max(dirSq, 1.0/32768.0));
	len = 0.25*len*len;
	float stretch = 1.0/max(abs(dir.x), abs(dir.y));
	vec2 len2 = vec2(1.0 + (stretch - 1.0)*len, 1.0 - 0.5*len);
	float lob = 0.5 - 0.29*len;
	float clp = 1.0/lob;

	vec4 sum = vec4(0.0, 0.0, 0.0, 0.0);
	tap(sum, vec2( 0.0, -1.0) - f, dir, len2, lob, clp, b);
	tap(sum, vec2( 1.0, -1.0) - f, dir, len2, lob, clp, c);
	tap(sum, vec2(-1.0,  0.0) - f, dir, len2, lob, clp, e);
	tap(sum, vec2( 0.0,  0.0) - f, dir, len2, lob, clp, ff);
	tap(sum, vec2( 1.0,  0.0) - f, dir, len2, lob, clp, g);
	tap(sum, vec2( 2.0,  0.0) - f, dir, len2, lob, clp, h);
	tap(sum, vec2(-1.0,  1.0) - f, dir, len2, lob, clp, i);
	tap(sum, vec2( 0.0,  1.0) - f, dir, len2, lob, clp, j);
	tap(sum, vec2( 1.0,  1.0) - f, dir, len2, lob, clp, k);
	tap(sum, vec2( 2.0,  1.0) - f, dir, len2, lob, clp, l);
	tap(sum, vec2( 0.0,  2.0) - f, dir, len2, lob, clp, n);
	tap(sum, vec2( 1.0,  2.0) - f, dir, len2, lob, clp, o);

	// The nearest pixels limit the result, against halos
	vec3 lo = min(min(ff, g), min(j, k));
	vec3 hi = max(max(ff, g), max(j, k));
	vec4 color;
	color.rgb = clamp(sum.rgb/sum.a, lo, hi);
	color.a = 1.0;
	FRAGCOLOR(color);
}
