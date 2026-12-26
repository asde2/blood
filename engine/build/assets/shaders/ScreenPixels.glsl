// Для экрана: крупные пиксели и мало цветов.
uniform float size = 5.0;
uniform float colors = 12.0;

vec3 screen(vec3 color, vec2 uv)
{
    vec2 cells = RESOLUTION / size;
    vec3 c = picture((floor(uv * cells) + 0.5) / cells).rgb;
    return floor(c * colors + 0.5) / colors;
}
