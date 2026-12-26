// Готовое меню для игры по сети. Повесь на любой объект сцены.
// Игроку поставь «По сети: игрок», общим вещам «По сети: общий».
export let maxPlayers = 8;

let address = "";
let password = "";   // пусто: пускать всех
let open = true;
let find = 0;

function Update() {
    if (Network.isConnected) {
        const text = Network.isHost ? `Твой адрес: ${Network.address}   Игроков: ${Network.players.length}` : `Игроков: ${Network.players.length}   Пинг: ${Math.round(Network.ping)}`;
        UI.Text(20, Screen.height - 34, text + "   M: меню", 16, Color.white);
        if (Input.GetKeyDown("m") || Input.GetKeyDown("pad start")) SetOpen(!open);
        if (!open) return;
        const x = Screen.width / 2 - 150;
        const y = Screen.height / 2 - 60;
        UI.Box(x - 20, y - 20, 340, 134);
        if (UI.Button(x, y, 300, 42, "Продолжить")) SetOpen(false);
        if (UI.Button(x, y + 52, 300, 42, Network.isHost ? "Закрыть игру" : "Отключиться")) Network.Leave();
        return;
    }

    if (!open) {
        UI.Text(20, Screen.height - 34, "M: играть по сети", 16, Color.white);
        if (Input.GetKeyDown("m") || Input.GetKeyDown("pad start")) SetOpen(true);
        return;
    }
    if (Cursor.visible == false) Cursor.visible = true;

    // Игры в локальной сети находятся сами.
    find -= Time.deltaTime;
    if (find <= 0) {
        Network.Find();
        find = 1.5;
    }

    const w = 380;
    const x = (Screen.width - w) / 2;
    let y = Screen.height / 2 - 220;
    UI.Box(x - 24, y - 24, w + 48, 480);
    UI.Text(x, y, "Игра по сети", 30);
    y += 54;
    if (UI.Button(x, y, w, 42, "Создать игру")) Network.Host(password, maxPlayers);
    y += 54;

    // Один пароль и для своей игры, и чтобы войти к другу.
    UI.Text(x, y + 9, "Пароль", 18, Color.gray);
    password = UI.Field(x + 90, y, w - 90, 36, password, 30);
    y += 50;

    UI.Text(x, y, "Адрес друга", 18, Color.gray);
    y += 26;
    address = UI.Field(x, y, w - 130, 42, address, 40);
    if (UI.Button(x + w - 120, y, 120, 42, "Войти") && address != "") Network.Join(address, password);
    y += 60;

    const games = Network.games;
    UI.Text(x, y, games.length > 0 ? "Игры рядом" : "Игр рядом пока нет", 18, Color.gray);
    y += 28;
    for (let i = 0; i < games.length && i < 2; i++) {
        if (UI.Button(x, y, w, 36, `${games[i].address}   игроков: ${games[i].players}`)) Network.Join(games[i].address, password);
        y += 42;
    }
    if (UI.Button(x, Screen.height / 2 + 182, w, 34, "Играть одному (M: меню)")) SetOpen(false);
    if (Network.status != "") UI.Text(x, Screen.height / 2 + 226, Network.status, 16, Color.yellow);
}

function SetOpen(on) {
    open = on;
    Cursor.visible = on;
}

function OnConnected() {
    SetOpen(false);
}

function OnPlayerJoined(id) {
    UI.Message(`Игрок ${id} вошёл`);
}

function OnPlayerLeft(id) {
    UI.Message(`Игрок ${id} вышел`);
}

function OnDisconnected(why) {
    if (why != "") UI.Message(why, 5);
    SetOpen(true);
}
