// Swift. Кубик подпрыгивает по синусу, у него есть свой счётчик.
struct Counter {
    var count = 0
    mutating func add() { count += 1 }
}

class LangSwift: Script {
    var height: Float = 0.8
    private var counter = Counter()
    private var home = Vector3(0, 0, 0)

    func start() { home = transform.position }

    func update() {
        transform.position = home + Vector3(0, abs(sin(Time.time * 3)) * height, 0)
    }

    func onTriggerEnter(_ other: GameObject) {
        guard other.CompareTag("Player") else { return }
        counter.add()
        Events.Emit("привет", "Swift, касаний: \(counter.count)")
    }
}
