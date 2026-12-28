import { createApp } from "vue";
import { setTheme } from "@fluentui/web-components";
import "@fluentui/web-components/web-components.js";
import { webLightTheme } from "@fluentui/tokens";

import App from "./App.vue";
import "./style.css";

setTheme(webLightTheme);
createApp(App).mount("#app");
