// Монета. Физика: «Сквозной». Собирает объект с меткой Player,
// у которого в скрипте есть export let coins.
export let spin = 150;

function Update() {
    transform.Rotate(0, spin * Time.deltaTime, 0);
}

function OnTriggerEnter(other) {
    if (!other.CompareTag("Player")) return;
    other.coins += 1;
    Sound.Play("coin");
    Destroy(gameObject);
}
