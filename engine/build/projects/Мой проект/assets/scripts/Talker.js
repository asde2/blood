// С этим объектом можно поговорить: подойди и нажми E.
// Диалог делается в окне «Проект», «Диалоги». Здесь впиши его имя.
export let dialog = "Диалог";
export let near = 2.5;
export let key = "e";
export let hint = "E: поговорить";
export let turns = true;       // поворачивается лицом к игроку

function Update() {
    const player = GameObject.FindWithTag("Player");
    if (player == null || Dialog.isOpen || Cutscene.isPlaying) return;
    if (Vector3.Distance(player.position, transform.position) > near) return;

    const text = Lang.Get(hint);
    UI.Text((Screen.width - UI.Width(text, 24)) / 2, Screen.height * 0.7, text, 24);
    if (Input.GetKeyDown(key)) {
        if (turns) transform.LookAt(new Vector3(player.position.x, transform.position.y, player.position.z));
        Dialog.Start(dialog);
    }
}
