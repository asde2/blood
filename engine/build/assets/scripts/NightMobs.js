// Ночью и в пещерах рядом с игроком появляются враги. Повесь на любой объект, в mob перетащи заготовку.
export let mob = "Ночной робот";
export let most = 6;
export let every = 4;

function Update() {
    if (!Time.Ready("враги", every) || GameObject.Count("Enemy") >= most) return;
    const player = GameObject.FindWithTag("Player");
    if (!player) return;
    for (let i = 0; i < 12; i++) {
        const a = Random.Range(0, 6.28);
        const d = Random.Range(12, 26);
        const place = player.position + new Vector3(Mathf.Cos(a) * d, Random.Range(-6, 8), Mathf.Sin(a) * d);
        // Нужны темнота, пол под ногами и место для головы.
        if (Blocks.IsSolid(place) || Blocks.IsSolid(place + Vector3.up) || !Blocks.IsSolid(place - Vector3.up)) continue;
        if (Blocks.InWater(place) || Blocks.Light(place) > 5) continue;
        Instantiate(mob, Blocks.Cell(place) + Vector3.up * 0.4);
        return;
    }
}
