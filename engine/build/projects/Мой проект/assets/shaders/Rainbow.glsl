// Переливается всеми цветами.
uniform float speed = 0.3;
uniform float stripes = 0.4;

void surface(inout Surface s)
{
    float t = s.position.x * stripes + s.position.y * stripes + TIME * speed;
    s.color *= 0.5 + 0.5 * cos(6.2832 * (t + vec3(0.0, 0.33, 0.67)));
}
