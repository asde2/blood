// Преследователь: сам находит дорогу. Физика объекта: «Ходит».
// Гуляет рядом со своим местом, а увидев объект с меткой Player, гонится за ним в обход стен.
export let speed = 2;
export let chaseSpeed = 3.6;
export let sight = 11;
export let walkAround = 6;
let player = null;
let home = null;
let goal = null;
let changeAt = 0;
let angryUntil = 0;

function Start() {
    player = GameObject.FindWithTag("Player");
    home = transform.position;
    goal = home;
}

function Update() {
    if (player != null && Sees()) {
        if (Time.time > angryUntil) {
            Sound.Play("hurt");
            Events.Emit("заметили", gameObject);
        }
        angryUntil = Time.time + 3;
    }

    if (Time.time < angryUntil) {
        // MoveTo ведёт к цели и отвечает true, когда дошёл.
        if (MoveTo(player, chaseSpeed, 1.1)) player.Hurt();
    } else if (MoveTo(goal, speed) || Time.time > changeAt) {
        goal = home + new Vector3(Random.Range(-walkAround, walkAround), 0, Random.Range(-walkAround, walkAround));
        changeAt = Time.time + 6;
    }

    const way = rigidbody.velocity;
    way.y = 0;
    const moves = way.magnitude > 0.3;
    if (moves) transform.LookAt(transform.position + way);
    CrossFade(moves ? "Run" : "Idle", 0.15);
}

function Sees() {
    if (Vector3.Distance(transform.position, player.position) > sight) return false;
    const hit = Physics.Linecast(transform.position, player.position);
    return hit == null || hit.gameObject == player;
}
