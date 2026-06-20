struct VSInput{
    float3 position : POSITION;
    float4 color : COLOR;
	float2 texCoord : TEXCOORD;
	float3 normal : NORMAL;
	float3 atngent : TANGENT;
};

struct VSOutput{
    float4 position : SV_POSITION;
    float4 color : COLOR;
	float2 texCoord : TEXCOORD;
};


cbuffer Transform : register (b0){
	float4x4 world : packoffset(c0);
	float4x4 view : packoffset(c4);
	float4x4 projection : packoffset(c8);
}

struct PSOutput{
	float4 color : SV_TARGET0;
	// float4 textureColor : SV_TARGET1;
};

