// float4 main() : SV_TARGET
// {
// 	return float4(1.0f, 1.0f, 1.0f, 1.0f);
// }

#include "02main.hlsli"

// texture用.サンプラーは s + 数字 だしテクスチャは t + 数字
SamplerState colorSampler : register(s0);
Texture2D colorMap : register(t0);

cbuffer ConstantBufferFlag : register(b1){
    int useTexture;  // 0=カラーのみ, 1=テクスチャ
};


PSOutput main(VSOutput input)
{
	PSOutput output = (PSOutput)0;
	if(useTexture){
		output.color = colorMap.Sample(colorSampler, input.texCoord);
	} else{
		output.color = input.color;
	}
	
	return output;
}

