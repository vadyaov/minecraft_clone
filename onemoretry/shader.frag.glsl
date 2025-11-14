#version 330 core
out vec4 FragColor;
in vec3 Normal;
in vec3 FragPos;
in vec2 TexCoord;

uniform bool  lightEnabled;
uniform vec3  u_SunDir;
uniform vec3  viewPos;
uniform vec3  lightColor;
uniform sampler2D texture1;

uniform int   u_MaterialMode;   // 0: opaque/cutout, 1: transparent
uniform float u_AlphaCutoff = 0.4;
uniform float u_AlphaScale  = 0.3; // 0.2..0.35 для воды

void main() {
    vec4 tex = texture(texture1, TexCoord);

    if (u_MaterialMode == 0 && tex.a < u_AlphaCutoff) discard;

    // Освещение
    vec3 albedo = tex.rgb;
    vec3 color = albedo;
    if (lightEnabled) {
        vec3 N = normalize(Normal);
        vec3 L = normalize(u_SunDir);
        vec3 V = normalize(viewPos - FragPos);
        vec3 ambient  = 0.25 * lightColor;
        float diff    = max(dot(N, L), 0.0);
        vec3 diffuse  = diff * lightColor;

        // Для воды сделаем более “плоский” свет: без спека, слабее диффуз
        if (u_MaterialMode == 1) {
            color = (ambient + 0.4 * diffuse) * albedo;
        } else {
            vec3 H = normalize(L + V);
            float spec = pow(max(dot(N, H), 0.0), 32.0);
            vec3 specular = 0.25 * spec * lightColor;
            color = (ambient + diffuse + specular) * albedo;
        }
    }

    float outAlpha = (u_MaterialMode == 1) ? (tex.a * u_AlphaScale) : 1.0;
    FragColor = vec4(color, outAlpha);
}
