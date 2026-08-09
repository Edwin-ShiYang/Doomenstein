//------------------------------------------------------------------------------------------------
struct vs_input_t
{
    float3 modelPosition : VERTEX_POSITION;
    float4 color : VERTEX_COLOR;
    float2 uv : VERTEX_UVTEXCOORDS;
    float3 modelTangent : VERTEX_TANGENT;
    float3 modelBitangent : VERTEX_BITANGENT;
    float3 modelNormal : VERTEX_NORMAL;
};

//------------------------------------------------------------------------------------------------
struct v2p_t
{
    float4 clipPosition : SV_Position;
    float4 color : COLOR;
    float2 uv : TEXCOORD;
    float4 worldTangent : TANGENT;
    float4 worldBitangent : BITANGENT;
    float4 worldNormal : NORMAL;
};

//------------------------------------------------------------------------------------------------
cbuffer CameraConstants : register(b2)
{
    float4x4 RenderToClipTransform;
    float4x4 CameraToRenderTransform;
    float4x4 WorldToCameraTransform;
    float3 CameraWorldPosition;
    float CameraPadding;
};

//------------------------------------------------------------------------------------------------
cbuffer ModelConstants : register(b3)
{
    float4x4 ModelToWorldTransform;
    float4 ModelColor;
};

//------------------------------------------------------------------------------------------------
cbuffer LightConstants : register(b4)
{
    float3 SunDirection;
    float SunIntensity;
    float AmbientIntensity;
    float3 LightPadding;
};

//------------------------------------------------------------------------------------------------
Texture2D diffuseTexture : register(t0);

//------------------------------------------------------------------------------------------------
SamplerState samplerState : register(s0);

//------------------------------------------------------------------------------------------------
v2p_t VertexMain(vs_input_t input)
{
    float4 modelPosition = float4(input.modelPosition, 1.0f);
    float4 worldPosition = mul(ModelToWorldTransform, modelPosition);
    float4 cameraPosition = mul(WorldToCameraTransform, worldPosition);
    float4 renderPosition = mul(CameraToRenderTransform, cameraPosition);
    float4 clipPosition = mul(RenderToClipTransform, renderPosition);

    float4 worldTangent = mul(ModelToWorldTransform, float4(input.modelTangent, 0.0f));
    float4 worldBitangent = mul(ModelToWorldTransform, float4(input.modelBitangent, 0.0f));
    float4 worldNormal = mul(ModelToWorldTransform, float4(input.modelNormal, 0.0f));

    v2p_t v2p;
    v2p.clipPosition = clipPosition;
    v2p.color = input.color;
    v2p.uv = input.uv;
    v2p.worldTangent = worldTangent;
    v2p.worldBitangent = worldBitangent;
    v2p.worldNormal = worldNormal;
    return v2p;
}

//------------------------------------------------------------------------------------------------
float4 PixelMain(v2p_t input) : SV_Target0
{
    float3 normal = normalize(input.worldNormal.xyz);

    float ambient = AmbientIntensity;
    float directional = SunIntensity * saturate(dot(normal, -SunDirection));
    float lightAmount = ambient + directional;

    float4 textureColor = diffuseTexture.Sample(samplerState, input.uv);
    float4 vertexColor = input.color;
    float4 modelColor = ModelColor;

    float4 color = textureColor * vertexColor * modelColor;
    color.rgb *= lightAmount;

    clip(color.a - 0.01f);
    return color;
}