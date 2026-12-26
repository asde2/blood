// Враг. Физика: «Ходит». Идёт к объекту с меткой Player и бьёт его.
// Если прыгнуть на врага сверху, он пропадает.
export let speed = 2.5;
export let sees = 8;

function Update() {
    const player = GameObject.FindWithTag("Player");
    if (player == null) return;
    const dir = player.position - transform.position;
    if (dir.magnitude < sees)
        Move(dir.normalized * speed);
}

function OnTriggerStay(other) {
    if (!other.CompareTag("Player")) return;
    if (other.position.y > transform.position.y + transform.localScale.y * 0.6) {
        other.velocity = Vector3.up * 6;
        Sound.Play("stomp");
        Destroy(gameObject);
    } else {
        other.Hurt();
    }
}
