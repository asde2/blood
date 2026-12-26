// Дверь уезжает вверх, когда подходит Player, у которого хватает ключей.
public int needKeys = 1;
public float near = 3;
Vector3 home;
bool open = false;

void Start()
{
    home = transform.position;
}

void Update()
{
    var player = GameObject.FindWithTag("Player");
    if (!open && player != null && Vector3.Distance(player.position, home + Vector3.down) < near && player.keys >= needKeys)
    {
        open = true;
        Sound.Play("door");
    }
    if (open)
        transform.position = Vector3.MoveTowards(transform.position, home + Vector3.up * transform.localScale.y * 0.96f, 2.5f * Time.deltaTime);
}
