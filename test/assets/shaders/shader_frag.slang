import shader_vert;

[shader("fragment")]
float4 fragMain(VSOutput inVert) : SV_Target
{
    float3 color = inVert.color;
    return float4(color, 1.0);
}