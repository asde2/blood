// Гонка на время. Повесь на финиш, Физика: «Сквозной». Лучшие времена сохраняются.
export let laps = 1;
export let away = 40;
export let table = "гонка";
let time = 0;
let lap = 0;
let over = false;
let outside = false;

function Update() {
    if (!over) time += Time.deltaTime;
    UI.Text(Screen.width / 2 - 50, 20, time.toFixed(2), 34);
    if (laps > 1) UI.Text(Screen.width / 2 - 50, 60, `Круг ${Mathf.Min(lap + 1, laps)} из ${laps}`, 18);
    const player = GameObject.FindWithTag("Player");
    // Круг считается, только если игрок отъехал от финиша.
    if (player != null && gameObject.DistanceTo(player) > away) outside = true;
    if (!over) return;
    let y = 110;
    for (const r of Records.List(table).slice(0, 5)) {
        UI.Text(Screen.width / 2 - 90, y, `${r.name}   ${r.score.toFixed(2)}`, 22);
        y += 30;
    }
}

function OnTriggerEnter(other) {
    if (over || !outside || !other.CompareTag("Player")) return;
    outside = false;
    lap++;
    if (lap < laps) return;
    over = true;
    const place = Records.Add(table, "Ты", time, true);
    UI.Message(place == 1 ? "Новый рекорд!" : `Место: ${place}`, 4);
    Effects.Play("Салют", transform.position + Vector3.up * 3);
}
