// Дверь, которая ждёт сигнал и плавно уезжает вниз.
export let signal = "открыть";

function Start() {
    Events.On(signal, () => {
        Tween.Move(gameObject, transform.position + Vector3.down * 2.3, 1.2, "inOut");
    });
}
