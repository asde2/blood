// Своё меню на Escape или Start: пауза, настройки игры, выход. Повесь на любой объект сцены.
// По кнопкам можно ходить крестиком геймпада, A нажимает.
let open = false;

function Update() {
    if (Input.GetKeyDown("escape") || (open && Input.GetKeyDown("pad b"))) Toggle();
    if (!open) return;

    const w = 360;
    const x = (Screen.width - w) / 2;
    let y = Screen.height / 2 - 230;
    UI.Box(0, 0, Screen.width, Screen.height, new Vector3(0, 0, 0), 0.55);
    UI.Box(x - 24, y - 24, w + 48, 480);
    UI.Text(x, y, "Пауза", 34);
    y += 60;
    if (UI.Button(x, y, w, 40, "Продолжить")) Toggle();
    y += 50;

    Settings.sensitivity = UI.Slider(x, y, w, 34, `Чувствительность ${Settings.sensitivity.toFixed(2)}`, Settings.sensitivity, 0.1, 5);
    y += 42;
    Settings.effectsVolume = UI.Slider(x, y, w, 34, "Звуки", Settings.effectsVolume, 0, 1);
    y += 42;
    Settings.musicVolume = UI.Slider(x, y, w, 34, "Музыка", Settings.musicVolume, 0, 1);
    y += 42;

    const levels = ["low", "medium", "high", "ultra"];
    const names = ["Низко", "Средне", "Высоко", "Ультра"];
    for (let i = 0; i < 4; i++) {
        const name = levels[i] == Settings.quality ? `[${names[i]}]` : names[i];
        if (UI.Button(x + i * 91, y, 87, 34, name)) Settings.quality = levels[i];
    }
    y += 42;
    const limit = Settings.fps == 0 ? "без предела" : Settings.fps;
    if (UI.Button(x, y, w, 34, `Предел FPS: ${limit}`)) {
        const steps = [0, 60, 144, 240];
        Settings.fps = steps[(steps.indexOf(Settings.fps) + 1) % 4];
    }
    y += 42;
    // На Steam Deck игра всегда на весь экран.
    if (!Application.isSteamDeck && UI.Button(x, y, w, 34, Settings.fullscreen ? "В окне" : "На весь экран")) Settings.fullscreen = !Settings.fullscreen;
    y += 50;
    if (UI.Button(x, y, w, 40, "Выйти из игры")) Application.Quit();
}

function Toggle() {
    open = !open;
    Time.timeScale = open ? 0 : 1;
    Cursor.visible = open;
}
