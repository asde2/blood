// Пружина подбрасывает того, кто на неё встал.
export let power = 13;

function OnTriggerEnter(other) {
    if (other.CompareTag("Player")) {
        other.velocity = Vector3.up * power;
        Sound.Play("spring");
    }
}
