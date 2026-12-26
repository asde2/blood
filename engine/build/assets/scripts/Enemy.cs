// Враг. Физика: «Ходит». Идёт к объекту с меткой Player и бьёт его.
// Если прыгнуть на врага сверху, он пропадает.
public float speed = 2.5;
public float sees = 8;

void Update()
{
    var player = GameObject.FindWithTag("Player");
    if (player == null) return;
    Vector3 dir = player.position - transform.position;
    if (dir.magnitude < sees)
        Move(dir.normalized * speed);
}

void OnTriggerStay(Collider other)
{
    if (!other.CompareTag("Player")) return;
    if (other.position.y > transform.position.y + transform.localScale.y * 0.6f)
    {
        other.velocity = Vector3.up * 6;
        Sound.Play("stomp");
        Destroy(gameObject);
    }
    else
    {
        other.Hurt();
    }
}
