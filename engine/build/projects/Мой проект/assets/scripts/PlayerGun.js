// Левая кнопка мыши стреляет туда, куда смотрит камера.
// Повесь на пустой объект. Нужна заготовка «Снаряд» с физикой «Падает».
export let shell = "Снаряд";
export let power = 20;

function Update() {
    if (Input.GetMouseButtonDown(0)) {
        const cam = Camera.main.transform;
        const s = Instantiate(shell, cam.position + cam.forward * 1.5);
        s.velocity = cam.forward * power;
    }
}
