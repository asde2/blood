// Лампа мигает, как старая. Повесь на лампу или прожектор.
export let least = 0.4;
export let speed = 9;
let power = 1;

function Start() {
    power = gameObject.intensity;
}

function Update() {
    const n = Mathf.PerlinNoise(Time.time * speed, transform.position.x + transform.position.z);
    // Иногда гаснет совсем.
    gameObject.intensity = n < 0.2 ? 0 : power * Mathf.Lerp(least, 1, n);
}
