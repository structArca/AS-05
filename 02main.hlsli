struct VSInput{
    float3 position : POSITION;
    float4 color : COLOR;
};

struct VSOutput{
    float4 position : SV_POSITION;
    float4 color : COLOR;
};

cbuffer Transform : register (b0){
	float4x4 world : packoffset(c0);
	float4x4 view : packoffset(c4);
	float4x4 projection : packoffset(c8);
}

struct PSOutput{
	float4 color : SV_TARGET;
};

