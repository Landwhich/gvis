/*
 * these are the coors after vertex shader stage 
 * y is flipped in vulkan compared to classical math notation
 *
 *   -------------------
 *  |(-1,-1)    ( 1, -1)|
 *  |                   |
 *  |                   |
 *  |(-1, 1)    ( 1,  1)|
 *   -------------------
 *
 * z is also 0 to 1 
 */

struct VSInput {
    [[vk::location(0)]] float3 inPosition;
    [[vk::location(1)]] float3 inColor;
    [[vk::location(2)]] float2 inTexCoord;
};

struct UniformBuffer {
    float4x4 view;
    float4x4 proj;
};

[[vk::binding(0, 0)]]
ConstantBuffer<UniformBuffer> ubo;

[[vk::binding(0, 1)]]
Sampler2D texture;

struct PushConstant {
    float4x4 model;
};

[[vk::push_constant]]
PushConstant push;

// Sampler2D texture;

struct VSOutput
{
    float4 pos              : SV_Position;
    float3 fragColor        : COLOR0;
    float2 fragTexCoord     : TEXCOORD0;
};

[shader("vertex")]
VSOutput vertMain(VSInput input) {
    VSOutput output;
    output.pos = mul(ubo.proj, mul(ubo.view, mul(push.model, float4(input.inPosition, 1.0))));
    output.fragColor = input.inColor;
    output.fragTexCoord = input.inTexCoord;
    return output;
}

[shader("fragment")]
float4 fragMain(VSOutput vertIn) : SV_TARGET {
    return float4(vertIn.fragColor * texture.Sample(vertIn.fragTexCoord).rgb, 1.0);
}
