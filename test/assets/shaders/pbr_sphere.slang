// PBR Shader in Slang - Multiple Lights Version
// Save as pbr_sphere.slang

struct VSInput {
    float3 inPosition;
    float3 inNormal;
    float2 inTexCoord;
};

struct UniformBufferObject {
    float4x4 model;
    float4x4 view;
    float4x4 proj;
    float4 normalMatrix0;  // column 0 of mat3 (transpose(inverse(model)))
    float4 normalMatrix1;
    float4 normalMatrix2;
};

struct LightingData {
    float4 lightPositions[4];
    float4 lightColors[4];
    float4 cameraPosition;
};

// Model/View/Proj UBO at binding 0
[[vk::binding(0)]]
ConstantBuffer<UniformBufferObject> ubo : register(b0);

// Lighting UBO at binding 2
[[vk::binding(1)]]
ConstantBuffer<LightingData> lighting : register(b1);

struct VSOutput {
    float4 pos : SV_Position;
    float3 worldPos;
    float3 normal;
    float2 texCoord;
};

static const float PI = 3.14159265359;

// Push constants for material properties (layout must match C++: vec3 = 16 bytes in Vulkan)
struct MaterialPushConstants {
    float3 albedo;
    float _pad0;      // padding so metallic/roughness/ao start at offset 16 (Vulkan alignment)
    float metallic;
    float roughness;
    float ao;
};

[[vk::push_constant]]
MaterialPushConstants material;

// Normal Distribution Function (GGX/Trowbridge-Reitz)
float distributionGGX(float3 N, float3 H, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;
    
    float num = a2;
    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;
    
    return num / max(denom, 0.0001);
}

// Geometry Function (Smith's Schlick-GGX)
float geometrySchlickGGX(float NdotV, float roughness) {
    float r = (roughness + 1.0);
    float k = (r * r) / 8.0;
    
    float num = NdotV;
    float denom = NdotV * (1.0 - k) + k;
    
    return num / max(denom, 0.0001);
}

float geometrySmith(float3 N, float3 V, float3 L, float roughness) {
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float ggx2 = geometrySchlickGGX(NdotV, roughness);
    float ggx1 = geometrySchlickGGX(NdotL, roughness);
    
    return ggx1 * ggx2;
}

// Fresnel-Schlick approximation
float3 fresnelSchlick(float cosTheta, float3 F0) {
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

[shader("vertex")]
VSOutput vertMain(VSInput input) {
    VSOutput output;
    
    float4 worldPos = mul(ubo.model, float4(input.inPosition, 1.0));
    output.worldPos = worldPos.xyz;
    output.pos = mul(ubo.proj, mul(ubo.view, worldPos));
    
    // Use CPU-provided normal matrix (transpose(inverse(model))) for correct normals under scale
    float3x3 normalMatrix = float3x3(
        ubo.normalMatrix0.xyz,
        ubo.normalMatrix1.xyz,
        ubo.normalMatrix2.xyz
    );
    output.normal = normalize(mul(normalMatrix, input.inNormal));
    
    output.texCoord = input.inTexCoord;
    
    return output;
}

[shader("fragment")]
float4 fragMain(VSOutput input) : SV_TARGET {
    // Material properties from push constants
    float3 albedo = material.albedo;
    float metallic = clamp(material.metallic, 0.0, 1.0);
    float roughness = clamp(material.roughness, 0.05, 1.0);
    float ao = material.ao;
    
    float3 N = normalize(input.normal);
    float3 V = normalize(lighting.cameraPosition.xyz - input.worldPos);
    
    // Calculate reflectance at normal incidence
    // If dia-electric (like plastic) use F0 of 0.04
    // If metal, use albedo color as F0 (metallic workflow)
    float3 F0 = float3(0.04, 0.04, 0.04);
    F0 = lerp(F0, albedo, metallic);
    
    // Reflectance equation
    float3 Lo = float3(0.0, 0.0, 0.0);
    
    // Calculate per-light radiance
    for (int i = 0; i < 4; ++i)
    {
        // Calculate per-light radiance
        float3 L = normalize(lighting.lightPositions[i].xyz - input.worldPos);
        float3 H = normalize(V + L);
        float distance = length(lighting.lightPositions[i].xyz - input.worldPos);
        float attenuation = 1.0 / (distance * distance);
        float3 radiance = lighting.lightColors[i].xyz * attenuation;
        
        // Cook-Torrance BRDF
        float NDF = distributionGGX(N, H, roughness);
        float G = geometrySmith(N, V, L, roughness);
        float3 F = fresnelSchlick(max(dot(H, V), 0.0), F0);
        
        float3 numerator = NDF * G * F;
        float denominator = 4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0) + 0.0001;
        float3 specular = numerator / denominator;
        
        // kS is equal to Fresnel
        float3 kS = F;
        // For energy conservation, diffuse and specular can't be above 1.0
        // (unless the surface emits light); to preserve this, the
        // diffuse component (kD) should equal 1.0 - kS.
        float3 kD = float3(1.0, 1.0, 1.0) - kS;
        // Multiply kD by inverse metalness such that only non-metals 
        // have diffuse lighting, or a linear blend if partly metal
        kD *= 1.0 - metallic;
        
        // Scale light by NdotL
        float NdotL = max(dot(N, L), 0.0);
        
        // Add to outgoing radiance Lo
        // Note that we already multiplied the BRDF by the Fresnel (kS)
        // so we won't multiply by kS again
        Lo += (kD * albedo / PI + specular) * radiance * NdotL;
    }
    
    // Ambient lighting (hardcoded for simplicity)
    float3 ambient = float3(0.03, 0.03, 0.03) * albedo * ao;
    float3 color = ambient + Lo;
    
    // HDR tonemapping
    color = color / (color + float3(1.0, 1.0, 1.0));
    
    // Gamma correction
    color = pow(color, float3(1.0/2.2, 1.0/2.2, 1.0/2.2));
    
    return float4(color, 1.0);
}