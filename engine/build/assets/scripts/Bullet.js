// Летит вперёд и пропадает. Физика: «Сквозной».
export let speed = 10;

function Start() {
    rigidbody.velocity = transform.forward * speed;
    Destroy(gameObject, 5);
}

function OnTriggerEnter(other) {
    if (other.CompareTag("Player")) other.Hurt();
    if (!other.CompareTag("Enemy")) Destroy(gameObject);
}
