// Для экрана: капли на стекле.
uniform float amount = 0.6;

vec3 screen(vec3 color, vec2 uv)
{
    vec2 grid = vec2(RESOLUTION.x / RESOLUTION.y, 1.0) * 9.0;
    vec2 shift = vec2(0.0);
    for (int i = 0; i < 2; i++)
    {
        vec2 p = uv * grid * (1.0 + float(i) * 0.8);
        float column = random(vec2(floor(p.x), float(i)));
        p.y += TIME * (0.3 + column * 0.7);
        vec2 cell = floor(p);
        vec2 q = fract(p) - 0.5;
        vec2 at = (vec2(random(cell), random(cell + 5.0)) - 0.5) * 0.6;
        float d = length(q - at);
        float drop = smoothstep(0.20, 0.0, d) * step(random(cell + 9.0), amount);
        shift += (q - at) * drop * 0.35;
    }
    return picture(uv - shift).rgb;
}
