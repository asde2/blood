// Кот на карте плиток: бегает, копает и строит. Физика: «Ходит».
// A, D: идти, пробел: прыжок, левая кнопка мыши: копать, правая: поставить ящик.
export let speed = 6
export let jump = 2.4
export let reach = 5
export let map = "Земля"
export let health = 3
export let coins = 0

const CRATE = 6
const WATER = 4
let crates = 5
let home = null
let safe = 0
let ground = null

function Start() {
    home = transform.position
    ground = GameObject.Find(map)
}

function Update() {
    const x = Input.GetAxis("Horizontal")
    const swims = ground.GetTile(CellHere()) == WATER
    Move(new Vector3(x * (swims ? speed / 2 : speed), 0, 0))
    if (x != 0) transform.flipX = x < 0
    if (Input.GetKeyDown(KeyCode.Space)) Jump(jump)
    if (swims && Input.GetKey(KeyCode.Space)) transform.velocity = new Vector3(transform.velocity.x, 4, 0)

    Work()

    if (transform.position.y < -30) Back()
    UI.Text(20, 20, `Жизни: ${health}   Монеты: ${coins}   Ящики: ${crates}`)
    UI.Text(20, 46, "A, D, пробел   Левая кнопка: копать   Правая: поставить ящик", 16)
}

function CellHere() {
    return ground.WorldToCell(transform.position)
}

// Луч от кота к мыши: что он встретит первым, то и копаем.
function Work() {
    const mouse = Camera.main.ScreenToWorldPoint(Input.mousePosition)
    const way = mouse - transform.position
    way.z = 0
    if (way.magnitude < 0.1) return
    const far = Math.min(way.magnitude, reach)
    const hit = Physics.Raycast(transform.position, way, far, "Ground")
    const end = hit ? hit.point : transform.position + way.normalized * far
    Debug.DrawLine(transform.position, end, hit ? Color.yellow : Color.white)

    if (hit && Input.GetMouseButtonDown(0)) {
        // Чуть глубже, чтобы попасть в саму плитку, а не на её край.
        const cell = ground.WorldToCell(hit.point - hit.normal * 0.1)
        if (ground.GetTile(cell) == CRATE) crates++
        ground.SetTile(cell, -1)
        Sound.Play("step")
    }
    if (Input.GetMouseButtonDown(1) && crates > 0) {
        const cell = ground.WorldToCell(transform.position + way.normalized * far)
        const free = !ground.IsSolid(cell) && !Physics.CheckSphere(ground.CellToWorld(cell), 0.45, "Player")
        if (free && cell != CellHere()) {
            ground.SetTile(cell, CRATE)
            crates--
        }
    }
}

function Hurt() {
    if (Time.time < safe) return
    safe = Time.time + 1.3
    health--
    Sound.Play("hurt")
    if (health <= 0) Game.Restart()
}

function Back() {
    transform.position = home
    transform.velocity = Vector3.zero
    Hurt()
}
