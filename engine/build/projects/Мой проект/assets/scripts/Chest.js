// Сундук: группа с частями «Крышка» и «Монеты». Открывается клавишей E, когда игрок рядом.
const State = { Closed: "Closed", Opening: "Opening", Open: "Open" };

let state = State.Closed;
export let distance = 2.5;

function Update() {
    const player = GameObject.FindWithTag("Player");
    if (player == null) return;
    const near = Vector3.Distance(player.position, transform.position) < distance;

    switch (state) {
        case State.Closed:
            if (near && Input.GetKeyDown(KeyCode.E)) {
                Play("Сундук открыть");
                state = State.Opening;
            }
            break;
        case State.Opening:
            if (!transform.isPlaying) state = State.Open;
            break;
        case State.Open:
            if (near && Input.GetKeyDown(KeyCode.E)) {
                Play("Сундук закрыть");
                state = State.Closed;
            }
            break;
    }
}

// Эту функцию вызывает сама анимация.
function Creak() {
    Sound.Play("door");
}
