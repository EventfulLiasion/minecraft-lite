#pragma once

static GLuint compileShader(GLenum type, const char* src) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);
    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(shader, 1024, nullptr, log);
        std::cerr << log << "\n";
    }
    return shader;
}

static GLuint makeProgram(const char* vs, const char* fs) {
    GLuint p = glCreateProgram();
    GLuint v = compileShader(GL_VERTEX_SHADER, vs), f = compileShader(GL_FRAGMENT_SHADER, fs);
    glAttachShader(p, v);
    glAttachShader(p, f);
    glLinkProgram(p);
    glDeleteShader(v);
    glDeleteShader(f);
    return p;
}

static const char* voxelVS = R"(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec2 aUv;
layout(location=2) in vec4 aTint;
layout(location=3) in float aLight;
uniform mat4 uMVP;
uniform vec3 uCameraPos;
out vec2 vUv;
out vec4 vTint;
out float vLight;
out float vDistance;
void main() {
    gl_Position = uMVP * vec4(aPos, 1.0);
    vUv = aUv;
    vTint = aTint;
    vLight = aLight;
    vDistance = length(aPos - uCameraPos);
}
)";

static const char* texturedFS = R"(
#version 330 core
in vec2 vUv;
in vec4 vTint;
in float vLight;
in float vDistance;
uniform sampler2D uAtlas;
uniform float uAmbient;
uniform vec3 uFogColor;
uniform bool uUnderwater;
out vec4 FragColor;
void main() {
    vec4 texel = texture(uAtlas, vUv);
    if (texel.a < 0.15) discard;
    vec3 lit = texel.rgb * vTint.rgb * vLight * uAmbient;
    float fogAmount = uUnderwater
        ? 0.08 + smoothstep(8.0, 95.0, vDistance) * 0.42
        : smoothstep(120.0, 245.0, vDistance) * 0.16;
    vec3 fogged = mix(lit, uFogColor, clamp(fogAmount, 0.0, 0.58));
    FragColor = vec4(fogged, texel.a * vTint.a);
}
)";

static const char* flatVS = R"(
#version 330 core
layout(location=0) in vec2 aPos;
layout(location=1) in vec3 aColor;
out vec3 vColor;
void main() { gl_Position = vec4(aPos, 0.0, 1.0); vColor = aColor; }
)";

static const char* colorFS = R"(
#version 330 core
in vec3 vColor;
out vec4 FragColor;
void main() { FragColor = vec4(vColor, 1.0); }
)";

static const char* uiTextureVS = R"(
#version 330 core
layout(location=0) in vec2 aPos;
layout(location=1) in vec2 aUv;
layout(location=2) in vec4 aTint;
out vec2 vUv;
out vec4 vTint;
void main() {
    gl_Position = vec4(aPos, 0.0, 1.0);
    vUv = aUv;
    vTint = aTint;
}
)";

static const char* uiTextureFS = R"(
#version 330 core
in vec2 vUv;
in vec4 vTint;
uniform sampler2D uAtlas;
out vec4 FragColor;
void main() {
    vec4 texel = texture(uAtlas, vUv) * vTint;
    if (texel.a < 0.08) discard;
    FragColor = texel;
}
)";

static const char* mobVS = R"(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec2 aUv;
layout(location=2) in vec4 aColor;
uniform mat4 uMVP;
uniform vec3 uCameraPos;
out vec2 vUv;
out vec4 vColor;
out float vDistance;
void main() {
    gl_Position = uMVP * vec4(aPos, 1.0);
    vUv = aUv;
    vColor = aColor;
    vDistance = length(aPos - uCameraPos);
}
)";

static const char* mobFS = R"(
#version 330 core
in vec2 vUv;
in vec4 vColor;
in float vDistance;
uniform sampler2D uSkin;
uniform float uAmbient;
uniform vec3 uFogColor;
out vec4 FragColor;
void main() {
    vec4 skin = texture(uSkin, vUv);
    if (skin.a < 0.1) discard;
    float fog = smoothstep(85.0, 175.0, vDistance) * 0.35;
    FragColor = vec4(mix(skin.rgb * vColor.rgb * uAmbient, uFogColor, fog), skin.a);
}
)";
