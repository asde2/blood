// Игрок в мире из блоков: копает, строит, собирает и мастерит. Физика: «Ходит», метка Player.
// Камере дай скрипт CameraEyes.js и перетащи этот объект в её поле target.
export let speed = 4.6;
export let jump = 1.3;
export let reach = 5;
// Творческий режим: все блоки сразу, ломаются мигом, урона нет.
export let creative = false;
export let health = 20;

const SIZE = 9;
let slots = [];
let chosen = 0;
let open = false;
let held = null;
let hurt = 0;
let air = 10;
let topY = 0;
let part = 0;
let digging = null;
let home = null;
let skip = 0;
const infos = {};

// Кирки: насколько быстрее они ломают камень.
const TOOLS = {
    pick1: { name: "Деревянная кирка", picture: "item_pick_wood.png", power: 3 },
    pick2: { name: "Каменная кирка", picture: "item_pick_stone.png", power: 5 },
    pick3: { name: "Железная кирка", picture: "item_pick_iron.png", power: 8 },
    pick4: { name: "Алмазная кирка", picture: "item_pick_diamond.png", power: 14 },
};
const HARD = ["stone", "cobble", "coal", "iron", "gold", "diamond", "bricks", "stonebricks", "sandstone", "furnace", "obsidian", "ironblock", "goldblock", "diamondblock"];

// Рецепты: что выходит, сколько, из чего. near: какой блок должен стоять рядом.
const RECIPES = [
    { key: "planks", count: 4, from: { log: 1 } },
    { key: "torch", count: 4, from: { coal: 1, planks: 1 } },
    { key: "bench", count: 1, from: { planks: 4 } },
    { key: "pick1", count: 1, from: { planks: 5 }, near: "bench" },
    { key: "pick2", count: 1, from: { cobble: 5, planks: 2 }, near: "bench" },
    { key: "pick3", count: 1, from: { iron: 5, planks: 2 }, near: "bench" },
    { key: "pick4", count: 1, from: { diamond: 4, planks: 2 }, near: "bench" },
    { key: "furnace", count: 1, from: { cobble: 8 }, near: "bench" },
    { key: "glass", count: 1, from: { sand: 1 }, near: "furnace" },
    { key: "stone", count: 1, from: { cobble: 1 }, near: "furnace" },
    { key: "bricks", count: 2, from: { dirt: 2, sand: 1 }, near: "furnace" },
    { key: "stonebricks", count: 4, from: { stone: 4 }, near: "bench" },
    { key: "lantern", count: 1, from: { glass: 1, torch: 4 }, near: "bench" },
    { key: "shelf", count: 1, from: { planks: 6 }, near: "bench" },
    { key: "white", count: 2, from: { leaves: 4 }, near: "bench" },
    { key: "tnt", count: 1, from: { sand: 4, coal: 4 }, near: "bench" },
];

function Start() {
    for (let i = 0; i < SIZE * 4; i++) slots.push(null);
    if (creative) Blocks.All().slice(0, SIZE * 4).forEach((key, i) => { slots[i] = { key: key, count: 1 }; });
    // Начинаем на земле, а не под ней и не в воздухе.
    let x = 8.5;
    let z = 8.5;
    for (let i = 0; i < 60 && Blocks.Get(new Vector3(x, Blocks.Top(x, z) - 0.5, z)) == "water"; i++) x += 12;
    home = new Vector3(x, Blocks.Top(x, z) + 1, z);
    transform.position = home;
    topY = home.y;
}

function Look(key) {
    if (TOOLS[key]) return TOOLS[key];
    if (!infos[key]) infos[key] = Blocks.Info(key);
    return infos[key];
}

// Кладёт вещи в сумку. Отвечает, сколько не поместилось.
function Give(key, count) {
    for (const s of slots) if (s && s.key == key && !TOOLS[key]) { s.count += count; return 0; }
    const i = slots.findIndex(s => s == null);
    if (i < 0) return count;
    slots[i] = { key: key, count: count };
    return 0;
}

function Have(key) {
    let sum = 0;
    for (const s of slots) if (s && s.key == key) sum += s.count;
    return sum;
}

function Take(key, count) {
    for (let i = 0; i < slots.length && count > 0; i++) {
        const s = slots[i];
        if (!s || s.key != key) continue;
        const n = Mathf.Min(s.count, count);
        s.count -= n;
        count -= n;
        if (s.count <= 0) slots[i] = null;
    }
}

function Update() {
    Walk();
    Live();
    if (Input.GetKeyDown("e") || open && Input.GetKeyDown("escape")) {
        open = !open;
        Cursor.visible = open;
        if (!open && held) { Give(held.key, held.count); held = null; }
    }
    if (open) { DrawBag(); return; }
    if (Input.mouseWheel != 0) chosen = (chosen - Mathf.Sign(Input.mouseWheel) + SIZE) % SIZE;
    for (let i = 0; i < SIZE; i++) if (Input.GetKeyDown(String(i + 1))) chosen = i;
    Hands();
    DrawBar();
    UI.Crosshair(8, Color.white, 3, 2);
}

function Walk() {
    const cam = Camera.main.transform;
    let ahead = cam.forward;
    ahead.y = 0;
    let dir = cam.right * Input.GetAxis("Horizontal") + ahead.normalized * Input.GetAxis("Vertical");
    if (dir.magnitude > 1) dir = dir.normalized;
    if (open) dir = Vector3.zero;
    const fast = Input.GetKey("left shift") ? 1.45 : 1;
    Move(dir * speed * fast);
    if (Input.GetKey("space") && !open && (gameObject.isGrounded || Blocks.InWater(gameObject))) Jump(jump);
}

function Live() {
    const wet = Blocks.InWater(transform.position);
    if (gameObject.isGrounded || wet) {
        const fall = topY - transform.position.y;
        if (fall > 4.5 && !wet) TakeHit(Mathf.Round(fall - 3.5));
        topY = transform.position.y;
    } else topY = Mathf.Max(topY, transform.position.y);
    const eyes = Blocks.Get(Camera.main.transform.position);
    air = eyes == "water" ? air - Time.deltaTime : 10;
    if (air < 0 && Time.Ready("вода", 1)) TakeHit(2);
    if (Blocks.Get(transform.position - Vector3.up * 0.5) == "lava" && Time.Ready("лава", 0.5)) TakeHit(4);
    World.muffle = eyes == "water" ? 0.7 : 0;
    // Силы сами возвращаются.
    if (health < 20 && Time.Ready("лечение", 4)) health++;
    hurt = Mathf.Max(hurt - Time.deltaTime, 0);
    if (transform.position.y < -80) Die();
}

function TakeHit(much) {
    if (creative || hurt > 0) return;
    health -= much;
    hurt = 0.5;
    Screen.Flash(Color.red, 0.25);
    Sound.Play("hurt");
    if (health <= 0) Die();
}

function Die() {
    UI.Message("Ты погиб. Вещи остались при тебе", 3);
    health = 20;
    transform.position = home;
    topY = home.y;
    rigidbody.velocity = Vector3.zero;
}

function Hands() {
    const cam = Camera.main.transform;
    const s = slots[chosen];
    // Сначала враги, потом блоки.
    const foe = Physics.Raycast(cam.position, cam.forward, 3.5, "Enemy");
    const hit = Blocks.Ray(cam.position, cam.forward, reach);
    if (Input.GetMouseButtonDown(0) && foe && (!hit || foe.distance < hit.distance)) {
        foe.gameObject.SendMessage("TakeHit", s && TOOLS[s.key] ? 4 : 2);
        Sound.Play("hit", 0.6);
        return;
    }
    if (!hit) { digging = null; return; }
    Blocks.Outline(hit.position);

    if (Input.GetMouseButton(0) && hit.hard >= 0) {
        if (!digging || Vector3.Distance(digging, hit.position) > 0.1) { digging = hit.position; part = 0; }
        let power = 1;
        if (HARD.includes(hit.block)) power = s && TOOLS[s.key] ? TOOLS[s.key].power : 0.7;
        part += creative ? 1 : Time.deltaTime * power / Mathf.Max(hit.hard, 0.05);
        Blocks.Crack(hit.position, part);
        if (Time.Ready("стук", 0.22)) Sound.PlayAt("step", hit.position, 12, 0.8);
        if (part >= 1 && (!creative || Time.Ready("ломать", 0.15))) {
            const gives = Blocks.Break(hit.position);
            part = 0;
            Effects.Play("Пыль", hit.position, 0.6);
            Sound.PlayAt("hit", hit.position, 14, 0.7);
            if (gives && !creative) Drop(gives, hit.position);
        }
    } else { digging = null; part = 0; }

    if (!Input.GetMouseButtonDown(1)) return;
    if (hit.block == "tnt") {
        Blocks.Set(hit.position, "air");
        GameObject.Create("Cube", hit.position, { scale: 0.98, body: "Dynamic", sprite: "block_tnt_side.png", tile: 0, script: "LitTnt" });
        return;
    }
    if (hit.block == "bench" || hit.block == "furnace") { open = true; Cursor.visible = true; return; }
    if (!s || TOOLS[s.key]) return;
    // Нельзя замуровать себя.
    const d = hit.place - transform.position;
    if (!Look(s.key).plant && Mathf.Abs(d.x) < 0.8 && Mathf.Abs(d.z) < 0.8 && Mathf.Abs(d.y) < 1.4) return;
    if (Look(s.key).plant && !Blocks.IsSolid(hit.place - Vector3.up)) return;
    if (Blocks.Set(hit.place, s.key)) {
        Sound.PlayAt("land", hit.place, 14, 0.7);
        if (!creative) { s.count--; if (s.count <= 0) slots[chosen] = null; }
    }
}

// Маленький кубик, который подбирают.
function Drop(key, place) {
    GameObject.Create("Cube", place, { scale: 0.26, body: "Dynamic", sprite: Look(key).picture, tile: 0, color: Look(key).color, script: "BlockItem", fields: { key: key } });
}

function DrawSlot(x, y, s, bright) {
    UI.Box(x, y, 52, 52, bright ? new Color(0.85, 0.85, 0.85) : new Color(0.05, 0.05, 0.05), bright ? 0.9 : 0.6);
    UI.Box(x + 3, y + 3, 46, 46, new Color(0.16, 0.16, 0.17), 0.85);
    if (!s) return;
    const look = Look(s.key);
    UI.Image(look.picture, x + 8, y + 8, 36, 36, 1, look.color ? look.color : Color.white);
    if (s.count > 1) UI.Text(x + 48 - UI.Width(String(s.count), 17), y + 30, String(s.count), 17);
}

function DrawBar() {
    const x = Screen.width / 2 - SIZE * 28;
    const y = Screen.height - 66;
    for (let i = 0; i < SIZE; i++) DrawSlot(x + i * 56, y, slots[i], i == chosen);
    if (slots[chosen]) {
        const name = Look(slots[chosen].key).name;
        UI.Text(Screen.width / 2 - UI.Width(name, 18) / 2, y - 48, name, 18);
    }
    if (creative) return;
    UI.Bar(x, y - 18, 240, 10, health / 20, new Color(0.86, 0.2, 0.2));
    if (air < 10) UI.Bar(x + SIZE * 56 - 244, y - 18, 240, 10, air / 10, new Color(0.3, 0.6, 0.95));
}

function DrawBag() {
    const w = 980;
    const x = Screen.width / 2 - w / 2;
    const y = Screen.height / 2 - 250;
    UI.Box(x, y, w, 480, new Color(0.03, 0.03, 0.035), 0.92);
    UI.Text(x + 24, y + 18, "Сумка", 26);
    const m = Input.mousePosition;
    const click = Input.GetMouseButtonDown(0);
    let over = "";
    for (let i = 0; i < slots.length; i++) {
        const cx = x + 24 + (i % SIZE) * 56;
        const cy = y + 70 + Mathf.Floor(i / SIZE) * 56 + (i < SIZE ? 0 : 14);
        const hot = m.x >= cx && m.x < cx + 52 && m.y >= cy && m.y < cy + 52;
        DrawSlot(cx, cy, slots[i], hot);
        if (hot && slots[i]) over = Look(slots[i].key).name;
        if (hot && click) {
            // Берёт, кладёт или меняет местами.
            if (held && slots[i] && slots[i].key == held.key && !TOOLS[held.key]) { slots[i].count += held.count; held = null; }
            else { const was = slots[i]; slots[i] = held; held = was; }
        }
    }
    UI.Text(x + 24, y + 330, over, 20);
    UI.Text(x + 24, y + 436, "E: закрыть", 18, new Color(0.6, 0.6, 0.6));

    UI.Text(x + 556, y + 18, "Мастерить", 26);
    // Видно то, для чего уже есть хоть что-нибудь. Колесо мыши листает.
    const known = RECIPES.filter(r => Object.keys(r.from).some(k => Have(k) > 0));
    skip = Mathf.Clamp(skip - Mathf.Sign(Input.mouseWheel) * (Input.mouseWheel != 0 ? 1 : 0), 0, Mathf.Max(known.length - 8, 0));
    if (known.length > 8) UI.Text(x + 700, y + 24, "колесо: ещё", 16, new Color(0.6, 0.6, 0.6));
    let row = 0;
    for (const r of known.slice(skip, skip + 8)) {
        const keys = Object.keys(r.from);
        const near = !r.near || Blocks.Near(transform.position, r.near, 4) != null;
        const can = near && keys.every(k => Have(k) >= r.from[k]);
        const cy = y + 66 + row * 50;
        row++;
        DrawSlot(x + 556, cy - 2, { key: r.key, count: r.count }, false);
        let words = keys.map(k => `${Look(k).name}: ${r.from[k]} (есть ${Have(k)})`).join(", ");
        if (!near) words = `Нужен рядом: ${Look(r.near).name}`;
        UI.Text(x + 620, cy + 2, Look(r.key).name, 18, can ? Color.white : new Color(0.55, 0.55, 0.55));
        UI.Text(x + 620, cy + 25, words, 14, new Color(0.6, 0.6, 0.6));
        if (can && UI.Button(x + w - 116, cy + 6, 96, 32, "Сделать")) {
            for (const k of keys) Take(k, r.from[k]);
            const rest = Give(r.key, r.count);
            if (rest > 0) Drop(r.key, transform.position + Vector3.up);
            Sound.Play("click");
        }
    }
    if (row == 0) UI.Text(x + 556, y + 72, "Сломай дерево: из бревна выйдут доски", 18, new Color(0.6, 0.6, 0.6));
    if (held) UI.Image(Look(held.key).picture, m.x - 18, m.y - 18, 36, 36);
}

// Сколько вещей собрал: для сохранений и других скриптов.
function Count(key) { return Have(key); }
