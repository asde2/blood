// Для экрана: старый телевизор. Ставится в настройках сцены, строка «Экран».
uniform float bend = 0.08;
uniform float lines = 0.25;
uniform float split = 2.0;

vec3 screen(vec3 color, vec2 uv)
{
    vec2 p = uv * 2.0 - 1.0;
    p *= 1.0 + dot(p, p) * bend;
    vec2 q = p * 0.5 + 0.5;
    if (q.x < 0.0 || q.x > 1.0 || q.y < 0.0 || q.y > 1.0) return vec3(0.0);
    vec2 side = vec2(split / 1000.0, 0.0);
    vec3 c = vec3(picture(q + side).r, picture(q).g, picture(q - side).b);
    c *= 1.0 - lines * (0.5 + 0.5 * sin(q.y * RESOLUTION.y * 2.0));
    return c * 1.1;
}
