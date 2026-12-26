// Go. Кубик ходит по точкам.
package main

import "fmt"

var Speed = 1.5

var points = []Vector3{{0, 0, 0}, {1, 0, 0}, {1, 0, 1}, {0, 0, 1}}
var home Vector3
var now int

func Start() {
	home = transform.position
}

func Update() {
	goal := home + points[now]
	transform.position = Vector3.MoveTowards(transform.position, goal, Speed*Time.deltaTime)
	if Vector3.Distance(transform.position, goal) < 0.05 {
		now = (now + 1) % len(points)
	}
}

func OnTriggerEnter(other *GameObject) {
	if other.CompareTag("Player") {
		Events.Emit("привет", fmt.Sprintf("Go, иду к точке %d", now+1))
	}
}
