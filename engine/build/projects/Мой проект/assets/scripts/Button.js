// Кнопка: Player встал на неё, и объект с именем target исчезает.
export let target = "Стена";
let pressed = false;

function OnTriggerEnter(other) {
    if (pressed || !other.CompareTag("Player")) return;
    pressed = true;
    const wall = GameObject.Find(target);
    if (wall != null) Destroy(wall);
    transform.color = Color.green;
    Sound.Play("door");
}
