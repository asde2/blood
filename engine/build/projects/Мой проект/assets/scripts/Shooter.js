// Стреляет в объект с меткой Player каждые несколько секунд.
// Нужна заготовка с именем как в bullet и скриптом Bullet.js.
export let bullet = "Пуля";
export let every = 3;
export let sees = 15;

function Start() {
    InvokeRepeating("Shoot", every, every);
}

function Update() {
    let player = GameObject.FindWithTag("Player");
    if (player != null) transform.LookAt(player);
}

function Shoot() {
    const player = GameObject.FindWithTag("Player");
    if (player == null || Vector3.Distance(transform.position, player.position) > sees) return;
    const b = Instantiate(bullet, transform.position + transform.forward * 1.5);
    b.transform.LookAt(player);
    Sound.Play("jump");
}
