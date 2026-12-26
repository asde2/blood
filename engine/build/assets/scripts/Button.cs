// Кнопка: Player встал на неё, и объект с именем target исчезает.
public string target = "Стена";
bool pressed = false;

void OnTriggerEnter(Collider other)
{
    if (pressed || !other.CompareTag("Player")) return;
    pressed = true;
    GameObject wall = GameObject.Find(target);
    if (wall != null) Destroy(wall);
    transform.color = Color.green;
    Sound.Play("door");
}
