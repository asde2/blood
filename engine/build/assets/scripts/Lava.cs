// Обжигает объект с меткой Player: вызывает Hurt() в его скрипте.
void OnTriggerStay(Collider other)
{
    if (other.CompareTag("Player")) other.Hurt();
}
