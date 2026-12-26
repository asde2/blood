// Счёт всех игроков. Повесь на любой объект сцены.
// У игрока в скрипте должно быть export let coins, метка Player.
function Update() {
    const all = GameObject.FindGameObjectsWithTag("Player");
    let y = 60;
    for (const p of all) {
        const mine = Network.isConnected && p.isOwner ? "  (ты)" : "";
        const who = Network.isConnected ? "Игрок " + p.ownerId : p.name;
        UI.Text(20, y, `${who}: ${p.coins}${mine}`, 22, p.isOwner ? Color.yellow : Color.white);
        y += 28;
    }
}
