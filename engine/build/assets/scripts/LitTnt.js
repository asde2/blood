// Подожжённая взрывчатка: мигает и делает яму. Соседняя взрывчатка загорается тоже.
export let wait = 2.5;
export let radius = 3.6;
let base = 1;

function Start() {
    base = transform.localScale.x;
    Invoke("Blow", wait);
}

function Update() {
    const k = Mathf.Sin(Time.time * 14) > 0 ? 1 : 0;
    gameObject.glow = k * 0.8;
    transform.localScale = Vector3.one * base * (1 + k * 0.04);
}

function Blow() {
    const place = transform.position;
    for (const b of Blocks.Explode(place, radius)) {
        if (b.block == "tnt") GameObject.Create("Cube", b.position, { scale: 0.98, body: "Dynamic", sprite: "block_tnt_side.png", tile: 0, script: "LitTnt", fields: { wait: Random.Range(0.2, 0.7) } });
    }
    Effects.Play("Взрыв", place, 1.6);
    Sound.PlayAt("hit", place, 60);
    Screen.Shake(1, 0.5);
    for (const other of Physics.OverlapSphere(place, radius + 2)) if (other != gameObject) other.SendMessage("TakeHit", 10);
    Physics.Explode(place, radius + 2, 12);
    Destroy(gameObject);
}
