// Монетка-заготовка: лежит в файле assets/prefabs/Монетка.json.
function Update() {
    transform.Rotate(0, 150 * Time.deltaTime, 0);
}

function OnTriggerEnter(other) {
    if (!other.CompareTag("Player")) return;
    Events.Emit("монета");
    Destroy(gameObject);
}
