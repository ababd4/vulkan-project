#version 460

layout (location = 0) in vec2 inUV;
layout (location = 0) out vec4 outFragColor;

layout (set = 0, binding = 0) uniform sampler2D debugTex;

layout (push_constant) uniform DebugPushConstants
{
    int mode;        // 0: RGBA, 1: R channel(for depth), 2: enhance depth contrast
    float nearPlane;
    float farPlane;
    float padding;
} pc;

void main()
{
    // draw white frame
    vec2 border = step(inUV, vec2(0.01)) + step(vec2(0.99), inUV);
    if (border.x + border.y > 0.0) {
        outFragColor = vec4(0.8, 0.8, 0.8, 1.0);
        return;
    }

    vec4 texel = texture(debugTex, inUV);

    if (pc.mode == 1) {
        // grey scale
        outFragColor = vec4(vec3(texel.r), 1.0);
    }
    else if (pc.mode == 2) {
        // enhance depth contrast
        float enhanced = pow(texel.r, 4.0);
        outFragColor = vec4(vec3(enhanced), 1.0);
    }
    else {
        // normal color texture
        outFragColor = vec4(texel.rgb, 1.0);
    }
}