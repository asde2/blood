// Погода меняется сама: ясно, облака, дождь, гроза, снег, туман. Повесь на любой объект.
export let every = 40;
export let snow = false;

function Start() {
    Change();
    InvokeRepeating("Change", every, every);
}

function Change() {
    const kinds = snow ? ["clear", "clouds", "snow", "fog"] : ["clear", "clouds", "rain", "storm", "fog"];
    const next = Random.Weighted(kinds, snow ? [3, 2, 4, 1] : [4, 3, 3, 1, 1]);
    World.SetWeather(next, Random.Range(0.6, 1), 8);
    World.wind = next == "storm" ? 2.5 : next == "clear" ? 0.7 : 1.3;
}
