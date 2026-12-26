// Вода: волны, прозрачность, пена на гребнях. Лучше на широком плоском кубе или шаре.
uniform float speed = 1.0;
uniform float height = 0.12;
uniform vec3 deep = vec3(0.02, 0.16, 0.30);
uniform vec3 shallow = vec3(0.10, 0.55, 0.62);

float wave(vec2 p)
{
    float t = TIME * speed;
    return sin(p.x * 1.3 + t) * 0.5 + sin(p.y * 1.7 - t * 1.2) * 0.35 + (noise(p * 1.5 + t * 0.4) - 0.5) * 0.9;
}

void vertex(inout Vertex v)
{
    if (v.local.y > 0.0) v.position.y += wave(v.position.xz) * height;
}

void surface(inout Surface s)
{
    vec2 p = s.position.xz;
    float e = 0.06;
    float h = wave(p);
    vec3 ripple = vec3(h - wave(p + vec2(e, 0.0)), e * 5.0, h - wave(p + vec2(0.0, e)));
    if (s.normal.y > 0.5) s.normal = normalize(ripple);
    float rim = pow(1.0 - max(dot(s.normal, s.view), 0.0), 3.0);
    s.color = mix(deep, shallow, clamp(h * 0.5 + 0.5, 0.0, 1.0));
    s.color = mix(s.color, vec3(1.0), smoothstep(0.75, 1.1, h + noise(p * 6.0 + TIME) * 0.35) * 0.6);
    s.shine = 0.9;
    s.alpha = mix(0.72, 0.97, rim);
}
