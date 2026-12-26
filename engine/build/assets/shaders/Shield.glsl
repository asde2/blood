// Силовое поле: светится по краю и рябит. Хорошо на шаре.
uniform vec3 tint = vec3(0.3, 0.5, 1.0);
uniform float power = 2.0;

void surface(inout Surface s)
{
    float rim = pow(1.0 - abs(dot(s.normal, s.view)), 2.5);
    float cells = noise(s.local * 14.0 + vec3(0.0, TIME * 0.8, 0.0));
    s.color = tint * 0.1;
    s.glow = tint * (rim * power + smoothstep(0.7, 0.9, cells) * 0.6);
    s.alpha = clamp(rim * 0.9 + 0.06 + smoothstep(0.7, 0.9, cells) * 0.2, 0.0, 1.0);
}
