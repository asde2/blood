// Даёт задание: подойди и нажми E. Собирать вещи помогает PickItem.js с тем же именем задания.
export let quest = "монеты";
export let title = "Собери монеты";
export let need = 5;
export let item = "Монета";
export let reward = "Меч";
let done = false;

function Update() {
    Quest.Draw(20, 90);
    const player = GameObject.FindNearest("Player", gameObject, 3);
    if (player == null) return;
    gameObject.LookTowards(player, 200);
    if (!done) UI.Marker(gameObject, "E: поговорить");
    if (!Input.GetKeyDown("e") || done) return;
    if (!Quest.Is(quest) && !Quest.IsDone(quest)) {
        Quest.Start(quest, title, need);
        gameObject.Say(`${title}. Нужно: ${need}`, 4);
    } else if (Quest.IsDone(quest)) {
        done = true;
        Inventory.Remove(item, need);
        Inventory.Add(reward);
        gameObject.Say(`Спасибо! Держи: ${reward}`, 4);
        Achievement.Unlock(title, `Награда: ${reward}`, "fx_star.png");
        Effects.Play("Салют", transform.position + Vector3.up * 2);
    } else {
        gameObject.Say(`Пока ${Quest.Count(quest)} из ${need}`, 3);
    }
}
