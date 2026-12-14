struct VertexIn
{
    float4 pos : POSITION0;
    float4 texCoord : TEXCOORD0;
};

struct VertexOut
{
    float4 pos : SV_POSITION;
    float2 texCoord : TEXCOORD0;
};

VertexOut vs_main(VertexIn input)
{
    VertexOut output = (VertexOut) 0;
    output.pos = input.pos;
    output.texCoord = input.texCoord.xy;
    
    return output;
}

Texture2D tex : register(t0);
SamplerState sam : register(s0);

float4 ps_main(VertexOut input) : SV_TARGET
{
    float grayScale = tex.Sample(sam, float2(input.texCoord.x, 1.0f - input.texCoord.y)).r;
    return float4(grayScale, grayScale, grayScale, 1.0f);
}