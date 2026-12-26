// Для спрайтов: цветной контур вокруг картинки.
uniform vec3 line = vec3(1.0, 0.9, 0.2);
uniform float width = 0.02;

void surface(inout Surface s)
{
    float a = 0.0;
    for (int i = 0; i < 8; i++)
    {
        float k = float(i) * 0.7854;
        a = max(a, picture(clamp(s.uv + vec2(cos(k), sin(k)) * width, 0.0, 1.0)).a);
    }
    if (s.alpha < 0.5 && a > 0.5)
    {
        s.color = line;
        s.alpha = 1.0;
    }
}
