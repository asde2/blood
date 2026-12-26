// Пружина подбрасывает того, кто на неё встал.
public float power = 13;

void OnTriggerEnter(Collider other)
{
    if (other.CompareTag("Player"))
    {
        other.velocity = Vector3.up * power;
        Sound.Play("spring");
    }
}
