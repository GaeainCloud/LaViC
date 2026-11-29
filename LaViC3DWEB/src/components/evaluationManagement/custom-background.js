// import { BaseSchemes } from "rete";
import { AreaPlugin } from "rete-area-plugin";
import "../../assets/css/background.css";

export function addCustomBackground(area) {
  const background = document.createElement("div");

  background.classList.add("background");
  background.classList.add("fill-area");

  area.area.content.add(background);
}
