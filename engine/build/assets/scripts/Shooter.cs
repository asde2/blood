// Стреляет в объект с меткой Player каждые несколько секунд.
// Нужна заготовка с именем как в bullet и скриптом Bullet.cs.
public string bullet = "Пуля";
public float every = 3;
public float sees = 15;

void Start()
{
    InvokeRepeating("Shoot", every, every);
}

void Update()
{
    var player = GameObject.FindWithTag("Player");
    if (player != null) transform.LookAt(player);
}

void Shoot()
{
    var player = GameObject.FindWithTag("Player");
    if (player == null || Vector3.Distance(transform.position, player.position) > sees) return;
    var b = Instantiate(bullet, transform.position + transform.forward * 1.5f);
    b.transform.LookAt(player);
    Sound.Play("jump");
}
