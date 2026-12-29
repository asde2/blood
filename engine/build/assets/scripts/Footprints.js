// Следы на земле за тем, кто идёт. Повесь вторым скриптом на игрока или врага.
export let step = 0.8;
export let seconds = 15;
export let size = 0.35;
let last;
let left = false;

function Start() {
    last = transform.position;
}

function Update() {
    if (!gameObject.isGrounded || Vector3.Distance(last, transform.position) < step) return;
    const way = transform.position - last;
    way.y = 0;
    last = transform.position;
    if (way.magnitude < 0.1) return;
    left = !left;
    const side = Vector3.Cross(way.normalized, Vector3.up) * (left ? -0.14 : 0.14);
    const foot = Physics.Raycast(transform.position + side, Vector3.down, 3);
    if (!foot) return;
    const turn = Mathf.Atan2(-way.x, -way.z) * Mathf.Rad2Deg;
    Decal.Put("decal_foot.png", foot.point, foot.normal, size, seconds, Color.white, turn);
}
