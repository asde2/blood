// Ездит туда и обратно: из начала на (x, y, z) и назад.
// Годится для платформ: они везут тех, кто на них стоит.
public float x = 4;
public float y = 0;
public float z = 0;
public float speed = 2;
Vector3 home;

void Start()
{
    home = transform.position;
}

void Update()
{
    Vector3 way = new Vector3(x, y, z);
    float part = 0.5f - 0.5f * Mathf.Cos(Time.time * speed * Mathf.PI / Mathf.Max(way.magnitude, 0.1f));
    transform.position = home + way * part;
}
