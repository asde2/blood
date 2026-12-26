// Kotlin. Кубик растёт и сжимается, а касания складывает в список.
data class Touch(val number: Int, val time: Float)

class LangKotlin : Script() {
    var speed = 3f
    private val touches = mutableListOf<Touch>()

    fun update() {
        val size = 1.2f + sin(Time.time * speed) * 0.25f
        transform.localScale = Vector3(size, size, size)
    }

    fun onTriggerEnter(other: GameObject) {
        if (!other.CompareTag("Player")) return
        touches.add(Touch(touches.size + 1, Time.time))
        val last = touches.last()
        val word = when (last.number) {
            1 -> "первый раз"
            in 2..4 -> "${last.number} раза"
            else -> "${last.number} раз"
        }
        Events.Emit("привет", "Kotlin, $word")
    }
}
