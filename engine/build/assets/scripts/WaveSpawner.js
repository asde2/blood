// Волны врагов: каждая больше прошлой. Нужна заготовка врага с меткой Enemy.
export let enemy = "Враг";
export let first = 3;
export let more = 2;
export let radius = 12;
let wave = 0;
let left = 0;

function Update() {
    const alive = GameObject.Count("Enemy");
    UI.Text(Screen.width / 2 - 60, 20, `Волна ${wave}, врагов: ${alive + left}`, 22);
    if (alive == 0 && left == 0) {
        wave++;
        left = first + more * (wave - 1);
        UI.Message(`Волна ${wave}`, 2.5);
        Records.Add("волны", "Ты", wave);
        for (let i = 0; i < left; i++) setTimeout(Spawn, 2500 + i * 500);
    }
}

function Spawn() {
    left--;
    const a = Random.Range(0, 360) * Mathf.Deg2Rad;
    const p = transform.position + new Vector3(Mathf.Cos(a), 0, Mathf.Sin(a)) * radius;
    Effects.Play("Телепорт", p);
    Instantiate(enemy, p + Vector3.up);
}
