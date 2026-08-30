#pragma once

static const char* skyBodyVS = R"(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec2 aUv;
uniform mat4 uMVP;
out vec2 vUv;
void main() {
    gl_Position = uMVP * vec4(aPos, 1.0);
    vUv = aUv;
}
)";

static const char* skyBodyFS = R"(
#version 330 core
in vec2 vUv;
uniform sampler2D uSkyBodies;
uniform float uAlpha;
out vec4 FragColor;
void main() {
    vec4 texel = texture(uSkyBodies, vUv);
    if (texel.a < 0.05) discard;
    FragColor = vec4(texel.rgb, texel.a * uAlpha);
}
)";

static const char* skyEffectVS = R"(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec4 aColor;
uniform mat4 uMVP;
out vec4 vColor;
void main() {
    gl_Position = uMVP * vec4(aPos, 1.0);
    vColor = aColor;
}
)";

static const char* skyEffectFS = R"(
#version 330 core
in vec4 vColor;
out vec4 FragColor;
void main() {
    if (vColor.a < 0.02) discard;
    FragColor = vColor;
}
)";
