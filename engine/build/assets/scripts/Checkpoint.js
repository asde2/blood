// Точка сохранения: игрок вернётся сюда, если упадёт. Физика: «Сквозной».
export let fall = -15;
let used = false;

function OnTriggerEnter(other) {
    if (used || !other.CompareTag("Player")) return;
    used = true;
    Save.Set("точка", transform.position);
    UI.Message("Точка сохранения", 2);
    Effects.Play("Магия", transform.position);
    Sound.Play("key");
}

function Update() {
    // Проверяет только одна точка, чтобы не возвращать игрока дважды.
    if (GameObject.Find(name) != gameObject) return;
    const player = GameObject.FindWithTag("Player");
    if (player == null || player.position.y > fall) return;
    const place = Save.Get("точка", transform.position);
    player.position = place + Vector3.up * 1.5;
    player.rigidbody.velocity = Vector3.zero;
    Screen.Flash(Color.black, 0.6);
}
