// Левая кнопка мыши стреляет туда, куда смотрит камера.
// Повесь на пустой объект. Нужна заготовка «Снаряд» с физикой «Падает».
public string shell = "Снаряд";
public float power = 20;

void Update()
{
    if (Input.GetMouseButtonDown(0))
    {
        var cam = Camera.main.transform;
        var s = Instantiate(shell, cam.position + cam.forward * 1.5f);
        s.velocity = cam.forward * power;
    }
}
