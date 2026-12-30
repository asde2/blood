// Погода и физика на цифрах. 1 ясно, 2 дождь, 3 гроза, 4 снег, 5 сильный ветер, 6 меняет вид физики, 7 бросает предметы.
export let seconds = 6;
let strong = false;

function Update() {
    const kinds = ["clear", "rain", "storm", "snow"];
    for (let i = 0; i < 4; i++) if (Input.GetKeyDown(String(i + 1))) World.SetWeather(kinds[i], 1, seconds);
    if (Input.GetKeyDown("5")) { strong = !strong; World.wind = strong ? 4 : 1; }
    if (Input.GetKeyDown("6")) World.physics = World.physics == "life" ? "game" : World.physics == "game" ? "cartoon" : "life";
    if (Input.GetKeyDown("7")) for (let i = 0; i < 6; i++) {
        const place = Camera.main.transform.position + Camera.main.transform.forward * 7 + new Vector3(Random.Range(-3, 3), 4 + i, Random.Range(-2, 2));
        const b = GameObject.Create(i % 2 ? "Cube" : "Sphere", place, { name: "Предмет", scale: Random.Range(0.5, 1), color: Color.HSVToRGB(Random.value, 0.6, 0.9), body: "dynamic" });
        b.madeOf = ["wood", "rubber", "stone", "cardboard", "metal", "plastic"][i];
        Destroy(b, 25);
    }
    const kindName = { life: "как в жизни", game: "игровая", cartoon: "мультяшная" }[World.physics];
    const blow = World.WindAt(Camera.main.transform.position).magnitude;
    UI.Text(20, 20, `Ветер ${blow.toFixed(1)} м/с   мокро ${Math.round(World.wetness * 100)}%   снег ${Math.round(World.snowCover * 100)}%   физика ${kindName}`, 20);
    UI.Text(20, Screen.height - 40, "1 ясно   2 дождь   3 гроза   4 снег   5 ветер   6 физика   7 предметы", 18);
}
