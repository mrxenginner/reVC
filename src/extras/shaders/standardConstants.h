float4x4	combinedMat	: register(c0);
float4x4	worldMat	: register(c4);
float3x3	normalMat	: register(c8);
float4		matCol		: register(c12);
float4		surfProps	: register(c13);
float4		fogData	: register(c14);
float4		ambientLight	: register(c15);

#define surfAmbient (surfProps.x)
#define surfSpecular (surfProps.y)
#define surfDiffuse (surfProps.z)

#define fogStart (fogData.x)
#define fogEnd (fogData.y)
#define fogRange (fogData.z)
#define fogDisable (fogData.w)

#include "lighting.h"

#ifdef D3D11
// There are no integer registers anymore, and floats aren't converted
cbuffer IntegerConstants : register(b1)
{
	int4 numLights[3];
};
#define numDirLights (numLights[0].x)
#define numPointLights (numLights[1].x)
#define numSpotLights (numLights[2].x)
float4 firstLight : register(c16);
#else
int numDirLights : register(i0);
int numPointLights : register(i1);
int numSpotLights : register(i2);
int4 firstLight : register(c16);
#endif
Light lights[8] : register(c17);

#define firstDirLight ((int)firstLight.x)
#define firstPointLight ((int)firstLight.y)
#define firstSpotLight ((int)firstLight.z)
