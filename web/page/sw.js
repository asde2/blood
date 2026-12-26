// Keeps the game on the phone, so it also starts without the internet.
const NAME = "GAME_STAMP";
const FILES = ["./", "index.html", "player.css", "player.js", "code.js", "files.js", "icon.png", "game.webmanifest"];
addEventListener("install", e => e.waitUntil(caches.open(NAME).then(c => c.addAll(FILES)).then(() => skipWaiting())));
addEventListener("activate", e => e.waitUntil(caches.keys().then(all => Promise.all(all.filter(k => k !== NAME && k.replace(/ \d+$/, "") === NAME.replace(/ \d+$/, "")).map(k => caches.delete(k)))).then(() => clients.claim())));
addEventListener("fetch", e => {
    if (e.request.method === "GET") e.respondWith(caches.open(NAME).then(c => c.match(e.request, { ignoreSearch: true })).then(r => r || fetch(e.request)));
});
