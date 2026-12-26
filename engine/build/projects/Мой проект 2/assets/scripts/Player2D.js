// Платформер, вид сбоку. Физика объекта: «Ходит». A, D и пробел.
export let speed = 5;
export let jump = 2;
export let health = 3;
export let coins = 0;
export let keys = 0;
let home = new Vector3(0, 0, 0);
let safe = 0;

function Start() {
    home = transform.position;
}

function Update() {
    const x = Input.GetAxis("Horizontal");
    Move(new Vector3(x * speed, 0, 0));
    if (x != 0) transform.flipX = x < 0;
    if (Input.GetKeyDown(KeyCode.Space)) Jump(jump);

    if (transform.position.y < -10) {
        transform.position = home;
        rigidbody.velocity = Vector3.zero;
        Hurt();
    }
    UI.Text(20, 20, `Жизни: ${health}   Монеты: ${coins}`);
}

function Hurt() {
    if (Time.time < safe) return;
    safe = Time.time + 1.3;
    health--;
    Sound.Play("hurt");
    if (health <= 0) Game.Restart();
}
