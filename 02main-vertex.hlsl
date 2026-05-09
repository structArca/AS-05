// float4 main( float4 pos : POSITION ) : SV_POSITION
// {
// 	return pos;
// }

#include "02main.hlsli"

VSOutput main(VSInput input)
{
	VSOutput output = (VSOutput)0;
	
	float4 localPos = float4(input.position, 1.0f);
	float4 worldPos = mul(world, localPos);
	float4 viewPos = mul(view, worldPos);
	float4 pojectionPos = mul(projection, viewPos);
	
	output.position = pojectionPos;
	output.color = input.color;
	output.texCoord = input.texCoord;
	
	return output;
}

