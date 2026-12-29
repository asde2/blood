// Вещь, которую берут в инвентарь. Физика: «Сквозной». Показывает инвентарь скрипт BagWindow.js.
export let item = "Ключ";
export let count = 1;
export let picture = "";
export let quest = "";
let start;

function Start() {
    start = transform.position;
}

function Update() {
    transform.Rotate(0, 90 * Time.deltaTime, 0);
    transform.position = start + Vector3.up * Mathf.Sin(Time.time * 2.5) * 0.1;
}

function OnTriggerEnter(other) {
    if (!other.CompareTag("Player")) return;
    if (!Inventory.Add(item, count, picture)) {
        UI.Message("Инвентарь полон", 2);
        return;
    }
    UI.Popup(`+${count} ${item}`, gameObject, Color.yellow);
    if (quest != "" && Quest.Step(quest, count)) UI.Message("Задание выполнено!", 3);
    Sound.Play("coin");
    Destroy(gameObject);
}
