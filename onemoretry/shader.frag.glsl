#version 330 core
out vec4 FragColor;

flat in vec3 Normal;
in vec3 FragPos;
in vec2 TexCoord;

uniform bool  lightEnabled;
uniform vec3  u_SunDir;
uniform vec3  viewPos;
uniform vec3  lightColor;
uniform sampler2D texture1;

void main() {
    vec4 texColor = texture(texture1, TexCoord);

    vec3 albedo = texColor.rgb;
    vec3 color  = albedo;

    if (lightEnabled) {
        vec3 N = normalize(Normal);
        vec3 L = normalize(u_SunDir);
        vec3 V = normalize(viewPos - FragPos);

        float ambientStrength = 0.25;
        vec3 ambient  = ambientStrength * lightColor;

        float diff    = max(dot(N, L), 0.0);
        vec3 diffuse  = diff * lightColor;

        float specularStrength = 0.25;
        vec3 H = normalize(L + V);
        float spec = pow(max(dot(N, H), 0.0), 32.0);   // shininess
        vec3 specular = specularStrength * spec * lightColor;

        color = (ambient + diffuse + specular) * albedo;
    }

    if (texColor.a < 0.1) discard;


    FragColor = vec4(color, 0.0);
}
