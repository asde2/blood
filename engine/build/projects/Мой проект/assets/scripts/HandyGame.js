// Собери монеты, пока не кончились жизни. Показывает новые мелочи:
// полоску, картинку, сообщения, вспышку, затемнение, музыку, заготовки из файлов и запоминание объекта.
export let coins = 12;
export let bombs = 6;

let life = 100;
let shown = 100;
let found = 0;
let over = false;
let best = null;

function Start() {
    best = PlayerPrefs.GetObject("handy", { games: 0, coins: 0 });
    best.games++;
    PlayerPrefs.SetObject("handy", best);

    Sound.Music("music", 0.6, 2);
    UI.Message("Игра номер " + best.games + ". Собери все монеты!", 4);

    // Холмы: плавная случайность, цвет по радуге.
    for (let x = -6; x <= 6; x++) {
        for (let z = -6; z <= 6; z++) {
            if (Math.abs(x) < 5 && Math.abs(z) < 5) continue;
            const high = 0.4 + Mathf.PerlinNoise(x * 0.35 + 7, z * 0.35) * 3;
            const block = Instantiate("Столбик", new Vector3(x * 2, high / 2, z * 2));
            block.localScale = new Vector3(1.9, high, 1.9);
            block.color = Color.HSV(0.3 + high * 0.12, 0.45, 0.9);
        }
    }

    // Места перемешаны, поэтому каждый раз всё лежит по-разному.
    let places = [];
    for (let x = -4; x <= 4; x++)
        for (let z = -4; z <= 4; z++)
            if (Math.abs(x) + Math.abs(z) > 1) places.push(new Vector3(x * 2, 0.8, z * 2));
    places = Random.Shuffle(places);
    for (let i = 0; i < coins; i++) Instantiate("Монетка", places[i]);
    for (let i = 0; i < bombs; i++) Instantiate("Бомба", places[coins + i]);

    Events.On("монета", OnCoin);
    Events.On("бомба", OnBomb);
}

function OnCoin() {
    found++;
    // Каждая следующая монета звенит выше.
    Sound.Play("coin", 0.8, 1 + found * 0.06);
    if (found == coins) Finish("Все монеты собраны!");
}

function OnBomb() {
    life -= 25;
    Screen.Flash(Color.red, 0.4);
    Input.Vibrate(0.7, 0.3);
    if (life <= 0) Finish("Жизни кончились");
}

function Finish(text) {
    if (over) return;
    over = true;
    if (found > best.coins) {
        best.coins = found;
        PlayerPrefs.SetObject("handy", best);
        UI.Message("Новый рекорд: " + found, 4);
    }
    UI.Message(text, 4);
    Sound.StopMusic(1.5);
    Sound.Play(life > 0 ? "win" : "lose");
    Invoke("Again", 2.5);
}

function Again() {
    // Экран темнеет, сцена начинается заново, экран светлеет.
    Game.LoadScene("demo10", 1.2);
}

function Update() {
    shown = Mathf.MoveTowards(shown, life, 60 * Time.deltaTime);
    UI.Bar(20, 44, 260, 26, shown / 100, Color.Lerp(Color.red, Color.green, shown / 100), "Жизни " + Math.max(life, 0));
    UI.Image("coin.png", 20, 78, 34);
    UI.Text(62, 80, found + " из " + coins + ", рекорд " + best.coins, 26);
    if (Input.GetKeyDown("m")) Sound.StopMusic();
}
