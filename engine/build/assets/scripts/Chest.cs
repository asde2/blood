// Сундук: группа с частями «Крышка» и «Монеты». Открывается клавишей E, когда игрок рядом.
enum State { Closed, Opening, Open }

State state = State.Closed;
public float distance = 2.5f;

void Update()
{
    var player = GameObject.FindWithTag("Player");
    if (player == null) return;
    bool near = Vector3.Distance(player.position, transform.position) < distance;

    switch (state)
    {
        case State.Closed:
            if (near && Input.GetKeyDown(KeyCode.E))
            {
                Play("Сундук открыть");
                state = State.Opening;
            }
            break;
        case State.Opening:
            if (!transform.isPlaying) state = State.Open;
            break;
        case State.Open:
            if (near && Input.GetKeyDown(KeyCode.E))
            {
                Play("Сундук закрыть");
                state = State.Closed;
            }
            break;
    }
}

// Эту функцию вызывает сама анимация.
void Creak()
{
    Sound.Play("door");
}
