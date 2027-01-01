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
uniform sampler2D tex0;
uniform vec4 u_texelSize;	// xy: size of a texel, zw: last texel that is part of the picture
uniform vec4 u_picture;	// x: strength

FSIN vec4 v_color;
FSIN vec2 v_tex0;
FSIN float v_fog;

// Same coordinates as in Direct3D: 0.0 is at the top
#define TEX(uv) texture(tex0, vec2((uv).x, 1.0-(uv).y)).rgb
#define SAMPLE(off) TEX(clamp(uv + (off)*u_texelSize.xy, u_texelSize.xy*0.5, u_texelSize.zw))

// Sharpening that adapts to the contrast around the pixel
void
main(void)
{
	vec2 uv = v_tex0;

	vec3 b = SAMPLE(vec2(0.0, -1.0));
	vec3 d = SAMPLE(vec2(-1.0, 0.0));
	vec3 e = SAMPLE(vec2(0.0, 0.0));
	vec3 f = SAMPLE(vec2(1.0, 0.0));
	vec3 h = SAMPLE(vec2(0.0, 1.0));

	vec3 mn = min(min(b, d), min(f, h));
	vec3 mx = max(max(b, d), max(f, h));
	// As much as possible without going below 0 or above 1
	vec3 hitMin = min(mn, e)/max(4.0*mx, 1.0/32768.0);
	vec3 hitMax = (1.0 - max(mx, e))/min(4.0*mn - 4.0, -1.0/32768.0);
	vec3 lobes = max(-hitMin, hitMax);
	float lobe = clamp(max(lobes.r, max(lobes.g, lobes.b)), -0.1875, 0.0)*u_picture.x;
	vec4 color;
	color.rgb = (lobe*(b + d + f + h) + e)/(4.0*lobe + 1.0);
	color.a = 1.0;
	FRAGCOLOR(color);
}
