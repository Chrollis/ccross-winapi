<script setup lang="ts">
import { nextTick, onBeforeUnmount, reactive, ref, watch } from "vue";

import PreviewSidebar from "./components/PreviewSidebar.vue";
import SettingsPane from "./components/SettingsPane.vue";
import {
  applyPreset,
  defaultCrosshair,
  resetCrosshair,
  type CrosshairState,
  type PresetName,
} from "./crosshair";
import { targetWindows, type TargetWindow } from "./targets";

const state = reactive(structuredClone(defaultCrosshair)) as CrosshairState;
const target = ref<TargetWindow>(targetWindows[0]);
const preset = ref<PresetName>("default");
const revision = ref(0);
const dirty = ref(false);
const saveLabel = ref("Save");
let saveTimer: number | undefined;
let resetting = false;

watch(
  state,
  () => {
    if (!resetting) dirty.value = true;
  },
  { deep: true },
);

function onPreset(name: PresetName) {
  preset.value = name;
  applyPreset(state, name);
}

async function reset() {
  resetting = true;
  resetCrosshair(state);
  preset.value = "default";
  revision.value += 1;
  dirty.value = false;
  await nextTick();
  resetting = false;
}

function save() {
  dirty.value = false;
  saveLabel.value = "Saved";
  window.clearTimeout(saveTimer);
  saveTimer = window.setTimeout(() => {
    saveLabel.value = "Save";
  }, 900);
}

onBeforeUnmount(() => {
  window.clearTimeout(saveTimer);
});
</script>

<template>
  <div class="desktop-stage">
    <div class="app-window">
      <div class="app-body">
        <PreviewSidebar
          :state="state"
          :target="target"
          @update:target="target = $event"
        />
        <div class="right-pane">
          <SettingsPane
            :state="state"
            :preset="preset"
            :revision="revision"
            @update:preset="onPreset"
          />
          <footer class="content-footer">
            <div class="save-status" :class="{ dirty }">
              {{ dirty ? "Unsaved changes" : "All changes saved" }}
            </div>
            <div class="footer-actions">
              <button class="button secondary" type="button" @click="reset">Reset</button>
              <button class="button primary" type="button" @click="save">
                {{ saveLabel }}
              </button>
            </div>
          </footer>
        </div>
      </div>
    </div>
  </div>
</template>
