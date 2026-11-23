#version 440

layout(location = 0) in vec2 qt_TexCoord0;

layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 qt_SubRect_source;
};

layout(binding = 1) uniform sampler2D source;

void main() {
    // Sample the center of the source's sub-rectangle, so the result depends
    // only on the value of qt_SubRect_source.
    fragColor = texture(source, qt_SubRect_source.xy + 0.5 * qt_SubRect_source.zw) * qt_Opacity;
}
