const char *fxaa_frag_src =
"uniform sampler2D tex0;\n"
"uniform vec4 u_texelSize;	// xy: size of a texel, zw: last texel that is part of the picture\n"

"FSIN vec4 v_color;\n"
"FSIN vec2 v_tex0;\n"
"FSIN float v_fog;\n"

"// Same coordinates as in Direct3D: 0.0 is at the top\n"
"#define TEX(uv) texture(tex0, vec2((uv).x, 1.0-(uv).y)).rgb\n"
"#define SAMPLE(uv) TEX(clamp(uv, u_texelSize.xy*0.5, u_texelSize.zw))\n"

"#define SPAN_MAX 8.0\n"
"#define REDUCE_MUL (1.0/32.0)\n"
"#define REDUCE_MIN (1.0/128.0)\n"

"// The small variant of FXAA: finds the direction of an edge from the brightness\n"
"// of the diagonal neighbours, and blurs along it\n"
"void\n"
"main(void)\n"
"{\n"
"	vec3 toLuma = vec3(0.299, 0.587, 0.114);\n"
"	vec2 uv = v_tex0;\n"

"	float lumaNW = dot(SAMPLE(uv + vec2(-1.0, -1.0)*u_texelSize.xy), toLuma);\n"
"	float lumaNE = dot(SAMPLE(uv + vec2( 1.0, -1.0)*u_texelSize.xy), toLuma);\n"
"	float lumaSW = dot(SAMPLE(uv + vec2(-1.0,  1.0)*u_texelSize.xy), toLuma);\n"
"	float lumaSE = dot(SAMPLE(uv + vec2( 1.0,  1.0)*u_texelSize.xy), toLuma);\n"
"	float lumaM = dot(TEX(uv), toLuma);\n"
"	float lumaMin = min(lumaM, min(min(lumaNW, lumaNE), min(lumaSW, lumaSE)));\n"
"	float lumaMax = max(lumaM, max(max(lumaNW, lumaNE), max(lumaSW, lumaSE)));\n"

"	vec2 dir;\n"
"	dir.x = (lumaSW + lumaSE) - (lumaNW + lumaNE);\n"
"	dir.y = (lumaNW + lumaSW) - (lumaNE + lumaSE);\n"
"	float reduce = max((lumaNW + lumaNE + lumaSW + lumaSE)*REDUCE_MUL, REDUCE_MIN);\n"
"	dir /= min(abs(dir.x), abs(dir.y)) + reduce;\n"
"	dir = clamp(dir, vec2(-SPAN_MAX, -SPAN_MAX), vec2(SPAN_MAX, SPAN_MAX))*u_texelSize.xy;\n"

"	vec3 inner = 0.5*(SAMPLE(uv - dir/6.0) + SAMPLE(uv + dir/6.0));\n"
"	vec3 outer = 0.5*inner + 0.25*(SAMPLE(uv - dir*0.5) + SAMPLE(uv + dir*0.5));\n"
"	float luma = dot(outer, toLuma);\n"

"	vec4 color;\n"
"	color.rgb = luma < lumaMin || luma > lumaMax ? inner : outer;\n"
"	color.a = 1.0;\n"
"	FRAGCOLOR(color);\n"
"}\n"
;
