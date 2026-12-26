// Для экрана: прибор ночного видения.
uniform float power = 1.3;

vec3 screen(vec3 color, vec2 uv)
{
    float light = dot(color, vec3(0.3, 0.6, 0.1)) * power;
    light += (random(uv + fract(TIME)) - 0.5) * 0.12;
    vec2 p = (uv - 0.5) * vec2(RESOLUTION.x / RESOLUTION.y, 1.0);
    return vec3(0.1, 1.0, 0.25) * light * smoothstep(0.62, 0.45, length(p));
}
