// Летит к объекту с меткой Player, если он близко. Физика: «Сквозной».
public float sees = 10;
public float speed = 2.5;

void Update()
{
    var player = GameObject.FindWithTag("Player");
    if (player == null) return;
    if (Vector3.Distance(transform.position, player.position) < sees)
    {
        transform.LookAt(player);
        transform.position = Vector3.MoveTowards(transform.position, player.position, speed * Time.deltaTime);
    }
}

void OnTriggerEnter(Collider other)
{
    if (other.CompareTag("Player")) other.Hurt();
}
