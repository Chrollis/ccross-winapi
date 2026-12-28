<script setup lang="ts">
import { computed, nextTick, onBeforeUnmount, onMounted, reactive, ref, watch } from "vue";

import PreviewSidebar from "./components/PreviewSidebar.vue";
import SettingsPane from "./components/SettingsPane.vue";
import {
  applyPreset,
  defaultCrosshair,
  resetCrosshair,
  type CrosshairState,
  type PresetName,
} from "./crosshair";
import {
  applyImageResult,
  applyNativeConfig,
  browseNativeImage,
  getNativeConfig,
  hasNativeBridge,
  listNativeTargets,
  openNativeConfigFolder,
  saveNativeConfig,
  selectNativeTarget,
} from "./native";
import { emptyTarget, targetWindows, type TargetWindow } from "./targets";

const native = hasNativeBridge();
const state = reactive(structuredClone(defaultCrosshair)) as CrosshairState;
const targets = ref<TargetWindow[]>(native ? [] : structuredClone(targetWindows));
const target = ref<TargetWindow>(
  native ? structuredClone(emptyTarget) : structuredClone(targetWindows[0]),
);
const preset = ref<PresetName>("default");
const revision = ref(0);
const dirty = ref(false);
const saving = ref(false);
const saveError = ref("");
const saveLabel = ref("Save");
let saveTimer: number | undefined;
let suppressDirty = false;

const statusText = computed(() => {
  if (saveError.value) return saveError.value;
  return dirty.value ? "Unsaved changes" : "All changes saved";
});

watch(
  state,
  () => {
    if (suppressDirty) return;
    dirty.value = true;
    saveError.value = "";
  },
  { deep: true },
);

function onPreset(name: PresetName) {
  preset.value = name;
  applyPreset(state, name);
}

async function refreshTargets() {
  if (!native) return;
  try {
    const windows = await listNativeTargets();
    targets.value = windows;
    if (target.value.id) {
      const selected = windows.find((item) => item.id === target.value.id);
      if (selected) {
        target.value = selected;
      } else {
        target.value = structuredClone(emptyTarget);
        await selectNativeTarget("0");
      }
    }
  } catch {
    saveError.value = "Could not list windows";
  }
}

async function chooseTarget(value: TargetWindow) {
  if (!native) {
    target.value = value;
    return;
  }
  try {
    if (!(await selectNativeTarget(value.id))) {
      saveError.value = "Could not select target";
      return;
    }
    target.value = value;
    saveError.value = "";
  } catch {
    saveError.value = "Could not select target";
  }
}

async function persistConfig() {
  saving.value = true;
  saveError.value = "";
  try {
    if (native) {
      const result = await saveNativeConfig(state);
      if (!result.ok) {
        saveError.value = result.error || "Save failed";
        return;
      }
      if (result.image) {
        suppressDirty = true;
        applyImageResult(state, result.image);
        await nextTick();
        suppressDirty = false;
      }
    }

    dirty.value = false;
    saveLabel.value = "Saved";
    window.clearTimeout(saveTimer);
    saveTimer = window.setTimeout(() => {
      saveLabel.value = "Save";
    }, 900);
  } catch {
    saveError.value = "Save failed";
  } finally {
    saving.value = false;
  }
}

async function reset() {
  suppressDirty = true;
  resetCrosshair(state);
  preset.value = "default";
  revision.value += 1;
  dirty.value = false;
  await nextTick();
  suppressDirty = false;
  await persistConfig();
}

async function browseImage() {
  if (!native) return;
  try {
    const result = await browseNativeImage();
    if (result.canceled) return;
    suppressDirty = true;
    applyImageResult(state, result);
    await nextTick();
    suppressDirty = false;
    dirty.value = true;
    saveError.value = "";
  } catch {
    saveError.value = "Could not open image";
  }
}

function clearImage() {
  state.image.path = "";
  state.image.width = 0;
  state.image.height = 0;
  state.image.dataUrl = "";
  dirty.value = true;
  saveError.value = "";
}

async function openConfigFolder() {
  if (!native) return;
  try {
    if (!(await openNativeConfigFolder())) {
      saveError.value = "Could not open config folder";
    }
  } catch {
    saveError.value = "Could not open config folder";
  }
}

onMounted(async () => {
  if (!native) return;
  suppressDirty = true;
  try {
    const [config, windows] = await Promise.all([getNativeConfig(), listNativeTargets()]);
    applyNativeConfig(state, config);
    targets.value = windows;
    dirty.value = false;
    saveError.value = "";
  } catch {
    saveError.value = "Could not load native state";
  } finally {
    await nextTick();
    suppressDirty = false;
    window.ccross_ui_ready?.();
  }
});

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
          :targets="targets"
          @update:target="chooseTarget"
          @refresh="refreshTargets"
        />
        <div class="right-pane">
          <SettingsPane
            :state="state"
            :preset="preset"
            :revision="revision"
            @update:preset="onPreset"
            @browse="browseImage"
            @clear="clearImage"
          />
          <footer class="content-footer">
            <div class="save-status" :class="{ dirty: dirty || saveError }">
              {{ statusText }}
            </div>
            <div class="footer-actions">
              <button
                v-if="native"
                class="button secondary footer-icon-button"
                type="button"
                title="Open config folder"
                aria-label="Open config folder"
                @click="openConfigFolder"
              >
                <svg viewBox="0 0 20 20" fill="none" stroke="currentColor" stroke-width="1.5">
                  <path d="M2.5 6.5h5l1.5 2h8.5v7.5a1 1 0 0 1-1 1h-13a1 1 0 0 1-1-1z"></path>
                  <path d="M2.5 6.5V4.5a1 1 0 0 1 1-1h4l1.5 2h7.5a1 1 0 0 1 1 1v2"></path>
                </svg>
              </button>
              <button class="button secondary" type="button" @click="reset">Reset</button>
              <button
                class="button primary"
                type="button"
                :disabled="saving"
                @click="persistConfig"
              >
                {{ saveLabel }}
              </button>
            </div>
          </footer>
        </div>
      </div>
    </div>
  </div>
</template>
