// Бомба-заготовка: пульсирует, а рядом с игроком взрывается.
export let size = 0.8;

function Update() {
    transform.localScale = Vector3.one * (size + Mathf.PingPong(Time.time * 0.4, 0.15));
}

function OnTriggerEnter(other) {
    if (!other.CompareTag("Player")) return;
    Events.Emit("бомба");
    Effects.Play("Взрыв", transform.position, 0.6);
    Sound.PlayAt("stomp", transform.position, 30);
    Destroy(gameObject);
}
