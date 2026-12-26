// Летит к объекту с меткой Player, если он близко. Физика: «Сквозной».
export let sees = 10;
export let speed = 2.5;

function Update() {
    const player = GameObject.FindWithTag("Player");
    if (player == null) return;
    if (Vector3.Distance(transform.position, player.position) < sees) {
        transform.LookAt(player);
        transform.position = Vector3.MoveTowards(transform.position, player.position, speed * Time.deltaTime);
    }
}

function OnTriggerEnter(other) {
    if (other.CompareTag("Player")) other.Hurt();
}
