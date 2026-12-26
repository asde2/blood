// Сеть полностью вручную: движок только соединяет игроков и носит сообщения.
// Свою фигурку двигаем сами, чужие ставим туда, куда сказали их хозяева.
// Повесь на пустой объект. В сцене нужна заготовка с именем из поля figure.
export let figure = "Фигурка";
export let speed = 6;
export let sends = 20;    // сколько раз в секунду говорить, где я
export let border = 19;   // дальше этого хозяин игры не пускает

let people = {};          // номер игрока: { body, goal }
let wait = 0;
let address = "127.0.0.1";

function Start() {
    Network.Manual();
    Network.On("где", (place, from) => { if (people[from]) people[from].goal = place; });
    Network.On("бум", place => Effects.Play("Искры", place));
}

function OnConnected() { for (const id of Network.players) Add(id); }
function OnPlayerJoined(id) { Add(id); }
function OnPlayerLeft(id) { Remove(id); }

function OnDisconnected(why) {
    for (const id of Object.keys(people)) Remove(id);
    if (why) UI.Message(why);
}

function Add(id) {
    if (people[id]) return;
    const body = Instantiate(figure, new Vector3(id * 1.5 - 3, 0.6, 0));
    body.color = Color.HSV(id * 0.17 % 1, 0.7, 1);
    people[id] = { body: body, goal: body.position };
}

function Remove(id) {
    if (!people[id]) return;
    Destroy(people[id].body);
    delete people[id];
}

function Update() {
    if (!Network.isConnected) return ShowMenu();
    const me = people[Network.id];
    if (!me) return;

    const way = new Vector3(Input.GetAxis("Horizontal"), 0, -Input.GetAxis("Vertical"));
    me.body.position += way * speed * Time.deltaTime;
    if (Input.GetKeyDown("space")) {
        Effects.Play("Искры", me.body.position);
        Network.Send("бум", me.body.position);
    }

    // Своё место шлём быстрыми сообщениями: если одно потеряется, следующее уже в пути.
    wait -= Time.deltaTime;
    if (wait <= 0) {
        wait = 1 / sends;
        Network.SendFast("где", me.body.position);
    }

    // Чужих плавно ведём к последнему известному месту.
    for (const id of Object.keys(people)) {
        if (id == Network.id) continue;
        const it = people[id];
        it.body.position = Vector3.Lerp(it.body.position, it.goal, Math.min(1, 12 * Time.deltaTime));
    }
    UI.Text(20, Screen.height - 34, `Игроков: ${Network.players.length}   WASD: идти   Пробел: искры`, 16, Color.white);
}

function ShowMenu() {
    if (UI.Button(20, 20, 200, 40, "Создать игру")) Network.Host();
    address = UI.Field(20, 70, 200, 40, address);
    if (UI.Button(20, 120, 200, 40, "Войти")) Network.Join(address);
    UI.Text(20, 170, Network.status);
}

// Последнее слово за хозяином игры: кто ушёл за край, того сообщения дальше не идут.
function AllowMessage(name, value) {
    if (name != "где") return true;
    return Math.abs(value.x) < border && Math.abs(value.z) < border;
}
