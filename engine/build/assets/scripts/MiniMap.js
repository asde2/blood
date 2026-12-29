// Карта в углу и прицел к цели. Повесь на игрока.
export let size = 180;
export let range = 25;
export let target;

function Update() {
    UI.Minimap(Screen.width - size - 20, 20, size, range, gameObject, { Enemy: Color.red, Coin: Color.yellow, Item: Color.cyan });
    if (target != null) UI.Marker(target, `${Mathf.Round(gameObject.DistanceTo(target))} м`);
}
