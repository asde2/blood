// Робот, который падает от пули или взрыва, а потом встаёт. Физика: «Ходит», модель с костями.
export let wait = 4;
let down = false;

function TakeHit(much) {
    if (down) return;
    down = true;
    UI.Popup("-" + much, gameObject, Color.red);
    const player = GameObject.FindWithTag("Player");
    const away = player == null ? Vector3.zero : (transform.position - player.position).normalized;
    gameObject.Ragdoll(away * 5 + Vector3.up * 2);
    Invoke("Up", wait);
}

function Up() {
    down = false;
    gameObject.Ragdoll(false);
}
