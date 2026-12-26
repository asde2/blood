// Голограмма: полупрозрачная, со строчками и светлым краем.
uniform vec3 tint = vec3(0.2, 0.9, 1.0);
uniform float lines = 40.0;

void surface(inout Surface s)
{
    float rim = pow(1.0 - max(dot(s.normal, s.view), 0.0), 2.0);
    float line = 0.5 + 0.5 * sin(s.position.y * lines - TIME * 6.0);
    float flicker = 0.85 + 0.15 * random(vec2(floor(TIME * 20.0), 1.0));
    s.color = tint * 0.3;
    s.glow = tint * (rim * 2.0 + line * 0.35) * flicker;
    s.alpha = clamp(0.15 + rim + line * 0.15, 0.0, 1.0);
}
