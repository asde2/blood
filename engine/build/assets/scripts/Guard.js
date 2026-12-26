// Сторож с лучами: ходит туда-сюда, не падает с края и бежит к игроку, когда видит его.
// Физика: «Ходит». Подходит для 2D.
export let speed = 1.8
export let sees = 8

let side = 1

function Update() {
    const from = transform.position
    const player = GameObject.FindWithTag("Player")

    // Видит, если между ними нет стены.
    let angry = false
    if (player && Vector3.Distance(from, player.position) < sees) {
        const hit = Physics.Linecast(from, player.position, "Player")
        angry = hit != null
        if (angry) side = Math.sign(player.position.x - from.x)
    }

    // Стена впереди или пустота под ногами: поворот.
    const ahead = Vector3.right * side
    const wall = Physics.Raycast(from, ahead, 0.8)
    const floor = Physics.Raycast(from + ahead * 0.7, Vector3.down, 1.6)
    if (wall || !floor) {
        if (!angry) side = -side
        else return
    }

    transform.flipX = side < 0
    transform.color = angry ? new Color(1, 0.5, 0.5) : Color.white
    Move(ahead * (angry ? speed * 1.7 : speed))
}

function OnTriggerStay(other) {
    if (!other.CompareTag("Player")) return
    if (other.position.y > transform.position.y + 0.6) {
        other.velocity = Vector3.up * 7
        Sound.Play("stomp")
        Destroy(gameObject)
    } else other.Hurt()
}
