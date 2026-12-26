// Платформер, вид сбоку. Физика объекта: «Ходит». A, D и пробел.
public float speed = 5;
public float jump = 2;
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
    float x = Input.GetAxis("Horizontal");
    Move(new Vector3(x * speed, 0, 0));
    if (x != 0) transform.flipX = x < 0;
    if (Input.GetKeyDown(KeyCode.Space)) Jump(jump);

    if (transform.position.y < -10)
    {
        transform.position = home;
        rigidbody.velocity = Vector3.zero;
        Hurt();
    }
    UI.Text(20, 20, $"Жизни: {health}   Монеты: {coins}");
}

void Hurt()
{
    if (Time.time < safe) return;
    safe = Time.time + 1.3f;
    health--;
    Sound.Play("hurt");
    if (health <= 0) Game.Restart();
}
