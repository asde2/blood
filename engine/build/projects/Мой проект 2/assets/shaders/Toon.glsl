// Мультик: свет ступеньками и тёмный контур.
uniform float steps = 3.0;
uniform float edge = 0.35;

void surface(inout Surface s)
{
    float light = max(dot(s.normal, SUN), 0.0);
    float band = floor(light * steps + 0.5) / steps;
    vec3 c = s.color * (0.45 + 0.65 * band);
    if (dot(s.normal, s.view) < edge) c *= 0.15;
    // Готовый цвет отдаём как свечение, а обычный свет выключаем.
    s.color = vec3(0.0);
    s.shine = 0.0;
    s.glow = c;
}
