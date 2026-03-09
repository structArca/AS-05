float4 main() : SV_TARGET
{
	return float4(1.0f, 1.0f, 1.0f, 1.0f);
}

#include "02main.hlsli"

PSOutput main(VSOutput input)
{
	PSOutput output = (PSOutput)0;
	output.color = input.color;
	
	return output;
}