// Ходит по кругу между точками. Точки: дети группы с именем из path.
// Физика: «Ходит», модель robot.glb.
public string path = "Путь";
public float speed = 1.6f;
public float wait = 1.5f;

List<Vector3> points = new List<Vector3>();
int next = 0;
float left = 0;

void Start()
{
    var group = GameObject.Find(path);
    if (group == null) return;
    foreach (var p in group.transform) points.Add(p.position);
}

void Update()
{
    if (points.Count == 0) return;
    Vector3 way = points[next] - transform.position;
    way.y = 0;

    if (left > 0)
    {
        left -= Time.deltaTime;
        CrossFade("Idle", 0.25f);
        return;
    }
    if (way.magnitude < 0.2f)
    {
        next = (next + 1) % points.Count;
        left = wait;
        return;
    }
    transform.LookAt(transform.position + way);
    Move(way.normalized * speed);
    CrossFade("Walk", 0.25f);
}
