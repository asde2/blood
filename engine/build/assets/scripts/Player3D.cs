// Ходьба в 3D. Физика объекта: «Ходит». WASD, пробел, Shift: бег.
// Камера: режим «Глаза объекта» или «За спиной», за кем: этот объект.
public float speed = 5;
public float jump = 1.5;
public int health = 3;
public int coins = 0;
public int keys = 0;
Vector3 home;
float safe = 0;

void Start()
{
    home = transform.position;
}

void Update()
{
    var cam = Camera.main.transform;
    Vector3 dir = cam.right * Input.GetAxis("Horizontal") + cam.forward * Input.GetAxis("Vertical");
    dir.y = 0;
    if (dir.magnitude > 0.1f)
    {
        dir = dir.normalized;
        transform.LookAt(transform.position + dir);
        float run = Input.GetKey(KeyCode.LeftShift) ? 1.6f : 1;
        Move(dir * speed * run);
    }
    if (Input.GetKeyDown(KeyCode.Space)) Jump(jump);

    if (transform.position.y < -10)
    {
        transform.position = home;
        rigidbody.velocity = Vector3.zero;
        Hurt();
    }
    UI.Text(20, 20, $"Жизни: {health}   Монеты: {coins}   Ключи: {keys}");
}

void Hurt()
{
    if (Time.time < safe) return;
    safe = Time.time + 1.3f;
    health--;
    Sound.Play("hurt");
    if (health <= 0) Game.Restart();
}
