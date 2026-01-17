const ws = new WebSocket(`ws://${location.host}/ws`);

let control = {
  throttle: 0,
  yaw: 0,
  pitch: 0,
  roll: 0,
};

ws.onopen = () => {
  document.getElementById("status").innerText = "Connected";
};

ws.onclose = () => {
  document.getElementById("status").innerText = "Disconnected";
};

function send() {
  if (ws.readyState === 1) {
    ws.send(JSON.stringify(control));
  }
}

const left = nipplejs.create({
  zone: document.getElementById("left"),
  mode: "static",
  position: { left: "25%", top: "50%" },
  size: 140,
});

const right = nipplejs.create({
  zone: document.getElementById("right"),
  mode: "static",
  position: { left: "75%", top: "50%" },
  size: 140,
});

left.on("move", (e, d) => {
  control.throttle = -d.vector.y * 200;
  control.yaw = d.vector.x * 100;
  send();
});

right.on("move", (e, d) => {
  control.pitch = -d.vector.y * 100;
  control.roll = d.vector.x * 100;
  send();
});
