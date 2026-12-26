// Робот-мишень с хитбоксами «Голова», «Тело», «Ноги». Возвращается через несколько секунд.
export let health = 5;
export let returns = 4;
let left = 0;
let text = "";
let until = 0;

function Start() {
    left = health;
}

// Вызывает стрелок.
function TakeHit(power, where) {
    left -= power;
    text = `${where} -${power}`;
    until = Time.time + 0.7;
    if (left > 0) return;
    Effects.Play("Взрыв", transform.position, 0.7);
    transform.position += new Vector3(0, -50, 0);
    left = health;
    Invoke("Back", returns);
}

function Back() {
    transform.position += new Vector3(0, 50, 0);
    PlayEffect("Телепорт");
}

function Update() {
    if (Time.time > until) return;
    const p = Camera.main.WorldToScreenPoint(HitboxPosition("Голова") + new Vector3(0, 0.5, 0));
    if (p.z > 0) UI.Text(p.x - 40, p.y, text, 22, new Vector3(1, 0.8, 0.3));
}
