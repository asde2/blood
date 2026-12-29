// Здоровье для игрока и врагов. Урон наносят так: other.SendMessage("TakeHit", 10)
export let health = 100;
export let bar = true;
export let healing = 0;
export let after = "";
let most = 100;

function Start() {
    most = health;
}

function Update() {
    if (healing > 0 && health > 0) health = Mathf.Min(health + healing * Time.deltaTime, most);
    if (!bar) return;
    if (tag == "Player") {
        UI.Bar(20, Screen.height - 50, 240, 26, health / most, Color.red, `${Mathf.Ceil(health)}`);
        return;
    }
    if (health >= most) return;
    const p = Camera.main.WorldToScreenPoint(transform.position + Vector3.up * (transform.localScale.y * 0.5 + 0.4));
    if (p.z > 0) UI.Bar(p.x - 30, p.y - 5, 60, 9, health / most, Color.red);
}

function TakeHit(much) {
    if (health <= 0) return;
    health -= much;
    UI.Popup("-" + much, gameObject, Color.red);
    gameObject.Blink(0.3, 0.06);
    if (tag == "Player") Screen.Flash(Color.red, 0.25);
    if (health > 0) return;
    if (after != "") SceneManager.LoadScene(after, 1.5);
    else if (tag == "Player") SceneManager.LoadScene(Game.scene, 1.5);
    else gameObject.SendMessage("Die");
    if (tag != "Player") Destroy(gameObject, 0.05);
}
