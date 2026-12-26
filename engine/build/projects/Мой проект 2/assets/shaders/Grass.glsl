// Ветер: качает верх объекта, низ стоит на месте. Для деревьев, травы, флагов.
uniform float power = 0.25;
uniform float speed = 1.5;

void vertex(inout Vertex v)
{
    float top = v.local.y + 0.5;
    float gust = sin(TIME * speed + v.position.x * 0.6) + 0.6 * sin(TIME * speed * 2.3 + v.position.z);
    v.position.x += gust * power * top * top;
    v.position.z += gust * power * 0.4 * top * top;
}
