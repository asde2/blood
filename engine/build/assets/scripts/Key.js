// Ключ. Физика: «Сквозной». Прибавляет keys объекту с меткой Player.
function Update() {
    transform.Rotate(0, 120 * Time.deltaTime, 0);
}

function OnTriggerEnter(other) {
    if (!other.CompareTag("Player")) return;
    other.keys += 1;
    Sound.Play("key");
    Destroy(gameObject);
}
