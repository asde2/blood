// Летит вперёд и пропадает. Физика: «Сквозной».
public float speed = 10;

void Start()
{
    rigidbody.velocity = transform.forward * speed;
    Destroy(gameObject, 5);
}

void OnTriggerEnter(Collider other)
{
    if (other.CompareTag("Player")) other.Hurt();
    if (!other.CompareTag("Enemy")) Destroy(gameObject);
}
