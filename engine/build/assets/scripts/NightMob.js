// Ночной враг для мира из блоков: идёт к игроку, запрыгивает на уступы, на свету исчезает. Физика: «Ходит».
export let speed = 2.6;
export let sees = 22;
export let damage = 3;
export let health = 8;
let dead = false;

function Update() {
    if (dead) return;
    const player = Nearest();
    if (!player) { Destroy(gameObject); return; }
    if (Blocks.Light(transform.position + Vector3.up * 0.5) > 11 && Time.Ready("свет", 1)) TakeHit(3);
    const way = player.position - transform.position;
    const high = way.y;
    way.y = 0;
    if (way.magnitude > sees) { CrossFade("Idle", 0.2); return; }
    if (way.magnitude > 1.1) {
        const dir = way.normalized;
        Move(dir * speed);
        gameObject.LookTowards(transform.position + dir, 400);
        CrossFade("Walk", 0.2);
        // Впереди уступ в один блок: запрыгнуть.
        const feet = transform.position - Vector3.up * 0.6 + dir * 0.8;
        if (gameObject.isGrounded && Blocks.IsSolid(feet) && !Blocks.IsSolid(feet + Vector3.up)) Jump(1.35);
    } else {
        CrossFade("Idle", 0.2);
        if (Mathf.Abs(high) < 1.6 && Time.Ready("удар", 1)) player.SendMessage("TakeHit", damage);
    }
}

// Ближайший игрок не дальше 60 метров.
function Nearest() {
    let best = null;
    let far = 60;
    for (const p of GameObject.FindGameObjectsWithTag("Player")) {
        const d = Vector3.Distance(p.position, transform.position);
        if (d < far) { far = d; best = p; }
    }
    return best;
}

function TakeHit(much) {
    if (dead) return;
    health -= much;
    UI.Popup("-" + much, gameObject, Color.red);
    const player = GameObject.FindWithTag("Player");
    if (health > 0) {
        rigidbody.velocity = (transform.position - player.position).normalized * 5 + Vector3.up * 3;
        return;
    }
    dead = true;
    gameObject.tag = "Untagged";
    gameObject.Ragdoll(Vector3.up * 3);
    Invoke("Leave", 3);
}

function Leave() { Destroy(gameObject); }
