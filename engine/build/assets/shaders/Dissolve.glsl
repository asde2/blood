// Объект сгорает и пропадает. Из скрипта: transform.SetFloat("amount", 0.5f);
uniform float amount = 0.35;
uniform float scale = 6.0;
uniform vec3 fire = vec3(1.0, 0.45, 0.1);

void surface(inout Surface s)
{
    float n = noise(s.local * scale) * 0.65 + noise(s.local * scale * 2.7) * 0.35;
    if (n < amount) discard;
    s.glow += fire * 4.0 * (1.0 - smoothstep(0.0, 0.06, n - amount));
}
