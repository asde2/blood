// Монета: качается, а когда её берут, подпрыгивает и исчезает.
let taken = false;

function Start() {
    Tween.PingPong(Tween.Move(gameObject, transform.position + Vector3.up * 0.35, 0.9));
}

function Update() {
    transform.Rotate(0, 0, 140 * Time.deltaTime);
}

function OnTriggerEnter(other) {
    if (taken || !other.CompareTag("Player")) return;
    taken = true;
    other.coins += 1;
    Sound.Play("coin");
    Tween.Move(gameObject, transform.position + Vector3.up * 1.5, 0.35, "out");
    Tween.Scale(gameObject, 0.05, 0.35, "in", () => Destroy(gameObject));
}
