// Кнопка на полу. Когда на неё наступает Player, говорит всем: "открыть".
// Кто слушает этот сигнал, она не знает, смотри EventDoor.js.
export let signal = "открыть";
let pressed = false;

function OnTriggerEnter(other) {
    if (pressed || !other.CompareTag("Player")) return;
    pressed = true;
    transform.color = new Vector3(0.3, 1, 0.4);
    Tween.Scale(gameObject, new Vector3(1.6, 0.06, 1.6), 0.2);
    Sound.Play("door");
    Events.Emit(signal);
}
