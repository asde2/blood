// Ключ. Физика: «Сквозной». Прибавляет keys объекту с меткой Player.
void Update()
{
    transform.Rotate(0, 120 * Time.deltaTime, 0);
}

void OnTriggerEnter(Collider other)
{
    if (!other.CompareTag("Player")) return;
    other.keys += 1;
    Sound.Play("key");
    Destroy(gameObject);
}
