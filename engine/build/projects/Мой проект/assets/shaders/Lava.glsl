// Лава: тёмная корка и светящиеся трещины. Яркое даёт ореол.
uniform float speed = 0.25;
uniform float scale = 1.2;
uniform vec3 hot = vec3(1.0, 0.35, 0.05);

void surface(inout Surface s)
{
    vec2 p = s.position.xz * scale + s.position.y;
    vec2 flow = vec2(clouds(p + TIME * speed), clouds(p + 7.0 - TIME * speed));
    float n = clouds(p + flow * 2.0);
    float crack = 1.0 - smoothstep(0.0, 0.16, abs(n - 0.5));
    s.color = mix(vec3(0.10, 0.05, 0.04), vec3(0.22, 0.10, 0.07), n);
    s.shine = 0.15;
    s.glow = hot * (crack * 3.5 + smoothstep(0.62, 0.85, n) * 2.0);
}
