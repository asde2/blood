// Монета. Физика: «Сквозной». Собирает объект с меткой Player,
// у которого в скрипте есть public int coins.
public float spin = 150;

void Update()
{
    transform.Rotate(0, spin * Time.deltaTime, 0);
}

void OnTriggerEnter(Collider other)
{
    if (!other.CompareTag("Player")) return;
    other.coins += 1;
    Sound.Play("coin");
    Destroy(gameObject);
}
